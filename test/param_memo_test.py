# woof.c's param_q15 memo (0.18), its OP-1 branch on a stand-in range table, against op1_fx_param_q15 over 20 million
# random words and table changes: python3 param_memo_test.py (needs cc). Dropping the table or word from the key fails it.
import os, subprocess, sys, tempfile
d = os.path.dirname(os.path.abspath(__file__)); src = open(os.path.join(d, '../woof/woof.c')).read()
a = src.index('static int32_t param_q15'); b = src.index('static void decode')
f = src[a:b].replace('#ifdef OP1_HOST', '#if 0').replace('(const int16_t *)(0x01DE5C50 + 5 * 0x30 + i * 6)', '(tab + i * 3)')
PRE = "\n#include <stdint.h>\n#include <stdio.h>\n#include <stdlib.h>\nstatic int16_t tab[12];\nstatic int32_t op1_fx_param_q15(const int16_t *p, int i)   /* op1_plugin.h's, on the stand-in table */\n{ const int16_t *rg = tab + i * 3; int32_t lo = rg[0], hi = rg[1], v = p[i];\n  if (hi <= lo) return v < 0 ? 0 : v; v = (v - lo) * 32767 / (hi - lo); return v < 0 ? 0 : (v > 32767 ? 32767 : v); }\n"
POST = '\nint main(void) { long bad = 0, n = 0; int16_t w[3][8] = {{0}};\n  for (long t = 0; t < 20000000; t++) {\n    int r = rand();\n    if (r % 1000 == 0) { int j = rand() % 12; tab[j] = (int16_t)(rand() % 3 ? rand() % 4000 - 2000 + (j % 3 == 1 ? 30000 : -30000) : 0); }\n    int pos = rand() % 3, i = rand() % 4;\n    if (rand() % 4 == 0) w[pos][i] = (int16_t)(rand() % 3 ? w[pos][i] + rand() % 21 - 10 : rand() - 16384);\n    if (param_q15(pos, w[pos], i) != op1_fx_param_q15(w[pos], i)) bad++; n++; }\n  printf("%ld checks, %ld wrong\\n", n, bad); return bad != 0; }\n'
t = tempfile.mkdtemp(); c = os.path.join(t, 'm.c'); x = os.path.join(t, 'm')
open(c, 'w').write(PRE + f + POST)
subprocess.check_call(['cc', '-O2', c, '-o', x]); sys.exit(subprocess.call([x]))
