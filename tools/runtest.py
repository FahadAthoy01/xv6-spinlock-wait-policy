#!/usr/bin/env python3
"""P10 test tool: build xv6, run lockbench workloads, give a score.

Usage (from ~/os-p10/xv6-riscv):
  python3 tools/runtest.py --name baseline          # first: save baseline
  python3 tools/runtest.py --name cand01            # score a candidate
Options:
  --cpus 1,2,4,8   CPU counts to test (default 1,2,4,8)
  --runs 5         repeats per workload (default 5)
  --set train      workload set: train or selftest (default train)
  --make "ARGS"    extra make arguments (rarely needed)

Score = geometric mean, over every (CPUs, workload), of
        median wasted-wait time / baseline median wasted-wait time.
Lower is better; the baseline scores 1.000.
A candidate is REJECTED if it does not compile, crashes or hangs,
breaks mutual exclusion (FAIL), or its elapsed-time ratio
(geometric mean vs baseline) is above 1.10.
"""
import argparse, json, math, os, queue, re, statistics, subprocess, sys, threading, time

WORKLOADS = {
    # (P processes, N rounds, CS steps, THINK steps)
    "train": [
        (4, 20000, 100, 100),   # moderate contention
        (8, 10000, 200, 50),    # more processes than CPUs
        (2, 20000, 50, 400),    # light contention
        (8, 5000, 1000, 100),   # long critical section
    ],
    "selftest": [               # different values: imitates the held-out test
        (3, 15000, 150, 80),
        (6, 8000, 400, 200),
        (12, 3000, 300, 300),
    ],
}
BOOT_TIMEOUT = 120
RUN_TIMEOUT = 300
ELAPSED_LIMIT = 1.10
RESULT_RE = re.compile(r"RESULT (.*?) (OK|FAIL)")


class Qemu:
    def __init__(self, cpus, make_args):
        self.p = subprocess.Popen(
            ["make", "-s", "qemu", f"CPUS={cpus}"] + make_args,
            stdin=subprocess.PIPE, stdout=subprocess.PIPE,
            stderr=subprocess.STDOUT, bufsize=0)
        self.q = queue.Queue()
        self.buf = ""
        threading.Thread(target=self._reader, daemon=True).start()

    def _reader(self):
        while True:
            b = self.p.stdout.read(1)
            if not b:
                self.q.put(None)
                return
            self.q.put(b.decode("latin-1"))

    def wait_for(self, regex, timeout):
        end = time.time() + timeout
        while True:
            m = re.search(regex, self.buf)
            if m:
                self.buf = self.buf[m.end():]
                return m
            left = end - time.time()
            if left <= 0:
                raise TimeoutError(f"timeout waiting for {regex!r}")
            try:
                c = self.q.get(timeout=left)
            except queue.Empty:
                continue
            if c is None:
                raise RuntimeError("QEMU exited:\n" + self.buf[-2000:])
            self.buf += c
            if "panic" in self.buf:
                time.sleep(0.5)
                raise RuntimeError("kernel panic:\n" + self.buf[-2000:])

    def send(self, line):
        self.p.stdin.write(line.encode())
        self.p.stdin.flush()

    def close(self):
        try:
            self.send("\x01x")
            self.p.wait(timeout=10)
        except Exception:
            self.p.kill()


def parse(fields):
    d = {}
    for kv in fields.split():
        k, v = kv.split("=")
        d[k] = int(v)
    return d


def run_cpus(cpus, workloads, runs, make_args):
    q = Qemu(cpus, make_args)
    out = {}
    try:
        q.wait_for(r"init: starting sh", BOOT_TIMEOUT)
        q.wait_for(r"\$ ", BOOT_TIMEOUT)
        for w in workloads:
            key = f"cpus={cpus} p={w[0]} n={w[1]} cs={w[2]} think={w[3]}"
            rows = []
            for r in range(runs):
                q.send("lockbench %d %d %d %d\n" % w)
                m = q.wait_for(RESULT_RE.pattern, RUN_TIMEOUT)
                d = parse(m.group(1))
                d["ok"] = m.group(2) == "OK"
                rows.append(d)
                q.wait_for(r"\$ ", 30)
                print(f"  {key} run {r + 1}/{runs}: wait={d['wait']} "
                      f"elapsed={d['elapsed']} {m.group(2)}", flush=True)
            out[key] = rows
    finally:
        q.close()
    return out


def summarize(raw):
    s = {}
    for key, rows in raw.items():
        s[key] = {}
        for f in ("wait", "elapsed", "fails", "spins", "yields"):
            vals = [r[f] for r in rows]
            s[key][f] = {"median": statistics.median(vals),
                         "min": min(vals), "max": max(vals)}
        s[key]["ok"] = all(r["ok"] for r in rows)
    return s


def geomean(xs):
    return math.exp(sum(math.log(max(x, 1e-9)) for x in xs) / len(xs))


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--name", required=True)
    ap.add_argument("--cpus", default="1,2,4,8")
    ap.add_argument("--runs", type=int, default=5)
    ap.add_argument("--set", default="train", choices=WORKLOADS)
    ap.add_argument("--make", default="")
    a = ap.parse_args()
    make_args = a.make.split()
    os.makedirs("results", exist_ok=True)
    tag = a.name if a.set == "train" else f"{a.name}-{a.set}"
    out_path = f"results/{tag}.json"
    base_path = "results/baseline.json" if a.set == "train" \
        else f"results/baseline-{a.set}.json"

    print("Building...", flush=True)
    subprocess.run(["make", "-s", "clean"] + make_args,
                   stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
    b = subprocess.run(["make", "-s", "kernel/kernel", "fs.img"] + make_args,
                       capture_output=True, text=True)
    if b.returncode != 0:
        print(b.stdout[-3000:], b.stderr[-3000:])
        print(f"REJECTED {a.name}: does not compile")
        sys.exit(1)

    raw = {}
    try:
        for c in [int(x) for x in a.cpus.split(",")]:
            print(f"CPUS={c}", flush=True)
            raw.update(run_cpus(c, WORKLOADS[a.set], a.runs, make_args))
    except (TimeoutError, RuntimeError) as e:
        print(e)
        print(f"REJECTED {a.name}: crashed or hung")
        sys.exit(1)

    summ = summarize(raw)
    result = {"name": a.name, "set": a.set, "runs": a.runs,
              "date": time.strftime("%Y-%m-%d %H:%M"),
              "summary": summ, "raw": raw}

    print()
    print(f"{'case':42} {'wait(median)':>14} {'elapsed(median)':>16} ok")
    for k, v in summ.items():
        print(f"{k:42} {v['wait']['median']:>14.0f} "
              f"{v['elapsed']['median']:>16.0f} {'yes' if v['ok'] else 'NO'}")

    if not all(v["ok"] for v in summ.values()):
        print(f"REJECTED {a.name}: mutual exclusion broken (FAIL)")
        sys.exit(1)

    if a.name == "baseline":
        result["score"] = 1.0
        json.dump(result, open(base_path, "w"), indent=1)
        print(f"\nBaseline saved to {base_path}. Score = 1.000 by definition.")
        return

    if not os.path.exists(base_path):
        print(f"No {base_path} yet: run with --name baseline first.")
        sys.exit(1)
    base = json.load(open(base_path))["summary"]
    keys = [k for k in summ if k in base]
    if len(keys) != len(summ):
        print("Warning: baseline was run with different CPUs/workloads; "
              "only matching cases are scored.")
    wr = [summ[k]["wait"]["median"] / base[k]["wait"]["median"] for k in keys]
    er = [summ[k]["elapsed"]["median"] / base[k]["elapsed"]["median"] for k in keys]
    result["score"] = geomean(wr)
    result["elapsed_ratio"] = geomean(er)
    json.dump(result, open(out_path, "w"), indent=1)
    print(f"\nwasted-wait ratio (score) = {result['score']:.3f}   "
          f"elapsed ratio = {result['elapsed_ratio']:.3f}")
    if result["elapsed_ratio"] > ELAPSED_LIMIT:
        print(f"REJECTED {a.name}: elapsed time more than "
              f"{int((ELAPSED_LIMIT - 1) * 100)}% worse than baseline")
        sys.exit(1)
    print(f"ACCEPTED {a.name}: score {result['score']:.3f} "
          f"(lower is better, baseline = 1.000). Saved to {out_path}")


if __name__ == "__main__":
    main()
