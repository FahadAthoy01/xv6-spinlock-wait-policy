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
