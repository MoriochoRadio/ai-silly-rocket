// 소리도 전부 그 자리에서 만든다
(function (R) {
  let ac, out, on = true, noise, rum, rg, last = 0;
  const init = () => { if (ac || !(globalThis.AudioContext || globalThis.webkitAudioContext)) return; ac = new (globalThis.AudioContext || globalThis.webkitAudioContext)(); out = ac.createGain(); out.gain.value = .5; const c = ac.createDynamicsCompressor(); out.connect(c); c.connect(ac.destination); noise = ac.createBuffer(1, ac.sampleRate, ac.sampleRate); const d = noise.getChannelData(0); for (let i = 0; i < d.length; i++) d[i] = Math.random() * 2 - 1; const s = ac.createBufferSource(); s.buffer = noise; s.loop = true; const f = ac.createBiquadFilter(); f.type = 'lowpass'; f.frequency.value = 260; rg = ac.createGain(); rg.gain.value = 0; s.connect(f); f.connect(rg); rg.connect(out); s.start(); };
  const env = (g, t, a, d) => { g.gain.setValueAtTime(0.0001, t); g.gain.linearRampToValueAtTime(a, t + .006); g.gain.exponentialRampToValueAtTime(.0001, t + d); };
  const tone = (f0, f1, d, a, type, at) => { if (!ac || !on) return; const t = ac.currentTime + (at || 0), o = ac.createOscillator(), g = ac.createGain(); o.type = type || 'triangle'; o.frequency.setValueAtTime(f0, t); o.frequency.exponentialRampToValueAtTime(f1, t + d); env(g, t, a, d); o.connect(g); g.connect(out); o.start(t); o.stop(t + d + .05); };
  const hiss = (fc, d, a, q) => { if (!ac || !on) return; const t = ac.currentTime, s = ac.createBufferSource(), f = ac.createBiquadFilter(), g = ac.createGain(); s.buffer = noise; f.type = q ? 'bandpass' : 'lowpass'; f.frequency.setValueAtTime(fc, t); f.frequency.exponentialRampToValueAtTime(Math.max(60, fc * .2), t + d); env(g, t, a, d); s.connect(f); f.connect(g); g.connect(out); s.start(t, Math.random() * .5); s.stop(t + d + .05); };
  R.sound = {
    init, set(v) { on = v; if (rg && !v) rg.gain.value = 0; if (v) { init(); if (ac && ac.state === 'suspended') ac.resume(); } }, get on() { return on; },
    boom(p, near) { if (!ac || !on || ac.currentTime - last < .05) return; last = ac.currentTime; const k = Math.min(1, .25 + p * .06) * (near ? 1 : .25); hiss(900 + p * 60, .35 + Math.min(.9, p * .08), k * .9); tone(190, 42, .3 + Math.min(.4, p * .03), k, 'sine'); },
    engine(v) { if (rg) rg.gain.setTargetAtTime(on ? v * .5 : 0, ac.currentTime, .08); },
    stick() { tone(520, 700, .07, .2); hiss(3000, .05, .15, 1); }, peel() { hiss(2400, .12, .25, 1); }, tilt() { tone(380, 430, .05, .15); },
    part(t) { if (t === 15) { tone(700, 420, .16, .3, 'sawtooth'); } else if (t === 18) for (const f of [131, 185, 208, 277]) tone(f, f * .99, 1.1, .16); else if (t === 13) hiss(5000, .06, .4, 1); else if (t === 19) hiss(1200, .14, .4); },
    win() { [523, 659, 784, 1047, 784, 1047].forEach((f, i) => tone(f, f, .22, .22, 'triangle', i * .11)); }, step() { tone(660, 880, .14, .2); },
  };
})(globalThis.SR = globalThis.SR || {});
