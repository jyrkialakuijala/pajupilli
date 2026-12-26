#!/usr/bin/env python3
"""The orchestra's tones for the ambient synthesizer: pajupilli's own models play single notes, dry, and this packs them.

  tones.py render WORKDIR [NAME ...]   play the notes (one instrument at a time; NAME: only these)
  tones.py pack WORKDIR ...            cut, level, tune and loop them: tones.bin

A held tone is a second or so of its beginning and a loop whose end runs into its start in phase; a struck one is its first
seconds. 24000 Hz (16000 or 12000 where there is nothing above), 8 bits by blocks of 32 samples with a common scale (about 45 dB under the signal, hidden by it)."""
import os, pathlib, struct, subprocess, sys
import numpy as np

HERE = pathlib.Path(__file__).resolve().parent
PROGRAM = HERE.parent / "pajupilli"
# name: (General MIDI program from 0, or -1 for a drum key, -48 for one of the orchestra's kit; the keys; velocity; and played bright: program, velocity, or None)
HELD = {
    "strings": (49, [36, 41, 46, 51, 56, 61, 66, 71, 76, 81], 58, (48, 112)), "horn": (60, [36, 41, 46, 51, 56, 61, 66, 71], 56, (60, 112)),
    "bassoon": (70, [36, 41, 46, 51, 56, 61], 60, (70, 112)), "clarinet": (71, [51, 56, 61, 66, 71, 76, 81], 56, (71, 114)),
    "oboe": (68, [60, 65, 70, 75, 80], 56, (68, 114)), "sax": (65, [50, 55, 60, 65, 70, 75], 52, (65, 112)), "flute": (73, [62, 67, 72, 77, 82], 56, (73, 114)),
    "reedorgan": (20, [36, 43, 50, 57, 64, 71, 78], 64, None), "choir": (52, [43, 48, 53, 58, 63, 68, 73, 78], 58, None),
    "cello": (42, [36, 41, 46, 50, 54, 58, 62, 66, 70], 62, (42, 108)), "piccolo": (72, [76, 81, 86, 91, 96], 58, (72, 112)), "altoflute": (73, [55, 60, 65, 70, 75], 58, (73, 112)), "bassflute": (73, [48, 53, 58, 63, 68], 62, (73, 112)), "trumpet": (56, [55, 60, 65, 70, 75, 80], 50, (56, 104)), "tuba": (58, [31, 36, 41, 46, 51], 54, (58, 108)), "trombone": (57, [40, 45, 50, 55, 60, 65], 54, (57, 108))}
STRUCK = {
    "vibraphone": (11, [55, 62, 69, 76, 83], 72, (11, 112)), "marimba": (12, [43, 50, 57, 64, 71, 78, 85], 74, (12, 122)), "xylophone": (13, [67, 74, 81, 88, 95], 70, (13, 122)),
    "glockenspiel": (9, [79, 86, 93], 66, (9, 116)), "celesta": (8, [60, 67, 74, 81, 88], 72, (8, 120)), "harp": (46, [41, 48, 55, 62, 69, 76, 83], 72, (46, 122)),
    "kalimba": (108, [60, 67, 74], 72, (108, 120)), "bells": (14, [60, 67, 74], 66, (14, 116)), "pizzicato": (45, [36, 43, 50, 57, 64, 71, 78, 85], 70, (45, 116)), "musicbox": (10, [60, 67, 74, 81, 88, 95], 72, None), "bassdrum": (-48, [36, 36, 36], 118, None), "timpani": (47, [40, 40, 45, 45, 50, 50, 55, 55], 74, (47, 114)), "cymbals": (-48, [57, 59, 57], 118, None), "castanets": (-1, [85, 85, 85], 80, None), "woodblock": (115, [60, 67, 74], 80, None)}
ORDER = ["strings", "horn", "bassoon", "clarinet", "oboe", "sax", "flute", "reedorgan", "choir", "trumpet", "tuba", "trombone",
         "vibraphone", "marimba", "xylophone", "glockenspiel", "celesta", "harp", "kalimba", "bells", "castanets", "woodblock"]  # (as the engine's Player0)
# The singers: pajupilli's solo voice on one vowel, in Finnish: a man's low notes, a woman's high ones.
VOWELS = {"aah": "aa", "eeh": "ee", "uuh": "uu", "ooh": "oo", "iih": "ii", "yyh": "yy"}
SINGERS = {"men": ([45, 52, 59], "baritone"), "women": ([62, 69, 76], "soprano"), "profondo": ([33, 38, 43, 48], "profondo")}
ORDER += [*VOWELS, "pizzicato", "musicbox", "cello", "piccolo", "altoflute", "bassflute", "timpani", "cymbals", "bassdrum"]
HARD = {"altoflute": ["-reinstrument", "flute=alto-flute"], "bassflute": ["-reinstrument", "flute=bass-flute"], "vibraphone": ["-reinstrument", "vibraphone=vibraphone-25r"]}  # (hard rattan mallets)


def jobs():
    """Every note list to play: name, or name-bright with every other key."""
    out = {}
    for name, (program, keys, velocity, bright) in {**HELD, **STRUCK}.items():
        out[name] = (program, keys, velocity, name in HELD, HARD[name] if name in ("altoflute", "bassflute") else [])
        if bright:
            out[name + "-bright"] = (bright[0], keys[::2] if len(keys) > 3 else keys, bright[1], name in HELD, HARD.get(name, []))
    out["strings-straight"] = (49, [41, 48, 55, 61, 67, 73, 79], 58, True, [])  # (for the last chord)
    for vowel in VOWELS:
        for who, (keys, voice) in SINGERS.items():
            out[f"{vowel}-{who}"] = (85, keys, 74, True, ["-reinstrument", f"voice-lead=voice-lead:{voice}"])
    return out


APART, LONG = 8.0, 5.6


def midi(program, keys, velocity, held, word=None):
    out = b"\x00\xff\x51\x03" + (500000).to_bytes(3, "big")  # (960 ticks a second)
    channel = 9 if program < 0 else 0
    if program == -48:
        out += bytes([0, 0xC9, 48])
    if program >= 0:
        out += bytes([0, 0xC0 | channel, program])

    def wait(t):
        b = [t & 127]
        while t := t >> 7:
            b.insert(0, t & 127 | 128)
        return bytes(b)

    on = int(960 * (LONG if held else 5))
    for k in keys:
        said = wait(960) + b"\xff\x05" + bytes([len(word)]) + word.encode() + b"\x00" if word else wait(960)
        out += said + bytes([0x90 | channel, k, velocity]) + wait(on) + bytes([0x80 | channel, k, 0]) + wait(int(960 * APART) - 960 - on) + bytes([0xB0 | channel, 11, 127])
    out += b"\x00\xff\x2f\x00"
    return b"MThd" + struct.pack(">IHHH", 6, 0, 1, 480) + b"MTrk" + struct.pack(">I", len(out)) + out


def render(work, names):
    todo = [(n, v) for n, v in jobs().items() if not names or n in names]
    for i, (name, (program, keys, velocity, held, more)) in enumerate(todo):
        (work / f"{name}.mid").write_bytes(midi(program, keys, velocity, held, VOWELS.get(name.split("-")[0])))
        r = subprocess.run([PROGRAM, "-play", work / f"{name}.mid", "-director", "off", "-room", "dry", *more, "-o", work / f"{name}.wav"], capture_output=True, text=True,
                           env={**os.environ, "PJ_SINGER_LANG": "fi", "PJ_LYRICS_TRACE": "1", "PJ_SINGER_STRAIGHT": "0", "PJ_ORCH_KICK": "1",
                                **({"PJ_ARCO_VIB": "0", "PJ_STRINGS_BLEND_VIB": "0", "PJ_STRINGS_BLEND_VIB_TOP": "0"} if name.endswith("-straight") else {})})
        (work / f"{name}.log").write_text(r.stderr + r.stdout)
        good = r.returncode == 0 and (work / f"{name}.wav").exists()
        print(f"{i + 1}/{len(todo)} {name}: {'made' if good else 'FAILED ' + (r.stderr + r.stdout)[-600:]}", flush=True)
        if not good:
            sys.exit(1)


if __name__ == "__main__":
    if sys.argv[1] == "render":
        render(pathlib.Path(sys.argv[2]), sys.argv[3:])
    else:
        from tones_pack import pack
        pack([pathlib.Path(p) for p in sys.argv[2:]], jobs(), ORDER, APART, HERE / "tones.bin")
