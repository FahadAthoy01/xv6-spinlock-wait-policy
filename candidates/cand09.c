// Candidate 09 (AI round 3, Claude Opus 5.5): always yield, no look.
#include "types.h"
#include "plock.h"

int
wait_policy(struct waitinfo *w)
{
  (void)w;
  return WAIT_YIELD;   // never spin
}
