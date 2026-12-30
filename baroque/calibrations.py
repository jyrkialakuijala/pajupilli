#!/usr/bin/env python3
"""Collects the winds' calibrations for the page into cal/: python3 calibrations.py [NAME ...]. Each instrument plays one note with ../pajupilli, which
reads its calibration from its cache or, where it has none, learns it (minutes) and stores it; which file that was, strace tells. To be run again
when a wind of ../src has been calibrated anew."""
import pathlib, re, shutil, subprocess, sys, tempfile, time
here = pathlib.Path(__file__).resolve().parent
NAMES = ["baroque-flute", "flute", "soprano-recorder", "alto-recorder", "recorder", "tenor-recorder", "bass-recorder", "baroque-oboe", "oboe", "english-horn",
         "classical-clarinet", "clarinet", "bassoon", "trumpet", "horn"]
(here / "cal").mkdir(exist_ok=True)
names = sys.argv[1:] or NAMES
sizes = {p.stat().st_size for p in (here / "cal").glob("*.bin")}
with tempfile.TemporaryDirectory() as tmp:
    song = pathlib.Path(tmp) / "note.mid"
    track = bytes([0, 0xC0, 73, 0, 0x90, 67, 80, 96, 0x80, 67, 0, 0, 0xFF, 0x2F, 0])
    song.write_bytes(b"MThd" + bytes([0, 0, 0, 6, 0, 0, 0, 1, 0, 96]) + b"MTrk" + len(track).to_bytes(4, "big") + track)
    for name in names:
        t = time.time()
        run = subprocess.run(["strace", "-f", "-e", "trace=openat,rename", here / "../pajupilli", "-play", song, "-reinstrument", f"*={name}", "-room", "dry",
                              "-o", pathlib.Path(tmp) / "note.wav"], capture_output=True, text=True, env={"HOME": str(pathlib.Path.home()), "PATH": "/usr/bin:/bin",
                              "PJ_THREADS": "1", "PJ_PLAY_UNTIL": "0.2"})
        files = [pathlib.Path(f) for f in re.findall(r'"([^"]*/cal-[0-9a-f]{16}\.bin)"', run.stderr)]
        files = [f for f in dict.fromkeys(files) if f.exists()]
        if len(files) != 1:
            sys.exit(f"{name}: {len(files)} calibrations read, not one: {files}\n" + run.stderr[-600:])
        sizes.add(files[0].stat().st_size)
        if len(sizes) != 1:
            sys.exit(f"{name}: calibrations of different sizes: {sizes}")
        shutil.copyfile(files[0], here / "cal" / f"{name}.bin")
        print(f"{name}: {files[0].name}, {time.time() - t:.0f} s", flush=True)
