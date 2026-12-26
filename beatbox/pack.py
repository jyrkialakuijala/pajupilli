#!/usr/bin/env python3
"""Puts build/engine.wasm into page.html: index.html, one file that runs from a disk or a server."""
import base64, pathlib
here = pathlib.Path(__file__).resolve().parent
page = (here / "page.html").read_text()
mark = "@ENGINE@"
assert page.count(mark) == 1
(here / "index.html").write_text(page.replace(mark, base64.b64encode((here / "build/engine.wasm").read_bytes()).decode()))
