#!/usr/bin/env python3
"""Puts everything the page needs into page.html: index.html, one file that runs from a disk or a server."""
import base64, gzip, json, pathlib
here = pathlib.Path(__file__).resolve().parent
page = (here / "page.html").read_text()
packed = lambda data: base64.b64encode(gzip.compress(data, 9, mtime=0)).decode()
script = lambda text: text.replace("</script", "<\\/script")
winds = {f.stem: base64.b64encode(f.read_bytes()).decode() for f in sorted((here / "cal").glob("*.bin"))}
picture = lambda name: "data:image/webp;base64," + base64.b64encode((here / "painting" / name).read_bytes()).decode()
parts = {
    "@STILL@": picture("still.webp"),
    "@CURTAIN@": picture("curtain.webp"),
    "@ENGINE@": packed((here / "build/engine.wasm").read_bytes()),
    "@GLUE@": packed(((here / "build/engine.js").read_text() + "\n" + (here / "worker.js").read_text()).encode()),
    "@WINDS@": packed(json.dumps(winds).encode()),
    "@PIECES@": script(json.dumps([p for name in ("pieces", "purcell") for p in json.loads((here / f"scores/{name}.json").read_text())], ensure_ascii=False, separators=(",", ":"))),
    "@PLAYERS@": script((here / "players_data.js").read_text() + "\n" + (here / "players.js").read_text()),
    "@MUSIC@": script((here / "music.js").read_text()),
    "@MIXER@": script((here / "mixer.js").read_text()),
}
for mark, text in parts.items():
    assert page.count(mark) == 1, mark
    page = page.replace(mark, text)
(here / "index.html").write_text(page)
print(f"index.html: {len(page.encode()) / 1e6:.1f} MB; " + ", ".join(f"{k.strip('@').lower()} {len(v) / 1e6:.2f}" for k, v in parts.items()))
