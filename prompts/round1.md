I am doing an operating systems course project on the xv6-riscv kernel
(MIT version), running on QEMU. The topic is: how should a CPU wait for a
busy lock? The goal is a waiting POLICY that wastes less CPU time when
many CPUs want the same lock.

MECHANISM (fixed, I cannot change it). A test lock "plock" is used only
from a system call, in process context, with interrupts on, so yield()
is allowed. Its acquire loop is:

  while (__atomic_exchange_n(&lk->locked, 1, __ATOMIC_ACQUIRE) != 0) {
    w.attempts++;
    w.waited = r_time() - start;
    int d = wait_policy(&w);
    if (d == WAIT_YIELD) {
      yield();                       // give the CPU to another process
    } else {
      for (int i = 0; i < d; i++) {  // spin by READING only
        if (__atomic_load_n(&lk->locked, __ATOMIC_RELAXED) == 0)
          break;                     // stop early if the lock looks free
      }
    }
  }

  struct waitinfo {
    int attempts;   // failed swap attempts so far in this acquire
    uint64 waited;  // time waited so far in this acquire, in ticks of
                    // the 10 MHz RISC-V time register
  };
  #define WAIT_YIELD (-1)

POLICY (the only thing I may change). File kernel/policy.c. Baseline:

  #include "types.h"
  #include "plock.h"
  int
  wait_policy(struct waitinfo *w)
  {
    (void)w;
    return 0;       // pure spinning: retry the atomic swap at once
  }

RULES for a candidate:
- Give the complete kernel/policy.c. It may include only "types.h" and
  "plock.h", and must not call any other kernel function.
- The decision may use only the fields of struct waitinfo (and, if you
  want, static variables inside policy.c). It must NOT use any knowledge
  of the benchmark settings, because the policy will also be tested on
  unseen workloads.
- Return WAIT_YIELD or a number >= 0. It must never loop forever.
- No floating point (kernel code).

HOW IT IS SCORED. A benchmark starts P processes; each does N rounds of:
acquire, critical section of CS work steps, release, THINK work steps.
It runs with 1, 2, 4 and 8 CPUs, 5 runs each, and takes the median.
"wait" = CPU time burned while waiting for the lock (time the process
was switched out is NOT counted). Score = geometric mean over all cases
of (candidate median wait / baseline median wait); lower is better. A
candidate is rejected if it is more than 10% slower in elapsed time
(geometric mean), crashes, hangs, or breaks mutual exclusion.

MY BASELINE RESULTS (median of 5 runs; time-register ticks):
cpus P  N      CS   THINK  wait(median)  elapsed(median)
1    4  20000  100  100       2421690        3928030
1    8  10000  200  50        7680430        8181520
1    2  20000  50   400        693620         971720
1    8  5000   1000 100       1677710        2181130
2    4  20000  100  100       2492790        1985620
2    8  10000  200  50        4609560        3051060
2    2  20000  50   400        892950         971800
2    8  5000   1000 100       1221050        1151340
4    4  20000  100  100       7525020        3049960
4    8  10000  200  50       45526050       12573640
4    2  20000  50   400        706500         984810
4    8  5000   1000 100      12024630        3670730
8    4  20000  100  100       4657360        2454410
8    8  10000  200  50       48976440        9373840
8    2  20000  50   400        919390        1014540
8    8  5000   1000 100       8591520        2909640
Note: at 4 and 8 CPUs the runs are very noisy (one case ranged from
3.3 million to 65.7 million between runs).

PLEASE: propose 4 different candidate policies. For each one give
(1) a name, (2) the complete kernel/policy.c, and (3) 2-3 simple
sentences on why it should waste less CPU time. Keep each policy simple
enough that I can explain every line.
