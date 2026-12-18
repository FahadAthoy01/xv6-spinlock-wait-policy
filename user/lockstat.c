// lockstat: print the plock event counters.
// Usage: lockstat        (print)
//        lockstat reset  (print, then reset to zero)
#include "kernel/types.h"
#include "user/user.h"

int
main(int argc, char *argv[])
{
  uint64 s[5];

  if (lockstat(s, argc > 1) < 0) {
    printf("lockstat failed\n");
    exit(1);
  }
  printf("acquires=%lu fails=%lu spins=%lu yields=%lu wait=%lu\n",
         s[0], s[1], s[2], s[3], s[4]);
  exit(0);
}
