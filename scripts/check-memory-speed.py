#!/usr/bin/env python3
"""Host checks of package/MemoryVote.h: the votes are the ones the GPU's driver has in its table for the same rates, a damaged command
database gives none, and the highest rate comes with work and goes when it is over."""
import subprocess
import tempfile
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
MAIN = r"""
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "MemoryVote.h"
#include "PongAdrenoPower.h"

static uint8_t db[0x20000];
static void put(size_t at, uint32_t v, unsigned n) {while (n--) {db[at++] = (uint8_t)v; v >>= 8;}}
/* Two slaves: 3 the levels, 5 the BCMs. */
static void fill(uint32_t sh0_unit, uint32_t mc0_unit, unsigned mc0_domain) {
    static const struct {const char *name; unsigned slave; uint32_t address;} rows[] = {
        {"gfx.lvl", 3, 0x30010}, {"mx.lvl", 3, 0x30020}, {"cx.lvl", 3, 0x30030},
        {"SH0", 5, 0x50000}, {"MC0", 5, 0x50004}, {"ACV", 5, 0x50008}, {"CN0", 5, 0x5000c}};
    static const uint16_t levels[] = {0, 16, 48, 56, 64, 80, 128, 144, 192, 224, 256, 320, 336, 384, 400, 416};
    memset(db, 0, sizeof db);
    put(0, 1, 4); put(4, 0x0c0330db, 4);
    put(8, 3, 2); put(10, 0, 2); put(12, 1000, 2); put(14, 3, 2);
    put(24, 5, 2); put(26, 72, 2); put(28, 2000, 2); put(30, 4, 2);
    for (unsigned i = 0, in[8] = {0}; i < 7; ++i) {
        const unsigned s = rows[i].slave, e = in[s]++;
        const size_t entry = 144 + (s == 3 ? 0 : 72) + 24 * e, aux = s == 3 ? 40 * e : 8 * e;
        memcpy(db + entry, rows[i].name, strlen(rows[i].name)); put(entry + 16, rows[i].address, 4);
        put(entry + 20, s == 3 ? 32 : 8, 2); put(entry + 22, aux, 2);
        const size_t at = 144 + (s == 3 ? 1000 : 2000) + aux;
        if (s == 3) for (unsigned l = 0; l < 16; ++l) put(at + 2 * l, levels[l], 2);
        else {
            put(at, i == 3 ? sh0_unit : i == 4 ? mc0_unit : i == 5 ? 0 : 1000, 4);
            put(at + 4, i == 3 ? 32 : i == 4 ? 4 : i == 5 ? 0 : 4, 2);
            db[at + 6] = i == 4 ? (uint8_t)mc0_domain : i == 3 ? 1 : 2 + (i == 6);
        }
    }
}

int main(void) {
    static const uint32_t units[][2] = {{1000, 1000}, {62500, 390625}, {3000, 7000}};
    unsigned same = 0;
    for (unsigned u = 0; u < 3; ++u) for (unsigned domain = 0; domain < 4; ++domain) {
        fill(units[u][0], units[u][1], domain);
        PongPowerInputs in; PongPowerTables t; struct memory_bcm bcm[kMemoryBcms];
        assert(PongAdrenoReadPowerInputs(db, sizeof db, 0x07030002, &in) == PongPowerSuccess);
        assert(PongAdrenoBuildPowerTables(&in, 0, &t) == PongPowerSuccess && !memory_bcms(db, sizeof db, bcm));
        for (unsigned level = 1; level < PongAdrenoBandwidthCount; ++level) {
            uint32_t votes[kMemoryBcms];
            memory_votes(bcm, PongAdrenoDdrBandwidth[level], votes);
            for (unsigned n = 0; n < kMemoryBcms; ++n, ++same)
                assert(bcm[n].address == t.bandwidth[23 + n] && votes[n] == t.bandwidth[31 + 8 * level + n] && votes[n] & 1u << 29);
        }
    }
    assert(PongAdrenoDdrBandwidth[11] == kMemoryFast && PongAdrenoDdrBandwidth[8] == kMemoryRest);
    printf("memory votes: %u equal to the GPU's\n", same);

    struct memory_bcm bcm[kMemoryBcms];
    fill(1000, 1000, 1); assert(!memory_bcms(db, sizeof db, bcm));
    assert(memory_bcms(db, 100, bcm) && memory_bcms(db, 2100, bcm));            /* cut short */
    db[4] ^= 1; assert(memory_bcms(db, sizeof db, bcm)); db[4] ^= 1;
    db[144 + 72 + 24] = 'X'; assert(memory_bcms(db, sizeof db, bcm));           /* no MC0 */
    memcpy(db + 144 + 72 + 24, "SH0", 4); assert(memory_bcms(db, sizeof db, bcm));   /* two SH0 */
    fill(0, 1000, 1); assert(memory_bcms(db, sizeof db, bcm));                  /* no unit: a division by nought */

    struct memory_want w = {0};
    assert(!memory_fast(&w, 1900, 0, 0, 16) && memory_fast(&w, 2000, 0, 0, 16));
    unsigned held = 0; while (memory_fast(&w, 100, 0, 0, 16)) ++held;
    assert(held >= 61 && held <= 63);
    assert(memory_fast(&w, 0, 1, 0, 16) && !memory_fast(&w, 8000, 1, 1, 64) && !memory_fast(&w, 0, 0, 0, 16));
    assert(!memory_fast_for_mode(&w, 1000, 0, 0, 16, 0));
    assert(memory_fast_for_mode(&w, 1000, 0, 0, 16, 2) && memory_fast_for_mode(&w, 0, 0, 0, 16, 3));
    assert(!memory_fast_for_mode(&w, 8000, 1, 1, 64, 3));
    puts("memory speed: damaged tables, mode overrides, and the hold of a second are right");
}
"""

with tempfile.TemporaryDirectory() as folder:
    source, program = Path(folder, 'test.c'), Path(folder, 'test')
    source.write_text(MAIN)
    flags = ['cc', '-std=gnu11', '-O1', '-Wall', '-Wextra', '-fsanitize=address,undefined', '-fno-sanitize-recover=all',
             '-I', str(ROOT / 'package'), '-I', str(ROOT / 'drivers/LiuqinAdreno')]
    subprocess.run([*flags, str(source), str(ROOT / 'drivers/LiuqinAdreno/PongAdrenoPower.c'), '-o', str(program)], check=True)
    subprocess.run([str(program)], check=True)
