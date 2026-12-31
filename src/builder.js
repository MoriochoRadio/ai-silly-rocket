// 조립판: 부품을 골라 칸에 붙이고, 끌어 옮기고, 엔진을 기울인다
(function (R) {
  const GW = 9, GH = 13, A = R.art, C = A.C;
  R.Builder = class {
    constructor(cv, T, on) { this.cv = cv; this.g = cv.getContext('2d'); this.T = T; this.on = on; this.d = []; this.pick = -1; this.sel = -1; this.cur = null; this.drag = null; this.hist = []; this.info = { loose: [], blocked: [] }; this.kb = null; this.t = 0; this.wire(); }
    size(cell, dpr) { this.cell = cell; this.dpr = dpr; this.cv.width = Math.round(cell * GW * dpr); this.cv.height = Math.round(cell * GH * dpr); this.cv.style.width = cell * GW + 'px'; this.cv.style.height = cell * GH + 'px'; this.draw(); }
    set(d, keep) { if (!keep) this.save(); this.d = d.map(p => ({ t: p.t, x: p.x, y: p.y, r: p.r || 0 })); this.sel = -1; this.changed(); }
    save() { this.hist.push(JSON.stringify(this.d)); if (this.hist.length > 60) this.hist.shift(); }
    undo() { if (!this.hist.length) return; this.d = JSON.parse(this.hist.pop()); this.sel = -1; this.changed(); }
    changed() { this.info = this.on.change(this.d) || this.info; this.draw(); }
    hit(x, y) { return this.d.findIndex(p => x >= p.x && y >= p.y && x < p.x + this.T[p.t].w && y < p.y + this.T[p.t].h); }
    fits(t, x, y, skip) { const w = this.T[t].w, h = this.T[t].h; if (x < 0 || y < 0 || x + w > GW || y + h > GH) return false; return !this.d.some((p, i) => i !== skip && x < p.x + this.T[p.t].w && p.x < x + w && y < p.y + this.T[p.t].h && p.y < y + h); }
    snap(t, fx, fy) { const w = this.T[t].w, h = this.T[t].h; return [Math.max(0, Math.min(GW - w, Math.round(fx - w / 2))), Math.max(0, Math.min(GH - h, Math.round(fy - h / 2)))]; }
    pos(e) { const b = this.cv.getBoundingClientRect(); return [(e.clientX - b.left) / b.width * GW, GH - (e.clientY - b.top) / b.height * GH]; }
    add(t, x, y) { if (t === 0) { const i = this.d.findIndex(p => p.t === 0); if (i >= 0) { if (!this.fits(0, x, y, i)) return false; this.save(); this.d[i].x = x; this.d[i].y = y; this.sel = i; this.changed(); R.sound.stick(); return true; } } if (this.d.length >= 40) { this.on.say('부품은 40개까지예요.'); return false; } if (!this.fits(t, x, y)) return false; this.save(); this.d.push({ t, x, y, r: 0 }); this.sel = this.d.length - 1; this.changed(); R.sound.stick(); return true; }
    remove(i) { if (i < 0) return; if (this.d[i].t === 0) { this.on.say('기장은 못 떼요. 끌어서 옮길 수는 있어요.'); return; } this.save(); this.d.splice(i, 1); this.sel = -1; this.changed(); R.sound.peel(); }
    tilt(k) { const p = this.d[this.sel]; if (!p || !A.P[p.t].tilt) return; this.save(); p.r = (p.r + k + 24) % 24; this.changed(); R.sound.tilt(); }
    // 쟁반에서 끌기 시작
    grab(t, e) { this.pick = t; this.drag = { t, from: -1, tray: true, sx: e.clientX, sy: e.clientY, moved: false }; this.move(e); }
    move(e) { const [x, y] = this.pos(e); if (this.drag) { if (Math.hypot(e.clientX - this.drag.sx, e.clientY - this.drag.sy) > 7) this.drag.moved = true; if (this.drag.moved) { const lift = e.pointerType === 'touch' ? .9 : 0; this.drag.at = this.snap(this.drag.t, x, y + lift); this.drag.in = x > -.5 && x < GW + .5 && y + lift > -.5 && y < GH + .5; } } else this.cur = x >= 0 && y >= 0 && x < GW && y < GH && e.pointerType !== 'touch' ? [x, y] : null; this.draw(); }
    up() { const d = this.drag; this.drag = null; if (!d) return; if (d.moved && d.at) { const [x, y] = d.at; if (d.from >= 0) { const p = this.d[d.from]; if (!d.in) this.remove(d.from); else if (this.fits(d.t, x, y, d.from) && (p.x !== x || p.y !== y)) { this.save(); p.x = x; p.y = y; this.changed(); R.sound.stick(); } } else if (d.in) { if (!this.add(d.t, x, y)) this.on.say('거긴 자리가 없어요.'); } } this.on.pick(this.pick); this.draw(); }
    wire() {
      const c = this.cv; c.addEventListener('pointerdown', e => { e.preventDefault(); c.focus({ preventScroll: true }); const [x, y] = this.pos(e), i = this.hit(x, y); if (i >= 0) { this.sel = i; this.pick = -1; this.on.pick(-1); this.drag = { t: this.d[i].t, from: i, sx: e.clientX, sy: e.clientY, moved: false }; } else if (this.pick >= 0) { const [a, b] = this.snap(this.pick, x, y); if (!this.add(this.pick, a, b)) this.on.say('거긴 자리가 없어요.'); } else this.sel = -1; this.on.sel(this.sel); this.draw(); });
      addEventListener('pointermove', e => { if (this.drag || e.target === c) this.move(e); else if (this.cur) { this.cur = null; this.draw(); } }); addEventListener('pointerup', () => { this.up(); this.on.sel(this.sel); }); addEventListener('pointercancel', () => { this.drag = null; this.draw(); });
      c.addEventListener('contextmenu', e => { e.preventDefault(); const [x, y] = this.pos(e); this.remove(this.hit(x, y)); this.on.sel(this.sel); });
      c.addEventListener('wheel', e => { if (this.sel >= 0 && A.P[this.d[this.sel].t].tilt) { e.preventDefault(); this.tilt(e.deltaY > 0 ? 1 : -1); } }, { passive: false });
      c.addEventListener('keydown', e => { const k = e.key, m = { ArrowLeft: [-1, 0], ArrowRight: [1, 0], ArrowUp: [0, 1], ArrowDown: [0, -1] }[k]; if (m) { e.preventDefault(); { const q = this.d[this.sel]; if (q && !(this.kb && this.hit(this.kb[0] + .5, this.kb[1] + .5) === this.sel)) this.kb = [q.x, q.y]; } this.kb = this.kb || [4, 4]; this.kb = [Math.max(0, Math.min(GW - 1, this.kb[0] + m[0])), Math.max(0, Math.min(GH - 1, this.kb[1] + m[1]))]; const i = this.hit(this.kb[0] + .5, this.kb[1] + .5); if (i >= 0) this.sel = i; } else if ((k === 'Enter' || k === ' ') && this.kb && this.pick >= 0) { e.preventDefault(); if (!this.add(this.pick, this.kb[0], this.kb[1])) this.on.say('거긴 자리가 없어요.'); } else if (k === 'r' || k === 'R') this.tilt(e.shiftKey ? -1 : 1); else if (k === 'Delete' || k === 'Backspace') { e.preventDefault(); this.remove(this.sel); } else if (k === 'z' && (e.ctrlKey || e.metaKey)) { e.preventDefault(); this.undo(); } else return; this.on.sel(this.sel); this.draw(); });
    }
    draw() {
      const g = this.g, s = this.cell; if (!s) return; g.setTransform(this.dpr, 0, 0, this.dpr, 0, 0); g.fillStyle = '#157a5b'; g.fillRect(0, 0, s * GW, s * GH); g.lineWidth = 1; for (let k = 0; k <= 1; k++) { g.beginPath(); const q = k ? 1 : .25; for (let x = 0; x <= GW; x += q) { g.moveTo(x * s, 0); g.lineTo(x * s, s * GH); } for (let y = 0; y <= GH; y += q) { g.moveTo(0, y * s); g.lineTo(s * GW, y * s); } g.strokeStyle = k ? 'rgba(214,255,226,.42)' : 'rgba(214,255,226,.09)'; g.stroke(); }
      g.fillStyle = 'rgba(214,255,226,.75)'; g.font = '600 10px "Silly Sans",sans-serif'; g.textBaseline = 'bottom'; for (let y = 0; y < GH; y += 2) g.fillText(y, 3, (GH - y) * s - 2);
      g.save(); g.translate(0, GH * s); const list = this.d.map((p, i) => this.drag && this.drag.from === i && this.drag.moved && this.drag.at ? { ...p, x: this.drag.at[0], y: this.drag.at[1] } : p); R.drawRocket(g, list, this.T, s, 0, 0, { blk: null });
      for (const i of this.info.loose || []) if (this.d[i]) this.mark(g, this.d[i], C.yellow, [5, 4]); for (const i of this.info.blocked || []) if (this.d[i]) this.mark(g, this.d[i], '#ff7d6b', [2, 3]);
      if (this.sel >= 0 && this.d[this.sel]) this.mark(g, list[this.sel], '#fff', []);
      const gh = this.drag && this.drag.from < 0 && this.drag.moved && this.drag.in ? [this.drag.t, ...this.drag.at] : !this.drag && this.pick >= 0 && this.cur && this.hit(this.cur[0], this.cur[1]) < 0 ? [this.pick, ...this.snap(this.pick, this.cur[0], this.cur[1])] : null;
      if (gh) { const ok = this.fits(gh[0], gh[1], gh[2], gh[0] === 0 ? this.d.findIndex(p => p.t === 0) : -1); g.globalAlpha = ok ? .7 : .3; R.drawRocket(g, [{ t: gh[0], x: gh[1], y: gh[2], r: 0 }], this.T, s, 0, 0, {}); g.globalAlpha = 1; }
      const f = this.info.com; if (f) { const X = f[0] * s, Y = -f[1] * s; g.lineWidth = 2; g.beginPath(); g.arc(X, Y, 8, 0, 7); g.fillStyle = '#fff'; g.fill(); g.fillStyle = C.dark; for (const a of [0, Math.PI]) { g.beginPath(); g.moveTo(X, Y); g.arc(X, Y, 8, a, a + Math.PI / 2); g.fill(); } }
      if (this.kb && document.activeElement === this.cv) { g.strokeStyle = C.yellow; g.lineWidth = 2.5; g.strokeRect(this.kb[0] * s + 2, -(this.kb[1] + 1) * s + 2, s - 4, s - 4); }
      g.restore();
    }
    mark(g, p, col, dash) { const s = this.cell, t = this.T[p.t]; g.save(); g.strokeStyle = col; g.lineWidth = 2.5; g.setLineDash(dash); g.beginPath(); g.roundRect(p.x * s + 1, -(p.y + t.h) * s + 1, t.w * s - 2, t.h * s - 2, 5); g.stroke(); g.restore(); }
  };
})(globalThis.SR = globalThis.SR || {});
