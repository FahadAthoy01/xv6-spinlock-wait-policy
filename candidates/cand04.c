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
