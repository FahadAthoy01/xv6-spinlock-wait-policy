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
