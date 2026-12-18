#include "types.h"
#include "riscv.h"
#include "defs.h"
#include "param.h"
#include "memlayout.h"
#include "spinlock.h"
#include "proc.h"
#include "vm.h"
#include "plock.h"

uint64
sys_exit(void)
{
  int n;
  argint(0, &n);
  kexit(n);
  return 0; // not reached
}

uint64
sys_getpid(void)
{
  return myproc()->pid;
}

uint64
sys_fork(void)
{
  return kfork();
}

uint64
sys_wait(void)
{
  uint64 p;
  argaddr(0, &p);
  return kwait(p);
}

uint64
sys_sbrk(void)
{
  uint64 addr;
  int t;
  int n;

  argint(0, &n);
  argint(1, &t);
  addr = myproc()->sz;

  if (t == SBRK_EAGER || n < 0) {
    if (growproc(n) < 0) {
      return -1;
    }
  } else {
    // Lazily allocate memory for this process: increase its memory
    // size but don't allocate memory. If the processes uses the
    // memory, vmfault() will allocate it.
    if (addr + n < addr)
      return -1;
    if (addr + n > TRAPFRAME)
      return -1;
    myproc()->sz += n;
  }
  return addr;
}

uint64
sys_pause(void)
{
  int n;
  uint ticks0;

  argint(0, &n);
  if (n < 0)
    n = 0;
  acquire(&tickslock);
  ticks0 = ticks;
  while (ticks - ticks0 < n) {
    if (killed(myproc())) {
      release(&tickslock);
      return -1;
    }
    sleep_prepare(&ticks);
    release(&tickslock);
    sleep();
    acquire(&tickslock);
  }
  release(&tickslock);
  return 0;
}

uint64
sys_kill(void)
{
  int pid;

  argint(0, &pid);
  return kkill(pid);
}

// return how many clock tick interrupts have occurred
// since start.
uint64
sys_uptime(void)
{
  uint xticks;

  acquire(&tickslock);
  xticks = ticks;
  release(&tickslock);
  return xticks;
}

// lockstat(uint64 *out, int reset): copy the plock counters to user space.
uint64
sys_lockstat(void)
{
  uint64 addr;
  int reset;
  uint64 t[NSTAT];

  argaddr(0, &addr);
  argint(1, &reset);
  plock_stats(t, reset);
  struct proc *p = myproc();
  if (copyout(p->pagetable, p->sz, addr, (char *)t, sizeof(t)) < 0)
    return -1;
  return 0;
}

// ---- P10 benchmark (mechanism, frozen) ----
static struct plock benchlock = { 0, "bench" };
static uint64 bench_count;   // protected by benchlock

// Busy work for n steps (the compiler cannot remove it).
static void
work(int n)
{
  for (int i = 0; i < n; i++)
    __asm__ volatile("nop");
}

// lockbench(rounds, cs, think):
//   rounds > 0 : do `rounds` times: acquire benchlock, critical section
//                of `cs` steps, release, then `think` steps outside.
//   rounds = -1: return the shared counter and reset it to 0.
//   rounds = -2: return the current time-register value.
uint64
sys_lockbench(void)
{
  int rounds, cs, think;

  argint(0, &rounds);
  argint(1, &cs);
  argint(2, &think);

  if (rounds == -1) {
    uint64 c = bench_count;
    bench_count = 0;
    return c;
  }
  if (rounds == -2)
    return r_time();

  for (int r = 0; r < rounds; r++) {
    plock_acquire(&benchlock);
    // Read, wait, then write: if two CPUs were ever inside at the
    // same time, an increment would be lost and the final count wrong.
    uint64 v = __atomic_load_n(&bench_count, __ATOMIC_RELAXED);
    work(cs);
    __atomic_store_n(&bench_count, v + 1, __ATOMIC_RELAXED);
    plock_release(&benchlock);
    work(think);
  }
  return 0;
}
