// MECHANISM for the plock. Frozen: candidates must not change this file.
#include "types.h"
#include "param.h"
#include "memlayout.h"
#include "riscv.h"
#include "spinlock.h"
#include "proc.h"
#include "defs.h"
#include "plock.h"

// Per-CPU event counters, one cache line (64 bytes) per CPU.
struct pstat {
  uint64 v[NSTAT];
  char pad[64 - 8 * NSTAT];
} __attribute__((aligned(64)));

static struct pstat stats[NCPU];

// Add n to counter i of the current CPU.
static void
count(int i, uint64 n)
{
  push_off();
  int c = cpuid();
  pop_off();
  __atomic_fetch_add(&stats[c].v[i], n, __ATOMIC_RELAXED);
}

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
  uint64 spins = 0, yields = 0;
  struct proc *p = myproc();
  uint64 off0 = p->offcpu;   // to subtract time spent switched out

  w.attempts = 0;
  w.waited = 0;

  // Mechanism: the atomic swap takes the lock.
  while (__atomic_exchange_n(&lk->locked, 1, __ATOMIC_ACQUIRE) != 0) {
    w.attempts++;
    w.waited = r_time() - start;

    // Policy: decide how to wait before the next try.
    int d = wait_policy(&w);
    if (d == WAIT_YIELD) {
      yields++;
      yield();
    } else {
      // Spin by reading only, stop early if the lock looks free.
      for (int i = 0; i < d; i++) {
        spins++;
        if (__atomic_load_n(&lk->locked, __ATOMIC_RELAXED) == 0)
          break;
      }
    }
  }

  count(STAT_ACQUIRES, 1);
  count(STAT_FAILS, w.attempts);
  count(STAT_SPINS, spins);
  count(STAT_YIELDS, yields);
  count(STAT_WAIT, (r_time() - start) - (p->offcpu - off0));
}

void
plock_release(struct plock *lk)
{
  __atomic_store_n(&lk->locked, 0, __ATOMIC_RELEASE);
}

// Sum the counters over all CPUs into out[NSTAT]; reset them if asked.
void
plock_stats(uint64 *out, int reset)
{
  for (int i = 0; i < NSTAT; i++) {
    out[i] = 0;
    for (int c = 0; c < NCPU; c++) {
      out[i] += __atomic_load_n(&stats[c].v[i], __ATOMIC_RELAXED);
      if (reset)
        __atomic_store_n(&stats[c].v[i], 0, __ATOMIC_RELAXED);
    }
  }
}
