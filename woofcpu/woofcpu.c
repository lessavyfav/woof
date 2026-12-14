/* woofcpu: Woof with a CPU readout, for measuring on the OP-1 (Chop And Punch's barcpu). The header shows the whole
 * call's cycles a block in thousands, beside "woof": the peak of the last 256 blocks (~0.4 s), then the peak since a word,
 * BYPASS or the position changed (woof.c, WF_CPU). The same source as woof: packing copies ../woof/ in beside this file
 * (DEVELOPING.md "woofcpu"). Woof's own id, file and symbols (Tim: hundekraft treats it as a version of woof), so it replaces Woof and shares its saved words */
#define WF_CPU 1
#include "woof.c"
