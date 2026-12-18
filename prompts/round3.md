Round 3. Same rules as before.

Repeat check: I ran the two best again (5 runs each, same settings).
| cand | first score | repeat score | elapsed (first / repeat) |
| cand03 | 0.404 | 0.393 | 0.674 / 0.662 |
| cand05 | 0.376 | 0.428 | 0.625 / 0.681 |
So the same policy moves by up to 0.05 between repeats; differences below ~0.05 are noise.
cand03 and cand05 are tied, and we treat cand03 as current best because it is simplest.

Round 2 full results: cand05 0.376/0.625, cand06 0.483/0.752, cand07 0.455/0.609, cand08 0.485/0.673.
cand06 and cand08 (more complex) were worse, same as cand04 in round 1.
8-CPU p=8 cs=200 is still the noisiest case: single runs range from about 3M to 66M wait for every policy.
The host Mac has 10 cores (a mix of fast and power-saving cores) and runs 8 vCPUs.

Task: write 3 NEW candidates (cand09..cand11) that you expect to beat cand03 by MORE than 0.05,
or explain honestly if you think the simple "short look, then yield" family is already near the best
this mechanism allows. Same format: full policy.c, then 2-3 sentences on the idea.
Keep them simple (for ablation) and with no workload-specific tricks.
