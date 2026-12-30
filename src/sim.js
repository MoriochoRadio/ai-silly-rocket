// WebAssembly 물리를 감싸는 얇은 껍질. 화면과 일꾼(worker)이 같이 쓴다.
(function () {
  const src = function () { (typeof globalThis !== 'undefined' ? globalThis : self).SRSim = function (b64) {
    const bin = typeof atob === 'function' ? Uint8Array.from(atob(b64), c => c.charCodeAt(0)) : new Uint8Array(Buffer.from(b64, 'base64'));
    const e = new WebAssembly.Instance(new WebAssembly.Module(bin), {}).exports, io = new Uint8Array(e.memory.buffer, e.io_ptr(), 1024), fo = new Float32Array(e.memory.buffer, e.fo_ptr(), 1024), NP = e.param_count();
    const put = d => { io[0] = d.length; d.forEach((p, i) => { io[1 + i * 4] = p.t; io[2 + i * 4] = p.x; io[3 + i * 4] = p.y; io[4 + i * 4] = p.r || 0; }); };
    const S = {
      e, fo, io, NP,
      parts() { const n = e.part_table(), a = []; for (let i = 0; i < n; i++) { const o = fo.subarray(i * 8, i * 8 + 8); a.push({ w: o[0], h: o[1], kind: o[2], dry: o[3], fuel: o[4], thrust: o[5], tol: o[6], tape: o[7] }); } return a; },
      // 로켓을 얹는다. ok가 아니면 loose에 이어지지 않은 부품 번호가 들어 있다. blocked는 분사구가 막힌 엔진
      set(d, slot) { if (!d.length) return { ok: false, core: false, loose: [], blocked: [] }; put(d); const ok = !!e.set_design(slot || 0), f = d.map((_, i) => io[600 + i]); return { ok, core: ok || !!io[599], loose: ok ? [] : d.map((_, i) => i).filter(i => f[i] === 255), blocked: ok ? d.map((_, i) => i).filter(i => f[i]) : [] }; },
      random(seed, silly) { const n = e.random_make(seed >>> 0, silly), d = []; for (let i = 0; i < n; i++) d.push({ t: io[1 + i * 4], x: io[2 + i * 4], y: io[3 + i * 4], r: io[4 + i * 4] }); return d; },
      check() { e.check(); return { code: fo[0], twr: fo[1], height: fo[2], hit: fo[3], left: fo[4], tilt: fo[5], spin: fo[6], mass: fo[7], cx: fo[8], cy: fo[9], raw: fo[10] }; },
      begin(o) { if (o.start) new Float32Array(e.memory.buffer, e.start_ptr(), NP).set(o.start); e.l_begin(o.start ? 1 : 0, o.seed, o.sig, o.lr, o.half, o.kw); S.half = o.half; },
      evalRange(a, b) { e.l_snap(); for (let i = a; i < b; i++) e.l_eval(i); return { fa: new Float32Array(e.memory.buffer, e.l_fa(), 2 * S.half).slice(a, b), fb: new Float32Array(e.memory.buffer, e.l_fb(), 2 * S.half).slice(a, b) }; },
      update(fa, fb, snap) { if (snap) e.l_snap(); new Float32Array(e.memory.buffer, e.l_fa(), 2 * S.half).set(fa); new Float32Array(e.memory.buffer, e.l_fb(), 2 * S.half).set(fb); e.l_update(); },
      exam(seed, n) { e.l_exam(seed, n); return Array.from(fo.subarray(0, 8)); },
      autoExam(seed, n) { e.auto_exam(seed, n); return Array.from(fo.subarray(0, 8)); },
      mean() { return new Float32Array(e.memory.buffer, e.l_mean(), NP).slice(); },
      brain(v, w) { const m = new Float32Array(e.memory.buffer, e.v_param(v), NP); if (w) m.set(w); return m; },
      state(v) { e.v_state(v); return fo; },
    };
    return S;
  }; };
  src(); (globalThis.SR = globalThis.SR || {}).simSource = src.toString();
})();
