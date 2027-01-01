// Tries the page in a real browser (Chrome without a window): a piece plays, the notes go by, players are silenced and heard alone, the instrument and
// the continuo change, it goes on from another place, a MIDI file of one's own opens, a phone's width. 
// node browser.mjs FOLDER [playing|friends|own|large|sung] (a folder for pictures and the browser's own files; one part of it only: they may run at the same time, in folders of their own)
import fs from "node:fs"; import path from "node:path"; import { spawn } from "node:child_process"; import { createRequire } from "node:module";
const only = process.argv[3], part = n => !only || only === n, M = createRequire(import.meta.url)("./music.js"), folder = path.resolve(process.argv[2] || "build/browser"); fs.mkdirSync(folder, { recursive: true });
const chrome = spawn(process.env.CHROME || "google-chrome", ["--headless=new", "--disable-gpu", "--mute-audio", "--no-first-run", "--autoplay-policy=no-user-gesture-required", "--remote-debugging-port=0", "--user-data-dir=" + folder + "/profile", "--window-size=1280,1000", "about:blank"], { stdio: ["ignore", "ignore", "pipe"] });
const url = await new Promise((yes, no) => { let t = ""; chrome.stderr.on("data", d => { t += d; const m = t.match(/ws:\/\/\S+/); if (m) yes(m[0]); }); chrome.on("exit", () => no(new Error(t))); setTimeout(() => no(new Error("no browser: " + t)), 40000); });
const list = await (await fetch(url.replace("ws:", "http:").replace(/\/devtools.*/, "/json"))).json(), ws = new WebSocket(list.find(x => x.type === "page").webSocketDebuggerUrl); await new Promise(r => ws.onopen = r);
let id = 0, failed = 0; const waiting = {}, errors = [];
ws.onmessage = m => { const d = JSON.parse(m.data); if (d.id) waiting[d.id](d); else if (d.method === "Runtime.exceptionThrown") errors.push(d.params.exceptionDetails.exception?.description || d.params.exceptionDetails.text); };
const cmd = (method, params = {}) => new Promise(r => { waiting[++id] = r; ws.send(JSON.stringify({ id, method, params })); }), wait = ms => new Promise(r => setTimeout(r, ms));
const run = async x => { const r = (await cmd("Runtime.evaluate", { expression: x, returnByValue: true, awaitPromise: true })).result; if (r.exceptionDetails) throw new Error(x + ": " + r.exceptionDetails.exception?.description); return r.result.value; };
const check = (ok, t) => { if (!ok) failed++; console.log((ok ? "ok   " : "FAIL ") + t); }, picture = async (n, full) => fs.writeFileSync(`${folder}/${n}.png`, Buffer.from((await cmd("Page.captureScreenshot", full ? { captureBeyondViewport: true, clip: { x: 0, y: 0, scale: 1, width: await run("document.documentElement.clientWidth"), height: await run("document.documentElement.scrollHeight") } } : {})).result.data, "base64"));
const click = async q => { await run(`document.querySelector(${JSON.stringify(q)}).click()`); await wait(80); }, text = q => run(`document.querySelector(${JSON.stringify(q)}).textContent`), change = (q, v) => run(`{ const e = document.querySelector(${JSON.stringify(q)}); e.value = ${JSON.stringify(v)}; e.oninput?.(); e.onchange?.(); }`);
const until = async (x, ms) => { for (let t = 0; t < ms; t += 200) { if (await run(x)) return true; await wait(200); } return false; }, seconds = async () => { const [m, s] = (await text("#time")).split(" ")[0].split(":"); return 60 * m + +s; };
const plays = async (what, ms = 40000) => { const from = Date.now(), t = await seconds(), ok = await until(`(() => { const [m, s] = document.querySelector("#time").textContent.split(" ")[0].split(":"); return 60 * m + +s >= ${t + 2}; })()`, ms); check(ok, `${what}, ${((Date.now() - from) / 1000 - 2).toFixed(1)} s after it was asked`); };
try {
  await cmd("Runtime.enable"); await cmd("Page.enable"); await cmd("Emulation.setDeviceMetricsOverride", { width: 1280, height: 1000, deviceScaleFactor: 1, mobile: false });
  await cmd("Page.navigate", { url: new URL("index.html", import.meta.url).href });
  check(await until(`document.querySelector("#play") && !document.querySelector("#play").disabled`, 60000), "the instruments are unpacked"); check(await run(`document.querySelectorAll(".piece").length`) >= 25, "the shelf is full");
  if (part("playing")) {
  await click("#play"); await plays("the first piece plays"); check(await until(`[...document.querySelectorAll(".player")].every(p => +p.style.getPropertyValue("--loud") > 0)`, 15000), "every player sounds"); await picture("plays", true); console.log("     " + await text("#load"));
  await click("#solo0"); check(await run(`document.querySelectorAll(".player.off").length === document.querySelectorAll(".player").length - 1`), "one alone"); await click("#solo0"); await click("#mute1"); check(await run(`document.querySelectorAll(".player.off").length === 1`), "one silent"); await click("#mute1");
  await run(`{ const e = document.querySelector("#plays0"); e.value = "oboe"; e.onchange(); }`); await plays("the oboe takes the recorder's part"); await change("#keyboard", "organ"); check(await run(`document.querySelector("#pick").value`) === "0,0", "the menu shows the piece"); await plays("and the organ the harpsichord's");
  await run(`document.querySelector("#whole").focus(), document.querySelector("#whole").onkeydown({ key: "End", preventDefault() {} })`); check(await until(`document.querySelector("#play").textContent === "Play"`, 60000), "it ends, and is ready to begin again");
  check(/^[1-9]\d* ornaments/.test(await text("#learnedsays")), "learned ornaments: " + await text("#learnedsays")); await run(`{ const e = document.querySelector("#plays0"); e.value = "flute"; e.onchange(); }`); check(await run(`document.querySelector("#plays0").value === "flute" && document.querySelector("#learned").checked`), "and another instrument with them"); await click("#play"); await plays("and they play"); await picture("learned", true); await click("#learned"); check(await text("#learnedsays") === "", "and off");
  }
  if (part("friends")) { if (!await run(`document.querySelector("#learned").checked`)) await click("#learned");
  await click("#m9-0"); await plays("Vivaldi's storm plays"); check(/storm/.test(await text("#friendsays")), "the friends: " + await text("#friendsays")); await wait(8000); { const t = await seconds(); await wait(6000); check(await seconds() - t > 4.5, "without a gap: " + await text("#load")); }
  await run(`document.querySelector("#friends").click()`); check(await text("#friendsays") === "", "and each for himself"); await plays("it plays without them too");
  }
  if (part("large")) {
  await click("#m2-0"); await plays("the largest piece plays"); await wait(12000); const t = await seconds(); await wait(8000); check(await seconds() - t > 6.5, "without a gap: " + await text("#load")); await run(`scrollTo(0, 0)`); await picture("large", true); await click("#play");
  }
  if (part("sung")) {
  const first = await run(`[...document.querySelectorAll("#purcell .kind:first-child .moves button")].findIndex(b => b.textContent === "When I am laid in earth")`), id = await run(`[...document.querySelectorAll("#purcell .kind:first-child .moves button")][${first}]?.id`);
  await run(`{ const g = CanvasRenderingContext2D.prototype, was = g.strokeText; window.said = []; g.strokeText = function (t, ...a) { said.push(t); return was.call(this, t, ...a); }; }`);
  await click("#" + id); await plays("Dido's lament plays", 60000); check(await run(`document.querySelector("#plays3").value === "mezzo"`), "a mezzo sings Dido"); await run(`{ const e = document.querySelector("#whole"); e.onkeydown({ key: "ArrowRight", preventDefault() {} }); e.onkeydown({ key: "ArrowRight", preventDefault() {} }); }`);
  check(await until(`["laid", "earth,", "wrongs"].every(w => said.includes(w))`, 60000), "her words go by: " + await run(`[...new Set(said)].join(" ")`)); check(await until(`+document.querySelector("#player3").style.getPropertyValue("--loud") > 0.2`, 30000), "and she is heard"); await run(`scrollTo(0, 0)`); await picture("sung", true); console.log("     " + await text("#load")); await click("#play");
  }
  if (part("own")) {
  const own = M.writeMidi({ title: "Own", by: "", tempo: [[0, 90]], meters: [[0, 4, 4]], parts: [["Clarinetto", "clarinet", 62], ["Fagotto", "bassoon", 45]].map(([name, instrument, key]) => ({ name, instrument, notes: Array.from({ length: 32 }, (_, k) => ({ on: k * 480, length: 440, key: key + [0, 4, 7, 5, 2, 7, 4, 0][k & 7] })) })) });
  await run(`(async () => { const d = new DataTransfer(); d.items.add(new File([new Uint8Array(${JSON.stringify([...own])})], "own.mid")); const e = document.querySelector("#file"); e.files = d.files; e.onchange(); })()`);
  check(await until(`document.querySelector("#pick").selectedOptions[0].textContent === "own" && document.querySelector("#plays0").value === "clarinet" && document.querySelector("#plays1").value === "bassoon"`, 5000), "a file of one's own, its instruments known by their names"); await click("#play"); await plays("and it plays");
  await run(`{ const was = URL.createObjectURL.bind(URL); URL.createObjectURL = b => { if (b.type === "audio/wav") window.saved = b; return was(b); }; HTMLAnchorElement.prototype.click = () => {}; }`);
  check(await until(`!document.querySelector("#save").disabled`, 40000), "every part is made to its end"); await click("#save"); check(await until(`!!window.saved`, 10000), "it is saved");
  const w = await run(`(async () => { const s = new Int16Array(await window.saved.slice(44).arrayBuffer()); let gaps = 0, e = 0, n = 0; const part = 9600; for (let i = 0; i + part <= 20 * 96000; i += part) { let q = 0; for (let k = i; k < i + part; ++k) q += s[k] * s[k]; gaps += q / part < 900; e += q; n += part; } return { seconds: s.length / 96000, gaps, db: 10 * Math.log10(e / n / 32768 ** 2) }; })()`);
  check(w.seconds > 21 && w.db > -35 && w.gaps < 5, `the file: ${w.seconds.toFixed(1)} s, ${w.db.toFixed(1)} dB, ${w.gaps} tenths of a second without sound`);
  await cmd("Emulation.setDeviceMetricsOverride", { width: 380, height: 800, deviceScaleFactor: 1, mobile: true }); await wait(400); check(await run(`document.documentElement.scrollWidth <= 380`), "it fits a phone"); await picture("phone", true);
  await click("#play");
  }
  check(errors.length === 0, "no errors " + errors.join("; "));
} catch (e) { failed++; console.log("FAIL " + e.message); await picture("failed").catch(() => {}); } finally { chrome.kill(); }
process.exit(failed ? 1 : 0);
