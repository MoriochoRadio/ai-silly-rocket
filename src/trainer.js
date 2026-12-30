// 배우기 지휘: 일꾼 여럿이 쌍둥이 조종사들을 나눠 날리고, 화면 쪽에서 점수를 모아 다음 세대를 만든다.
// 모두가 같은 씨앗으로 같은 두뇌를 만들기 때문에 두뇌를 주고받지 않고 점수만 주고받는다.
(function (R) {
  const workerSrc = () => {
    let S, j, stop = 0;
    const go = () => { if (!j || stop) return; const r = S.evalRange(j.a, j.b); postMessage({ k: 'fit', id: j.id, a: j.a, fa: r.fa, fb: r.fb, snap: S.e.l_hasb() }); };
    self.onmessage = ev => { const m = ev.data;
      if (m.k === 'wasm') S = SRSim(m.b64);
      else if (m.k === 'begin') { j = m; stop = 0; S.set(m.design, 0); S.begin(m); go(); }
      else if (m.k === 'next') { if (!j || m.id !== j.id) return; S.update(m.fa, m.fb, false); if (m.exam) postMessage({ k: 'exam', id: j.id, gen: m.gen, r: S.exam(m.exam, 20) }); go(); }
      else if (m.k === 'stop') { j = null; } };
  };
  R.Trainer = class {
    constructor(sim, o) { this.S = sim; this.o = o || {}; this.ws = []; this.id = 0; this.on = false; this.reset(); }
    reset() { this.gen = 0; this.flights = 0; this.hist = []; this.first = {}; this.rate = null; this.best = 0; this.bestSc = -1; this.bestBrain = null; }
    spawn() {
      if (this.ws.length || this.o.inline) return; const n = this.o.workers || Math.max(1, Math.min(6, (navigator.hardwareConcurrency || 2) - 1));
      try { const u = URL.createObjectURL(new Blob(['(' + R.simSource + ')();\n(' + workerSrc + ')();'], { type: 'text/javascript' })); for (let i = 0; i < n; i++) { const w = new Worker(u); w.onmessage = e => this.got(i, e.data); w.onerror = () => { this.o.inline = true; this.ws = []; if (this.on) this.begin(this.job); }; w.postMessage({ k: 'wasm', b64: ROCKET_WASM }); this.ws.push(w); } } catch (e) { this.o.inline = true; this.ws = []; }
    }
    // job: design, start(경력이면 두뇌), seed
    begin(job) {
      this.reset(); this.spawn(); this.job = job; this.id++; this.on = true; const half = 16, P = 2 * half, n = Math.max(1, this.ws.length);
      const m = Object.assign({ half, kw: 2, sig: job.start ? .07 : .15, lr: job.start ? .02 : .06 }, job); this.m = m; this.S.set(job.design, 0); this.S.begin(m); this.P = P; this.fa = new Float32Array(P); this.fb = new Float32Array(P); this.wait = n; this.t0 = performance.now();
      this.ws.forEach((w, i) => w.postMessage(Object.assign({ k: 'begin', id: this.id, a: Math.round(P * i / n), b: Math.round(P * (i + 1) / n) }, m)));
    }
    got(i, d) {
      if (d.id !== this.id || !this.on) return;
      if (d.k === 'exam') { this.exam(d.r, d.gen); return; }
      this.fa.set(d.fa, d.a); this.fb.set(d.fb, d.a); if (--this.wait === 0) this.finish();
    }
    finish() {
      this.S.update(this.fa, this.fb, true); this.gen++; const hb = this.S.e.l_hasb(); this.flights += this.P * this.m.kw * (hb ? 2 : 1) + 2; this.wait = this.ws.length;
      const late = this.lag(); if (late > 0) { const id = this.id; setTimeout(() => { if (id === this.id && this.on) this.send(); }, late); } else this.send();
    }
    // 구경 속도: 처음에는 천천히, 갈수록 빠르게 날린다. 전속력(full)이면 기다리지 않는다
    lag() { if (this.full) return 0; const n = this.flights, t = (-25 + Math.sqrt(625 + 16 * n)) / 8 * 1000; return Math.min(600, t - (performance.now() - this.t0)); }
    send() {
      const ex = this.gen % 10 === 0 || this.gen < 4; this.ws.forEach((w, i) => w.postMessage({ k: 'next', id: this.id, gen: this.gen, fa: this.fa, fb: this.fb, exam: ex && i === 0 ? 5000 + this.gen * 20 : 0 }));
    }
    exam(r, gen) { this.rate = r.slice(0, 7).map(v => v / 20); this.impact = r[7]; let st = 0; for (let z = 1; z < 7; z++) if (r[z]) st = z; for (let z = 1; z <= st; z++) if (!this.first[z]) this.first[z] = this.flights; this.best = Math.max(this.best, st); const sc = r[5] * 2 + r[6] + r[4] * .1 + r[3] * .01; if (sc >= (this.bestSc ?? -1)) { this.bestSc = sc; this.bestBrain = this.S.mean(); } this.hist.push({ n: this.flights, r: this.rate, g: gen }); const H = this.hist; if (H.length > 5 && H.slice(-5).every(h => h.r[5] >= .95) || this.flights > 6e5) this.on = false; if (this.o.onexam) this.o.onexam(this); } // 다 익혔으면 컴퓨터를 쉬게 한다
    tick(ms) { // 일꾼을 못 쓰는 곳(파일로 연 경우)에서는 화면 사이사이에 조금씩
      if (!this.on || this.ws.length || this.lag() > 0) return; const t = performance.now(); this.k = this.k || 0; do { if (this.k === 0) this.S.e.l_snap(); this.S.e.l_eval(this.k++); if (this.k >= this.P) { this.k = 0; this.S.e.l_update(); this.gen++; this.flights += this.P * this.m.kw * (this.S.e.l_hasb() ? 2 : 1) + 2; if (this.gen % 10 === 0 || this.gen < 4) this.exam(this.S.exam(5000 + this.gen * 20, 20), this.gen); } } while (performance.now() - t < ms);
    }
    stop() { this.on = false; this.id++; this.ws.forEach(w => w.postMessage({ k: 'stop' })); }
  };
})(globalThis.SR = globalThis.SR || {});
