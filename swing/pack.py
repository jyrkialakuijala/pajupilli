#!/usr/bin/env python3
"""Puts build/engine.wasm and build/crier.wasm into page.html: index.html, one file that runs from a disk or a server."""
import base64, pathlib
here = pathlib.Path(__file__).resolve().parent
page = (here / "page.html").read_text()
for mark, name in (("@ENGINE@", "engine"), ("@CRIER@", "crier")):
    assert page.count(mark) == 1
    page = page.replace(mark, base64.b64encode((here / "build" / (name + ".wasm")).read_bytes()).decode())
(here / "index.html").write_text(page)
