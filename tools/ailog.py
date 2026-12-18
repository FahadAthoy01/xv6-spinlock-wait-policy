#!/usr/bin/env python3
"""P10 AI-use log: saves every prompt and every reply, with time and model.

Copy the text (Cmd+C), then run ONE of these from ~/os-p10/xv6-riscv:
  python3 tools/ailog.py prompt  --model "Claude Opus 5.5" --topic cand01
  python3 tools/ailog.py reply   --model "Claude Opus 5.5" --topic cand01
The copied text is read from the Mac clipboard (pbpaste) and appended to
ai-log/<topic>.md with a timestamp. Use --file PATH instead of the clipboard
to log the contents of a file.
  python3 tools/ailog.py list    # show all log files and entry counts
"""
import argparse, datetime, glob, os, subprocess, sys

LOGDIR = "ai-log"


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("kind", choices=["prompt", "reply", "list"])
    ap.add_argument("--model", default="")
    ap.add_argument("--topic", default="general")
    ap.add_argument("--file")
    a = ap.parse_args()
    os.makedirs(LOGDIR, exist_ok=True)

    if a.kind == "list":
        for f in sorted(glob.glob(f"{LOGDIR}/*.md")):
            text = open(f).read()
            print(f"{f}: {text.count('## PROMPT')} prompts, "
                  f"{text.count('## REPLY')} replies")
        return

    if not a.model:
        sys.exit("Please give --model (which AI you used).")
    if a.file:
        text = open(a.file).read()
    else:
        text = subprocess.run(["pbpaste"], capture_output=True,
                              text=True).stdout
    if not text.strip():
        sys.exit("Nothing to log: the clipboard (or file) is empty.")

    path = f"{LOGDIR}/{a.topic}.md"
    now = datetime.datetime.now().strftime("%Y-%m-%d %H:%M:%S")
    with open(path, "a") as f:
        f.write(f"\n## {a.kind.upper()} | {now} | {a.model}\n\n")
        f.write(text.rstrip() + "\n")
    print(f"Logged {a.kind} ({len(text)} characters) to {path}")


if __name__ == "__main__":
    main()
