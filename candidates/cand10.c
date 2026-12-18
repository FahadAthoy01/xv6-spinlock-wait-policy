// Candidate 10 (AI round 3, Claude Opus 5.5): spin-then-yield, 1 us budget.
#include "types.h"
#include "plock.h"

#define SPIN_TICKS 10    // 10 ticks = 1 us
#define SPIN_READS 20

int
wait_policy(struct waitinfo *w)
{
  if (w->waited < SPIN_TICKS)
    return SPIN_READS;
  return WAIT_YIELD;
}
