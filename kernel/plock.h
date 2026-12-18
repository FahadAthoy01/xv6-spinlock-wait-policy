// plock: a test lock for the P10 project.
// Used only from system calls (process context, interrupts on),
// so a waiting process is allowed to give up the CPU with yield().
struct plock {
  uint locked;   // 0 = free, 1 = held
  char *name;
};

// What a waiting CPU knows. The policy may use ONLY this.
struct waitinfo {
  int attempts;   // failed swap attempts so far in this acquire
  uint64 waited;  // time spent waiting so far (time-register ticks)
};

// Return value of wait_policy():
//   WAIT_YIELD  -> give up the CPU, then try again
//   n >= 0      -> spin (read the lock) up to n times, then try again
#define WAIT_YIELD (-1)
