/* a stand-in for kennel's L1 pool (0.21) for the host proofs: build any of them with -DWF_L1_EMU and this file, and
 * woof.c claims through wf_l1_emu instead of the host stub (which always gives 0). Like the core (kn_l1.c): the state is
 * copied home -> partition when Woof takes it (fresh), and partition -> home once when Woof loses it. Unlike a quiet
 * OP-1 it loses it often, on a fixed pseudo-random schedule: the pool switched off for a call (0: work on home), another
 * plugin taking the partition, or Woof claiming another size. While the partition holds the state, the home is filled
 * with 0xA5, so any read of home in that time, or a write to it the copy back would then lose, changes the sound.
 * Exact when every proof's output matches the build without WF_L1_EMU.
 *   e.g. cc -std=gnu99 -O2 -DOP1_HOST -DWF_L1_EMU -I mock -I ../woof -I $SDK speed_sum.c l1_emu.c harness.c ../woof/woof.c ../woof/wf_dsp.c ../woof/wf_screen.c -lm -o speed_sum_l1 */
#include <stdint.h>
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
static const uint32_t PART_BYTES[4] = { 8192, 8320, 4160, 512 };
static struct { _Alignas(32) uint8_t mem[8320]; void *holder; uint32_t n; } part[4];
static uint32_t rng = 12345u;
uint32_t l1_emu_calls, l1_emu_fresh, l1_emu_off;   /* (0.24) the tables' room: poisoned at every takeover and now and then */
static uint32_t rnd(void) { rng = rng * 1664525u + 1013904223u; return rng >> 8; }
static void lose(int p)
{
    if (part[p].holder) memcpy(part[p].holder, part[p].mem, part[p].n);
    part[p].holder = 0;
}
void *wf_l1_emu(int p, void *home, uint32_t state_bytes, uint32_t bytes, int *fresh)
{
    l1_emu_calls++;
    *fresh = 0;
    if (p < 0 || p > 3 || (state_bytes & 3u) || ((uintptr_t)home & 3u)) { fprintf(stderr, "l1_emu: bad claim\n"); exit(1); }
    if (bytes > PART_BYTES[p]) { lose(p); return 0; }               /* too big: the core says no */
    const uint32_t d = rnd() % 64;
    if (d == 0) { lose(p); l1_emu_off++; return 0; }               /* pool off this call: home is up to date */
    if (d == 1) lose(p);                                           /* another plugin took it in between */
    if (d == 2) memset(part[p].mem + part[p].n, 0x5A, PART_BYTES[p] - part[p].n);   /* (0.24) the bytes after the state
                                               * scribbled with no fresh (a reload at the same address): the tag must catch it */
    if (part[p].holder != home || part[p].n != state_bytes) {
        lose(p);
        memcpy(part[p].mem, home, state_bytes);
        memset(home, 0xA5, state_bytes);                           /* the home is stale while it's away */
        memset(part[p].mem + state_bytes, 0x5A, PART_BYTES[p] - state_bytes);   /* (0.24) and the tables' room is junk */
        part[p].holder = home; part[p].n = state_bytes;
        *fresh = 1; l1_emu_fresh++;
    }
    return part[p].mem;
}
__attribute__((destructor)) static void report(void)
{ fprintf(stderr, "l1_emu: %u claims, %u fresh copies in, %u with the pool off\n", l1_emu_calls, l1_emu_fresh, l1_emu_off); }
