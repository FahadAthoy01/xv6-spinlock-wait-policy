Round 2. Same project and same rules as round 1:
- Change ONLY kernel/policy.c, function wait_policy(struct waitinfo *w).
- Return WAIT_YIELD (-1) to give up the CPU, or n >= 0 = spin n read-only steps.
- You may use only w->attempts and w->waited (time ticks, 10 MHz). No new files, no other kernel changes.
- No workload-specific tricks: the TA will test on unseen workloads (other P, CS, THINK, CPU counts).
- Score = geometric mean of (candidate median wait / baseline median wait) over CPUS 1,2,4,8 x 4 workloads. Lower is better. Rejected if elapsed ratio > 1.10.

Round 1 results (median of 5 runs, all ACCEPTED):
| cand | score | elapsed ratio | wait at 8 CPUs, p=8 cs=200 (baseline 48,976,440) |
| cand01 | 0.434 | 0.605 | 5,103,340 (single runs up to 46.7M) |
| cand02 | 0.492 | 0.675 | 18,319,960 |
| cand03 | 0.404 | 0.674 | 12,067,460 (single runs up to 58.9M) |
| cand04 | 0.524 | 0.666 | 29,940,500 |

Observations: the simple policies (cand03, cand01) beat the complex one (cand04).
The 8-CPU, 8-process, cs=200 case is still high and very noisy for all candidates.

Task: write 4 NEW candidates (cand05..cand08) that try to beat cand03's score
while keeping cand01's good elapsed time, and that reduce the noisy 8-CPU case.
For each one: the full policy.c, then 2-3 sentences on the idea and why it should help.
Keep each policy simple enough that we can do ablation later (remove one part at a time).

The round-1 code is below.

### cand01.c
```c
// Candidate 01 (AI round 1, Claude Opus 5.5): spin-then-yield, time budget.
#include "types.h"
#include "plock.h"

// Spin for a short time budget, then give the CPU away.
#define SPIN_TICKS 100   // spin budget per acquire: 100 ticks = 10 us
#define SPIN_READS 100   // read-only checks per policy call

int
wait_policy(struct waitinfo *w)
{
  if (w->waited < SPIN_TICKS)
    return SPIN_READS;   // holder is probably running: keep watching
  return WAIT_YIELD;     // waited too long: holder is probably not running
}
```

### cand02.c
```c
// Candidate 02 (AI round 1, Claude Opus 5.5): growing spins, then yield.
#include "types.h"
#include "plock.h"

// Spin 16, 32, 64, ..., 1024 reads; after that, yield.
#define FIRST_READS 16
#define MAX_TRIES   7

int
wait_policy(struct waitinfo *w)
{
  if (w->attempts > MAX_TRIES)
    return WAIT_YIELD;                        // many failures: stop spinning
  return FIRST_READS << (w->attempts - 1);    // attempts is 1..7 here, so at most 1024
}
```

### cand03.c
```c
// Candidate 03 (AI round 1, Claude Opus 5.5): yield-first.
#include "types.h"
#include "plock.h"

// One short spin; if the lock is still busy, always yield.
#define FIRST_READS 50

int
wait_policy(struct waitinfo *w)
{
  if (w->attempts == 1)
    return FIRST_READS;  // one quick look in case the lock is about to be freed
  return WAIT_YIELD;     // otherwise never burn CPU waiting
}
```

### cand04.c
```c
// Candidate 04 (AI round 1, Claude Opus 5.5): adaptive yield.
#include "types.h"
#include "plock.h"

#define SPIN_TICKS 100   // phase 1: short spin budget
#define SPIN_READS 100
#define LONG_READS 1000
#define AWAY_TICKS 50    // average ticks per attempt that means "others ran while I yielded"

int
wait_policy(struct waitinfo *w)
{
  if (w->waited < SPIN_TICKS)
    return SPIN_READS;                       // phase 1: short spin
  if (w->attempts <= 0)
    return WAIT_YIELD;                       // safety: never divide by zero
  if (w->waited / (uint64)w->attempts >= AWAY_TICKS)
    return WAIT_YIELD;                       // past yields took long: CPU is shared, keep yielding
  if (w->attempts % 8 == 0)
    return WAIT_YIELD;                       // try a yield now and then to test
  return LONG_READS;                         // yields come back fast: spare CPUs, so spin
}
```
