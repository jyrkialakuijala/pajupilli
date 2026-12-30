// One of the page's workers: an engine of its own (build/engine.js, before this in the same script) plays some of a song's parts from a moment to
// its end, as fast as it can, and sends each part's sound by itself. It plays once; the page then throws it away.
onmessage = async ({ data: job }) => {
  const say = [], notes = [];
  try {
    const engine = await PajupilliBaroque({
      noInitialRun: true, print: t => say.push(t), printErr: t => say.push(t), onAbort: why => { throw new Error("the engine stopped: " + why); },
      instantiateWasm: (imports, done) => { WebAssembly.instantiate(job.module, imports).then(x => done(x, job.module), e => postMessage({ error: String(e) })); return {}; },
      preRun: [m => Object.assign(m.ENV, { PJ_THREADS: "1", PJ_ORGAN_THREADS: "1", PJ_ORGAN_RENDER_THREADS: "1", PJ_PLAY_RINGOUT: "6", ...job.knobs })],
      onNote: (t, channel, key, velocity, beat) => notes.push(t, channel, key, velocity, beat),
      onReady: seconds => { const all = new Float64Array(notes); postMessage({ ready: seconds, notes: all }, [all.buffer]); },
      // (16 bits, each piece against its own largest sample: the parts of a long piece are a gigabyte otherwise)
      onSound: (channel, number, sound) => {
        let most = 1e-9; for (const v of sound) most = Math.max(most, Math.abs(v)); const small = new Int16Array(sound.length), k = 32767 / most;
        for (let i = 0; i < small.length; ++i) small[i] = Math.round(sound[i] * k);
        postMessage({ channel, number, small, most, frames: sound.length / 2 }, [small.buffer]);
      },
    });
    engine.FS.mkdirTree("/cal"); for (const [name, bytes] of Object.entries(job.calibrations)) engine.FS.writeFile("/cal/" + name + ".bin", bytes);
    engine.FS.writeFile("/song.mid", job.song);
    const result = engine.ccall("br_play", "number", ["string", "string", "string", "string", "string", "number", "number"], ["/song.mid", job.channels.map(c => "ch" + (c + 1)).join(","), job.rules, job.room, job.style, job.start, job.pitch]);
    postMessage(result ? { error: say.slice(-3).join(" ") || "the engine returned " + result } : { done: true, say });
  } catch (e) { postMessage({ error: String(e && e.message || e), say: say.slice(-5) }); }
};
