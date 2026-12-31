#!/usr/bin/env python3
"""Writes build/string.cc: ../src/puhuja/string.cc (the singers' vocal folds) with gcc's __builtin_shuffle written as clang's
__builtin_shufflevector, which Emscripten knows. Every shuffle must be found, or the build stops."""
import pathlib, re, sys
here = pathlib.Path(__file__).resolve().parent
text = (here / "../src/puhuja/string.cc").read_text()
wanted = text.count("__builtin_shuffle(")
text, two = re.subn(r"__builtin_shuffle\((\w+), (V16\{\}), I16\{([\d, ]+)\}\)", r"__builtin_shufflevector(\1, \2, \3)", text)
text, one = re.subn(r"__builtin_shuffle\((\w+), I16\{([\d, ]+)\}\)", r"__builtin_shufflevector(\1, \1, \2)", text)
if two + one != wanted:
    sys.exit(f"singer_sources.py: {two + one} of {wanted} shuffles found in src/puhuja/string.cc")
text = re.sub(r'#include "([\w.]+)"', r'#include "../src/puhuja/\1"', text)  # (a -I of that directory would hide the C library's string.h)
out, text = here / "build/string.cc", '#line 1 "../src/puhuja/string.cc"\n' + text
if not out.exists() or out.read_text() != text:
    out.write_text(text)
