// SPDX-License-Identifier: BSD-2-Clause-Patent
// The memory's speed. Nothing on this tablet asked for one but the GPU, so it stayed where the bootloader left it: eight cores writing at
// once came to 27 GB/s (0.1.18, 2026-12-29) of the 51 GB/s that 3196 MHz are. `mem-speed=1`: the frequency governor (CpuFreqProbe.cpp,
// every 16 ms) says how much work there is, MemoryVote.h what follows from it, and a change goes to the power controller as one request
// of the processor's own (TCS 2 of its RSC, which the keyboard's and the audio's supplies share under the lock taken here).
#include <IOKit/IOLib.h>
#include <IOKit/IODeviceMemory.h>
#include <pexpert/pexpert.h>
#include <string.h>
#include "AppsSmmuLock.h"
#include "MemoryVote.h"
#include "QcomRpmh.h"
#include "ShengPowerPolicy.h"

extern "C" {
void liuqin_memory_speed(uint32_t busyPm, int touched, int screenOff, uint64_t ns);
// [0] stage (negative: given up), [1] 1 fast, [2] changes, [3] requests not done in time, [4] ms at the highest rate, [5] ms in all
volatile int32_t liuqin_memory_stats[6];
}

namespace {
constexpr uint64_t kRsc = 0x17a20000ULL, kCmdDb = 0x80860000ULL;
constexpr uint32_t kCmdDbSize = 0x20000, kRscTcs = 0xd00, kTcs = 2, kStartMs = 30000;   // after the start, when the log can be read

memory_bcm gBcm[kMemoryBcms];
QcomRscLayout gLayout;
uintptr_t gRsc;
memory_want gWant;

uint32_t rd32(uintptr_t base, uint32_t reg) {
    uint32_t v;
    const uintptr_t at = base + reg;
    __asm__ volatile("ldr %w0, [%1]" : "=r"(v) : "r"(at) : "memory");
    return v;
}
void wr32(uintptr_t base, uint32_t reg, uint32_t value) {
    const uintptr_t at = base + reg;
    __asm__ volatile("str %w0, [%1]\n\tdsb sy" :: "r"(value), "r"(at) : "memory");
}
IOMemoryMap *mapRegion(uint64_t phys, uint64_t length) {
    IODeviceMemory *memory = IODeviceMemory::withRange(phys, length);
    IOMemoryMap *map = memory ? memory->map(kIOMapAnywhere | kIOMapInhibitCache) : nullptr;
    if (memory) memory->release();
    return map;
}

int prepare() {
    IOMemoryMap *db = mapRegion(kCmdDb, kCmdDbSize), *rsc = mapRegion(kRsc, 0x10000);
    uint8_t *copy = static_cast<uint8_t *>(IOMallocData(kCmdDbSize));
    int result = -12;
    if (db && rsc && copy) {
        for (uint32_t i = 0; i < kCmdDbSize; i += 4) {const uint32_t w = rd32(db->getVirtualAddress(), i); memcpy(copy + i, &w, 4);}
        result = memory_bcms(copy, kCmdDbSize, gBcm);
    }
    if (copy) IOFreeData(copy, kCmdDbSize);
    if (db) db->release();
    if (result) {if (rsc) rsc->release(); return result;}
    gRsc = rsc->getVirtualAddress();   // kept
    gLayout = qcom_rsc_layout(rd32(gRsc, 0));
    return 0;
}

// True: the request was sent. The controller answers within a millisecond; one it has not finished by then is counted.
bool request(uint32_t rate) {
    uint32_t addresses[kMemoryBcms], votes[kMemoryBcms];
    for (unsigned i = 0; i < kMemoryBcms; ++i) addresses[i] = gBcm[i].address;
    memory_votes(gBcm, rate, votes);
    QcomRpmhWrite writes[16];
    AppsSmmuLock owner;
    if (!owner.ready()) return false;
    const uint32_t tcs = kRscTcs + gLayout.tcs_stride * kTcs;
    const unsigned n = qcom_rpmh_active_request(&gLayout, kTcs, addresses, votes, kMemoryBcms, writes, 16);
    if (!n) return false;
    for (unsigned i = 0; i < n; ++i) wr32(gRsc, kRscTcs + writes[i].offset, writes[i].value);
    bool idle = false;
    for (unsigned i = 0; i < 15 && !idle; ++i) {IODelay(20); idle = rd32(gRsc, tcs + gLayout.status) & 1u;}
    for (unsigned i = 0; i < 5 && !idle; ++i) {IOSleep(1); idle = rd32(gRsc, tcs + gLayout.status) & 1u;}
    if (!idle) liuqin_memory_stats[3] = liuqin_memory_stats[3] + 1;
    const unsigned m = qcom_rpmh_finish(&gLayout, kTcs, writes, 16);
    for (unsigned i = 0; i < m; ++i) wr32(gRsc, kRscTcs + writes[i].offset, writes[i].value);
    return true;
}
}  // namespace

// From the governor's thread alone.
extern "C" void liuqin_memory_speed(uint32_t busyPm, int touched, int screenOff, uint64_t ns) {
    static uint64_t sinceStart, fastNs, allNs, told;
    static int now = -1;
    static uint32_t mode = ~0u;
    if (mode == ~0u) {mode = 0; PE_parse_boot_argn("mem-speed", &mode, sizeof mode);}
    if (mode != 1 || liuqin_memory_stats[0] < 0) return;
    sinceStart += ns;
    if (sinceStart < kStartMs * 1000000ull) return;
    if (!liuqin_memory_stats[0]) {
        const int error = prepare();
        liuqin_memory_stats[0] = error ? error : 1;
        if (error) {IOLog("LIUQIN MEMORY: the command database has no votes for it (%d)\n", error); return;}
        uint32_t votes[kMemoryBcms];
        memory_votes(gBcm, kMemoryFast, votes);
        IOLog("LIUQIN MEMORY: SH0 0x%x MC0 0x%x ACV 0x%x, votes for the highest rate %08x %08x %08x\n", gBcm[0].address, gBcm[1].address,
              gBcm[2].address, votes[0], votes[1], votes[2]);
    }
    const int fast = memory_fast_for_mode(&gWant, busyPm, touched, screenOff, static_cast<uint32_t>(ns / 1000000),
                                          sheng_power_read_mode());
    if (fast != now && request(fast ? kMemoryFast : kMemoryRest)) {
        if (now < 0) IOLog("LIUQIN MEMORY: the first request, %s, was %s\n", fast ? "fast" : "rest", liuqin_memory_stats[3] ? "not done after 5 ms" : "done");
        now = fast;
        liuqin_memory_stats[1] = fast;
        liuqin_memory_stats[2] = liuqin_memory_stats[2] + 1;
    }
    allNs += ns;
    if (now > 0) fastNs += ns;
    liuqin_memory_stats[4] = static_cast<int32_t>(fastNs / 1000000);
    liuqin_memory_stats[5] = static_cast<int32_t>(allNs / 1000000);
    if (allNs - told >= 60000000000ull) {
        told = allNs;
        IOLog("LIUQIN MEMORY: at the highest rate %d of %d s, %d changes, %d requests late\n", liuqin_memory_stats[4] / 1000,
              liuqin_memory_stats[5] / 1000, liuqin_memory_stats[2], liuqin_memory_stats[3]);
    }
}
