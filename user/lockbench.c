// lockbench: P processes compete for one kernel plock.
// Usage: lockbench P N CS THINK
//   P     number of worker processes
//   N     rounds per process
//   CS    critical-section length (work steps while holding the lock)
//   THINK work steps outside the lock between rounds
#include "kernel/types.h"
#include "user/user.h"

int
main(int argc, char *argv[])
{
  if (argc != 5) {
    printf("usage: lockbench P N CS THINK\n");
    exit(1);
  }
  int p = atoi(argv[1]), n = atoi(argv[2]);
  int cs = atoi(argv[3]), think = atoi(argv[4]);
  uint64 s[5];
  int go[2];

  // Start barrier: children wait on this pipe until all are forked.
  if (pipe(go) < 0) {
    printf("pipe failed\n");
    exit(1);
  }
  lockbench(-1, 0, 0);   // reset shared counter
  lockstat(s, 1);        // reset event counters
  uint64 t0 = lockbench(-2, 0, 0);

  for (int i = 0; i < p; i++) {
    int pid = fork();
    if (pid < 0) {
      printf("fork failed\n");
      exit(1);
    }
    if (pid == 0) {
      char c;
      close(go[1]);
      read(go[0], &c, 1);   // wait for the start signal
      lockbench(n, cs, think);
      exit(0);
    }
  }
  close(go[0]);
  for (int i = 0; i < p; i++)
    write(go[1], "x", 1);  // start all workers together
  close(go[1]);
  for (int i = 0; i < p; i++)
    wait(0);

  uint64 t1 = lockbench(-2, 0, 0);
  uint64 count = lockbench(-1, 0, 0);
  lockstat(s, 1);
  uint64 expected = (uint64)p * n;

  printf("RESULT p=%d n=%d cs=%d think=%d elapsed=%lu count=%lu expected=%lu "
         "acquires=%lu fails=%lu spins=%lu yields=%lu wait=%lu %s\n",
         p, n, cs, think, t1 - t0, count, expected,
         s[0], s[1], s[2], s[3], s[4],
         count == expected ? "OK" : "FAIL");
  exit(0);
}
