# Spin or yield? A better lock-waiting policy for xv6

CSE323 (Operating Systems) project P10, "Spinlocks on many CPUs", by Group 10:
Md Fahad Islam Athoy and Md. Faeim Hasan Shuvo.

When a lock is busy, a CPU can keep **spinning** (checking the lock again and again) or **yield** (give the CPU to another process and try later). Spinning wastes CPU time if the wait is long. Yielding costs a trip through the scheduler. We searched for a waiting **policy** that wastes less CPU time when many CPUs want the same lock. We ran everything in xv6-riscv on QEMU, with 1, 2, 4 and 8 CPUs.

## Result

The best policy (`candidates/cand03.c`) is very simple: take one short look at the lock, and if it is still busy, always yield.

```c
int
wait_policy(struct waitinfo *w)
{
  if (w->attempts == 1)
    return 50;        // one quick look (50 reads) in case the lock is about to be freed
  return WAIT_YIELD;  // otherwise give the CPU away
}
```

| Policy | Wasted wait (vs baseline) | Elapsed time (vs baseline) |
|---|---|---|
| Baseline: pure spinning (TAS) | 1.000 | 1.000 |
| **cand03: short look, then yield** | **0.404** (repeat run: 0.393) | 0.674 (repeat run: 0.662) |
| cand03 on unseen workloads | 0.414 | 0.638 |

On average, cand03 wastes about **60% less** waiting time than pure spinning, and the benchmark finishes about **one third faster**. It scores about the same on workloads it was not tuned on.

## What we learned

- **Ablation:** removing the yield makes the policy much worse (0.40 → 0.74), while removing the short look barely matters (0.40 → 0.42). So yielding does most of the work. Spinning by *reading* the lock instead of swapping it (the TTAS idea) still beats the baseline on its own.
- **More complex was not better.** We tested 11 candidates, including time budgets, exponential backoff and adaptive policies. All of them scored between 0.38 and 0.52, and the extra complexity never paid off.
- **Noise matters.** On 4 and 8 virtual CPUs, single runs of the same case ranged from about 3M to 66M ticks. The same policy moved by up to 0.05 between repeats, so we treat differences smaller than 0.05 as noise.

## How it works

The **mechanism** is fixed. `kernel/plock.c` is a test lock used in process context with interrupts on, so it is allowed to yield. (xv6's real kernel spinlocks run with interrupts off and cannot yield.) Each time the atomic swap fails, the lock asks the policy what to do.

The **policy** in `kernel/policy.c` is the only file that changes. It returns `WAIT_YIELD` or a number of read-only spins. It may only use `struct waitinfo`: the number of failed attempts, and the time waited so far.

**Score:** the geometric mean over 16 cases (CPUs 1/2/4/8 × 4 workloads) of the candidate's median wasted wait divided by the baseline's median wasted wait, using 5 runs per case. Time spent switched out is not counted as waste. A candidate is rejected if it crashes, hangs, breaks mutual exclusion, or is more than 10% slower in elapsed time.

## Repository layout

| Path | What it is |
|---|---|
| `kernel/plock.c`, `kernel/plock.h` | Test lock (mechanism) and event counters |
| `kernel/policy.c` | Waiting policy (baseline in this branch) |
| `user/lockbench.c` | Benchmark: P processes, each doing N rounds of lock, critical section, unlock, think |
| `tools/runtest.py` | Builds xv6, runs every workload, prints the score, ACCEPTED or REJECTED |
| `tools/ailog.py` | Saves AI prompts and replies to `ai-log/` |
| `candidates/` | All 11 candidate policies, the baseline, and the ablation variant |
| `results/` | Raw logs and JSON for every run |
| `ai-log/`, `prompts/` | Every AI prompt and reply (rounds 1 to 3) |

## Run it yourself

You need a RISC-V toolchain and QEMU. On macOS: `brew install riscv64-elf-gcc qemu`.

```sh
python3 tools/runtest.py --name baseline        # measure the baseline first
cp candidates/cand03.c kernel/policy.c          # install a candidate
python3 tools/runtest.py --name cand03          # score it on the training workloads
python3 tools/runtest.py --name cand03 --set selftest   # score it on unseen workloads
```

A full run (4 CPU counts × 4 workloads × 5 runs) takes a while. Use `--cpus 1,2` or `--runs 3` for a quick check.

## AI use

The course asked us to use an AI model to write the policy candidates. Claude (Opus 5.5) wrote the 11 candidates over 3 rounds. We built, tested and measured every candidate ourselves and chose the final policy. Every prompt and every reply is in `ai-log/`.

## Credits

Built on [xv6-riscv](https://github.com/mit-pdos/xv6-riscv) by MIT PDOS (MIT license, see `LICENSE`). The original xv6 README is in `README.xv6`.
