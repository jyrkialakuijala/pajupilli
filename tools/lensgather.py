#!/usr/bin/env python3
"""Gather the lens reviews' findings into one document, LensFindings.md, for whoever fixes them. Nothing is fixed here.

    tools/lensgather.py INSTRUMENT [INSTRUMENT ...]

A section for each finished run (/home/jyrki/lenses/runs/inst-INSTRUMENT/todo.jsonl, 25 reviewers), appended in the order
given; an instrument already in the document is left as it is. notes.md in a run's folder goes in under its heading.
"""
import fcntl, json, os, sys, tempfile

REPO = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
RUNS, OUT = "/home/jyrki/lenses/runs", REPO + "/LensFindings.md"
HEAD = """# Lens review findings, instrument by instrument

Found by 25 reviewers an instrument (`tools/lensmarathon.py`), gathered by `tools/lensgather.py`. Findings only: nothing here is fixed.
Written by models that read the sources, and checked by a model, not by a person: check each against the source before changing anything.
The shared files are read in every run, so a finding can come back under another number: those marked "recorded" have their number in
`LensFixes.md` already. Priority 0 .. 1, severity 0 .. 5.
"""


def rows(name):
    with open(f"{RUNS}/inst-{name}/{{}}.jsonl".format("experts")) as f:
        experts = [json.loads(x) for x in f if x.strip()]
    with open(f"{RUNS}/inst-{name}/todo.jsonl") as f:
        return sum(not e.get("failed") for e in experts), [json.loads(x) for x in f if x.strip()]


def members(name):
    with open(REPO + "/tools/lensfamilies.txt") as f:
        for line in f:
            if line.startswith(name + ":"):
                return " Instruments: " + ", ".join(w for w in line.split(":", 1)[1].split() if not w.startswith("+")) + "."
    return ""


def main():
    if len(sys.argv) < 2:
        sys.exit(__doc__)
    lock_path = OUT + ".lock"
    with open(lock_path, "w") as lock:
        fcntl.flock(lock, fcntl.LOCK_EX)
        doc = open(OUT).read() if os.path.exists(OUT) else HEAD
        fixes = open(REPO + "/LensFixes.md").read()
        changed = False
        for name in sys.argv[1:]:
            if f"\n## {name}\n" in doc:
                print(name, "is in the document already")
                continue
            done, items = rows(name)
            if done < 25:
                print(f"{name}: {done} of 25 reviewers, not gathered")
                continue
            s = f"\n## {name}\n\n{done} reviewers, {len(items)} findings.{members(name)}\n"
            notes = f"{RUNS}/inst-{name}/notes.md"
            if os.path.exists(notes):
                s += "\n" + open(notes).read().strip() + "\n"
            for d in items:
                seen = " (recorded in LensFixes.md)" if d["id"] in fixes else ""
                s += (f"\n### {d['id']} {d['title']}{seen}\n\n"
                      f"- Where: `{d['file']}:{d['line_start']}-{d['line_end']}`; priority {d['priority']:.2f}, severity {d['severity']:.1f}, "
                      f"{d['verdict']}, {len(d['supporters'])} reviewer(s)\n"
                      f"- Claim: {d['claim']}\n- Consequence: {d['consequence']}\n- Suggested: {d['suggested_action']}\n- Done when: {d['acceptance_check']}\n")
            doc += s
            changed = True
            print(f"{name}: {len(items)} findings gathered")
        if changed:
            fd, tmp = tempfile.mkstemp(dir=REPO, prefix=".LensFindings-")
            try:
                with os.fdopen(fd, "w") as f:
                    f.write(doc)
                os.replace(tmp, OUT)
            except BaseException:
                if os.path.exists(tmp):
                    os.remove(tmp)
                raise


if __name__ == "__main__":
    main()
