
## PROMPT | 2026-12-18 22:11:58 | Claude Opus 5.5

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

## REPLY | 2026-12-18 22:16:32 | Claude Opus 5.5

Round 1 points to one trade-off. A short look followed by yielding (cand03) wins overall. A 10 µs watch before yielding (cand01) wins at 8 CPUs and on elapsed time. My reading is that cand03 is better when other processes can use the CPU. cand01 is better when the CPUs are idle, because then someone is always watching when the lock is freed, so it doesn't sit unused. cand04 showed that extra spinning costs a lot of wait, even when yields return fast. Your elapsed ratios of about 0.6–0.67 leave plenty of room under 1.10, so wait is the thing to push on.

Each new candidate goes after that trade-off in a different way, and each can be cut back to cand01 or cand03 by removing one line.

---

### cand05: Short budget

```c
// Candidate 05 (AI round 2, Claude Opus 5.5): spin-then-yield, short budget.
#include "types.h"
#include "plock.h"

#define SPIN_TICKS 25    // spin budget per acquire: 25 ticks = 2.5 us
#define SPIN_READS 50    // read-only checks per policy call

int
wait_policy(struct waitinfo *w)
{
  if (w->waited < SPIN_TICKS)
    return SPIN_READS;   // holder is probably running: keep watching
  return WAIT_YIELD;     // budget used up: give the CPU away
}
```

**Idea:** This is cand01 with a quarter of the budget, so it falls between cand01 and cand03. From your round-0 numbers, a critical section takes about 2–16 ticks, so 25 ticks still covers one or two lock handoffs. It should spin much less than cand01 and still have a watcher present more often than cand03. Treat it as a point in a sweep: if it beats both, try 10 and 50 next.

### cand06: Probe yield

```c
// Candidate 06 (AI round 2, Claude Opus 5.5): look, yield once, then decide.
#include "types.h"
#include "plock.h"

#define LOOK_READS 50    // first quick look (as in cand03)
#define SPIN_TICKS 100   // total budget, counted from the start of the acquire
#define SPIN_READS 100

int
wait_policy(struct waitinfo *w)
{
  if (w->attempts == 1)
    return LOOK_READS;   // quick look in case the lock is about to be freed
  if (w->attempts == 2)
    return WAIT_YIELD;   // probe: give the CPU away once
  if (w->waited < SPIN_TICKS)
    return SPIN_READS;   // the yield came back fast, so CPUs are idle: watch
  return WAIT_YIELD;     // the yield took long (others ran), or budget used up
}
```

**Idea:** `waited` includes the time spent switched out, so the first yield acts as a test. If other processes ran during it, the yield took long and `waited` is already past the budget, so this behaves like cand03 from then on. If the yield came back fast, the CPUs are idle, so it watches for the rest of the budget like cand01. Delete the third `if` and you get cand03 plus one yield. Delete the second `if` and you get cand01 with a first look.

### cand07: Stop after losing a few races

```c
// Candidate 07 (AI round 2, Claude Opus 5.5): spin until a few lost races, then yield.
#include "types.h"
#include "plock.h"

#define SPIN_TICKS 100   // time cap (as in cand01)
#define SPIN_READS 1000  // long chunk, so most attempts are lost races, not timeouts
#define MAX_LOSSES 3     // lost the race this many times: many waiters ahead of me

int
wait_policy(struct waitinfo *w)
{
  if (w->attempts > MAX_LOSSES)
    return WAIT_YIELD;   // many competitors: my wait will be long, so stop burning CPU
  if (w->waited >= SPIN_TICKS)
    return WAIT_YIELD;   // lock is not moving: holder is probably not running
  return SPIN_READS;     // few competitors: I am probably next, keep watching
}
```

**Idea:** The read loop stops early whenever the lock looks free, so `attempts` mostly counts races this waiter lost to others. Losing several races suggests a long queue ahead, so it yields. A waiter that hasn't lost yet is probably next and keeps watching. That leaves about one or two watchers instead of eight, which is where cand01 spends most of its wait in the 8-CPU, P=8 case. One caveat: how well this works depends on how long 1000 reads take on your setup. If that is much shorter than a critical section, timeouts will count as lost races and it will act more like cand03.

### cand08: Budget, then a short re-look after each yield

```c
// Candidate 08 (AI round 2, Claude Opus 5.5): spin budget, then alternate yield and re-look.
#include "types.h"
#include "plock.h"

#define SPIN_TICKS   50   // first spin budget: 5 us
#define SPIN_READS   100
#define RELOOK_READS 30   // short look after each return from yield

int
wait_policy(struct waitinfo *w)
{
  if (w->waited < SPIN_TICKS)
    return SPIN_READS;    // phase 1: watch while the holder is probably running
  if (w->attempts % 2 == 0)
    return WAIT_YIELD;    // phase 2: yield on every other attempt...
  return RELOOK_READS;    // ...and take a short look after coming back
}
```

**Idea:** In the 8-CPU, P=8 case, most waiters are past their budget and only yield, so when the lock is freed, nobody may be watching. In cand03 and cand01 that probably adds gaps and extra waiting. Here, each waiter takes a short look whenever it comes back from a yield, so there is usually a watcher present without anyone spinning for long. This one is aimed at the noisy case; delete the parity line and it becomes cand01 with a 50-tick budget.

---

**Suggestions:**

- **What I expect:** I can't run these, so treat this as a guess. I expect cand06 and cand05 to be the best chances to beat 0.404. cand08 is most likely to reduce the noisy case, but it may score slightly worse overall.
- **Check the noise source first.** Single runs that range from about 5M to 47M look like the host computer pausing QEMU's CPU threads, not anything the guest is doing. If the host has fewer free cores than 8 vCPUs plus some spare, a paused lock holder will cause long waits under any policy. Run `nproc` on the host and keep other heavy programs closed. If you can't fix that, report the min and max for that case next to the median, so the noise is visible and nobody reads it as a policy effect.
- **Order for ablation:** Run cand05 first, since it is the cand01/cand03 interpolation. Then run cand06, and if it wins, remove its lines one at a time as described above.
