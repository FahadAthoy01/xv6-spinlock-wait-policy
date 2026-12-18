// Candidate 02 (AI round 1, Claude Opus 5.5): growing spins, then yield.
#include "types.h"
#include "plock.h"

// Spin 16, 32, 64, ..., 1024 reads; after that, yield.
#define FIRST_READS 16
#define MAX_TRIES   7

int
wait_policy(struct waitinfo *w)
{
  if (w->attempts > MAX_TRIES)
    return WAIT_YIELD;                        // many failures: stop spinning
  return FIRST_READS << (w->attempts - 1);    // attempts is 1..7 here, so at most 1024
}
