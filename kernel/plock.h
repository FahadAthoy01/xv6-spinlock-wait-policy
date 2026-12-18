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

// Event counters (mechanism, frozen). Index into lockstat() results.
#define STAT_ACQUIRES 0  // successful plock_acquire() calls
#define STAT_FAILS    1  // failed atomic swap attempts
#define STAT_SPINS    2  // read-only spin steps while waiting
#define STAT_YIELDS   3  // times a waiter gave up the CPU
#define STAT_WAIT     4  // CPU time burned waiting (ticks), not counting
                         // time this process was switched out
#define NSTAT         5
