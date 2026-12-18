// MECHANISM for the plock. Frozen: candidates must not change this file.
#include "types.h"
#include "param.h"
#include "memlayout.h"
#include "riscv.h"
#include "spinlock.h"
#include "proc.h"
#include "defs.h"
#include "plock.h"

void
plock_init(struct plock *lk, char *name)
{
  lk->locked = 0;
  lk->name = name;
}

void
plock_acquire(struct plock *lk)
{
  struct waitinfo w;
  uint64 start = r_time();

  w.attempts = 0;
  w.waited = 0;

  // Mechanism: the atomic swap takes the lock.
  while (__atomic_exchange_n(&lk->locked, 1, __ATOMIC_ACQUIRE) != 0) {
    w.attempts++;
    w.waited = r_time() - start;

    // Policy: decide how to wait before the next try.
    int d = wait_policy(&w);
    if (d == WAIT_YIELD) {
      yield();
    } else {
      // Spin by reading only, stop early if the lock looks free.
      for (int i = 0; i < d; i++) {
        if (__atomic_load_n(&lk->locked, __ATOMIC_RELAXED) == 0)
          break;
      }
    }
  }
}

void
plock_release(struct plock *lk)
{
  __atomic_store_n(&lk->locked, 0, __ATOMIC_RELEASE);
}
