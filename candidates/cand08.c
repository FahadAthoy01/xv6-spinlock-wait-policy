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
