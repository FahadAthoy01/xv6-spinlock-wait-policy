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
