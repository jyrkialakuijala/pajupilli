#!/usr/bin/env python3
"""Puts build/engine.wasm and guide.mjs into page.html: index.html; and tones.bin into tones.js beside it (a script, so that it loads from a disk, too)."""
import base64, pathlib
here = pathlib.Path(__file__).resolve().parent
page = (here / "page.html").read_text()
assert page.count("@ENGINE@") == 1
page = page.replace("@ENGINE@", base64.b64encode((here / "build/engine.wasm").read_bytes()).decode())
assert page.count("/*@GUIDE@*/") == 1
page = page.replace("/*@GUIDE@*/", (here / "guide.mjs").read_text().replace("export ", ""))
(here / "index.html").write_text(page)
tones = 'self.TONES = "' + base64.b64encode((here / "tones.bin").read_bytes()).decode() + '";\n'
(here / "tones.js").write_text(tones)
print(f"index.html: {len(page) / 1e6:.2f} MB, tones.js: {len(tones) / 1e6:.2f} MB")
