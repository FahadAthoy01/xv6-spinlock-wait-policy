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
