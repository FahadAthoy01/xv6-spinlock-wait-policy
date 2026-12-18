// Candidate 11 (AI round 3, Claude Opus 5.5): short budget, stop after lost races.
#include "types.h"
#include "plock.h"

#define SPIN_TICKS 25
#define SPIN_READS 200
#define MAX_LOSSES 2

int
wait_policy(struct waitinfo *w)
{
  if (w->attempts > MAX_LOSSES)
    return WAIT_YIELD;
  if (w->waited >= SPIN_TICKS)
    return WAIT_YIELD;
  return SPIN_READS;
}
