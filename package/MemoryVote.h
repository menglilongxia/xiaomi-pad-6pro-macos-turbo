/* SPDX-License-Identifier: BSD-2-Clause-Patent */
/* How fast the memory is to run, as the power controller (AOP) is asked for it: which votes a transfer rate takes, and when the processor
 * asks for the highest one. Pure, so that scripts/check-memory-speed.py can try it on the host.
 *
 * Three resources, each a BCM of the command database (cmd-db): SH0 the last-level cache's side, MC0 the memory controller's, ACV its
 * full voltage. A BCM's 8 bytes there: u32 unit, u16 width, u8 clock domain, u8 0. A vote is commit 30, valid 29, average 14-27 and peak
 * 0-13; the last command of a clock domain commits. The arithmetic is bcm-voter.c's and icc-rpmh.c's of Linux, for the peak alone, as the
 * GPU's table has it (drivers/LiuqinAdreno/PongAdrenoPower.c), whose highest and ninth rates these are. */
#ifndef MEMORY_VOTE_H
#define MEMORY_VOTE_H
#include <stddef.h>
#include <stdint.h>

enum {
    kMemoryBcms = 3,
    kMemoryFast = 13085937,     /* kB/s at one of the four channels: the highest of the memory's rates */
    kMemoryRest = 8171875,      /* 2092 MHz: what the bootloader leaves, by the measured 27 GB/s; the panel and USB live on it too */
    kMemoryBusy = 2000,         /* two processors' worth of work, per mille of one */
    kMemoryHoldMs = 1000,
};

struct memory_bcm {uint32_t address, unit; uint16_t width; uint8_t domain;};

static inline uint32_t memory_le(const uint8_t *p, unsigned n) {
    uint32_t v = 0;
    while (n--) v = v << 8 | p[n];
    return v;
}

/* The three BCMs of a copy of the command database. 0: found, each once and whole. */
static inline int memory_bcms(const uint8_t *db, size_t bytes, struct memory_bcm out[kMemoryBcms]) {
    static const char names[kMemoryBcms][8] = {"SH0", "MC0", "ACV"};
    unsigned seen = 0;
    if (bytes < 144 || memory_le(db + 4, 4) != 0x0c0330dbu) return -1;
    for (unsigned s = 0; s < 8; ++s) {
        const uint8_t *slave = db + 8 + 16 * s;
        if (!memory_le(slave, 2)) break;
        const size_t heads = 144u + memory_le(slave + 2, 2), data = 144u + memory_le(slave + 4, 2), count = memory_le(slave + 6, 2);
        if (heads > bytes || count * 24 > bytes - heads) return -2;
        for (size_t e = 0; e < count; ++e) {
            const uint8_t *entry = db + heads + 24 * e;
            for (unsigned n = 0; n < kMemoryBcms; ++n) {
                unsigned same = 1;
                for (unsigned i = 0; i < 8 && same; ++i) same = entry[i] == (uint8_t)names[n][i];
                if (!same) continue;
                const size_t at = data + memory_le(entry + 22, 2);
                const uint32_t address = memory_le(entry + 16, 4);
                if (seen >> n & 1 || memory_le(slave, 2) != 5 || (address >> 16 & 7) != 5 || address & 3 || memory_le(entry + 20, 2) != 8 ||
                    at > bytes || bytes - at < 8 || db[at + 7]) return -3;
                out[n] = (struct memory_bcm){address, memory_le(db + at, 4), (uint16_t)memory_le(db + at + 4, 2), db[at + 6]};
                if (n < 2 && (!out[n].unit || !out[n].width)) return -4;
                seen |= 1u << n;
            }
        }
    }
    return seen == 7 ? 0 : -5;
}

/* The three votes for a rate at the memory; never the one that gives a resource up. */
static inline void memory_votes(const struct memory_bcm bcm[kMemoryBcms], uint32_t rate, uint32_t votes[kMemoryBcms]) {
    static const unsigned widths[kMemoryBcms] = {16, 4, 0};
    for (unsigned n = 0; n < kMemoryBcms; ++n) {
        uint64_t peak = widths[n] ? (uint64_t)rate * bcm[n].width / widths[n] * 1000 / bcm[n].unit : 8;
        if (!peak) peak = 1;
        if (peak > 0x3fff) peak = 0x3fff;
        const uint32_t commit = n + 1 == kMemoryBcms || bcm[n].domain != bcm[n + 1].domain;
        votes[n] = commit << 30 | 1u << 29 | (uint32_t)peak;
    }
}

/* Whether the memory is to run at its highest rate: at once when there is work for two processors or somebody touches the screen, and for
 * a second after that. Never with the screen off. */
struct memory_want {uint32_t left_ms;};
static inline int memory_fast(struct memory_want *w, uint32_t busy_pm, int touched, int screen_off, uint32_t ms) {
    if (screen_off) return (int)(w->left_ms = 0);
    if (busy_pm >= kMemoryBusy || touched) w->left_ms = kMemoryHoldMs;
    else w->left_ms = w->left_ms > ms ? w->left_ms - ms : 0;
    return w->left_ms != 0;
}

/* Mode-aware memory rate policy: Performance (2) and Bench (3) hold LPDDR5 at 3196 MHz while the screen is on so
 * single-threaded workloads never drop to 2092 MHz after the touch boost expires. Never fast while the screen is off. */
static inline int memory_fast_for_mode(struct memory_want *w, uint32_t busy_pm, int touched, int screen_off, uint32_t ms,
                                       uint32_t power_mode) {
    if (screen_off) return (int)(w->left_ms = 0);
    if (power_mode >= 2u) {
        w->left_ms = kMemoryHoldMs;
        return 1;
    }
    return memory_fast(w, busy_pm, touched, screen_off, ms);
}
#endif
