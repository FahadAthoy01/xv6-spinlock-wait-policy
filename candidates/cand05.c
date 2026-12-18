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
