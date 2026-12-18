// Ablation of cand03: keep the 50-read look, REMOVE the yield (never yields).
#include "types.h"
#include "plock.h"

int
wait_policy(struct waitinfo *w)
{
  (void)w;
  return 50;   // look again and again, never give up the CPU
}
