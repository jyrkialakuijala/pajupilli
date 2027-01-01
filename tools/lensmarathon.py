#!/usr/bin/env python3
"""Lens review of one instrument: 25 reviewers of the general taxonomy over the instrument's own sources.

    tools/lensmarathon.py INSTRUMENT [--backend claude|pi|agy] [--model MODEL] [--parallel N] [--files A,B | --family] [--list]

Copies the sources that name the instrument, their headers and the shared core to a narrowed project, and runs
`lenses review` on it; the result is /home/jyrki/lenses/runs/inst-INSTRUMENT/todo.md. Started again, an unfinished
run goes on from its own snapshot (the tree may have changed since). tools/lensgather.py puts its findings in LensFindings.md.
"""
import argparse, glob, json, os, re, shutil, subprocess, sys, tempfile

REPO = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
RUNS = "/home/jyrki/lenses/runs"
EXPERTS = 25
# Every instrument's review sees these.
CORE = ["instrument.h", "instruments.cc", "designs.cc", "performer.h", "performer.cc", "voice.h", "voice.cc",
        "levels_data.h", "rng.h", "streams.h", "knob.h"]
# Score reading, live playing, the room: not the instrument's own model.
PLUMBING = {"midifile.cc", "midifile.h", "playsong.h", "playread.cc", "playdrums.cc", "playdirect.cc", "playswing.cc",
            "playjazz.cc", "playtiming.cc", "playcolours.cc", "playparts.cc", "playhands.cc", "playensembles.cc",
            "playplaces.cc", "playmotors.cc",
            "main.cc", "live.cc", "musicxml.cc", "keysvideo.cc", "calibrate.cc",
            "director.cc", "ensemble.cc", "room.cc", "busylight.cc", "voicing.cc"}
MAX_LINES = 2500  # a longer .cc outside the core is left out


def text(name):
    with open(f"{REPO}/src/{name}", encoding="utf-8", errors="replace") as f:
        return f.read()


def selected(inst, files=None):
    if files:  # named by hand: for a name that is an ordinary word in the sources ("bass")
        out = set(CORE) | set(files)
        for name in list(out):
            if name.endswith(".cc") and os.path.exists(f"{REPO}/src/{name[:-3]}.h"):
                out.add(name[:-3] + ".h")
        return sorted(out)
    word = re.compile(r"\b" + re.escape(inst) + r"\b")
    out = set(CORE)
    for path in glob.glob(REPO + "/src/*.cc") + glob.glob(REPO + "/src/*.h"):
        name = os.path.basename(path)
        if name in PLUMBING or name in out:
            continue
        body = text(name)
        if word.search(body) and not (name.endswith(".cc") and body.count("\n") > MAX_LINES):
            out.add(name)
    for name in list(out):  # a source is read with its header
        header = name[:-3] + ".h"
        if name.endswith(".cc") and os.path.exists(f"{REPO}/src/{header}"):
            out.add(header)
    return sorted(out)


def family(name):
    """The sources that name one of the family's instruments in quotes, the +FILEs, the shared core."""
    with open(REPO + "/tools/lensfamilies.txt") as f:
        lines = dict(x.split(":", 1) for x in f if x.strip() and not x.startswith("#"))
    if name not in lines:
        sys.exit(f"{name}: not in tools/lensfamilies.txt")
    words = lines[name].split()
    out = {w[1:] for w in words if w.startswith("+")}
    members = [w for w in words if not w.startswith("+")]
    for path in glob.glob(REPO + "/src/*.cc") + glob.glob(REPO + "/src/*.h"):
        base = os.path.basename(path)
        body = text(base)
        if base not in PLUMBING and body.count("\n") <= MAX_LINES and any(f'"{m}"' in body for m in members):
            out.add(base)
    return out


def finished(run):
    try:
        with open(run + "/experts.jsonl") as f:
            return sum(not json.loads(line).get("failed") for line in f if line.strip())
    except FileNotFoundError:
        return 0


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("instrument")
    ap.add_argument("--backend", default="claude")
    ap.add_argument("--model", default="")
    ap.add_argument("--effort", default="")
    ap.add_argument("--parallel", type=int, default=3)
    ap.add_argument("--list", action="store_true", help="only list the files that would be reviewed")
    ap.add_argument("--files", help="the instrument's sources by hand, NAME,NAME (with the shared core), not by its name")
    ap.add_argument("--family", action="store_true", help="INSTRUMENT is a family of tools/lensfamilies.txt")
    a = ap.parse_args()
    names = selected(a.instrument, family(a.instrument) if a.family else a.files.split(",") if a.files else None)
    if a.list:
        print("\n".join(f"{text(n).count(chr(10)):6d} {n}" for n in names))
        return 0
    run = f"{RUNS}/inst-{a.instrument}"
    if finished(run) >= EXPERTS:
        print(f"{run}: complete already")
        return 0
    with tempfile.TemporaryDirectory(prefix="lens-") as tmp:
        project = f"{tmp}/{a.instrument}"
        if os.path.isdir(run + "/snapshot"):
            shutil.copytree(run + "/snapshot", project)
        else:
            os.makedirs(project + "/src")
            for n in names:
                shutil.copy2(f"{REPO}/src/{n}", f"{project}/src/{n}")
        cmd = ["lenses", "review", project, "--run", run, "--backend", a.backend, "--parallel", str(a.parallel),
               "--experts", str(EXPERTS), "--round-size", "5", "--toolkit", "0", "--call-seconds", "1800",
               "--stop-rate", "0"]
        if a.model:
            cmd += ["--model", a.model]
        if a.effort:
            cmd += ["--effort", a.effort]
        return subprocess.run(cmd).returncode


if __name__ == "__main__":
    sys.exit(main())
