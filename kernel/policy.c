// POLICY: the only file the AI candidates may change.
// Decides what a CPU does when the plock is busy.
#include "types.h"
#include "plock.h"

// Baseline policy: pure spinning, like the original xv6 lock (TAS).
// Never waits, never yields: just try the atomic swap again.
int
wait_policy(struct waitinfo *w)
{
  (void)w;
  return 0;
}
