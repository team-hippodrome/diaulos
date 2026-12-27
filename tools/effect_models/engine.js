// Pokémon Stadium 2's battle effects, read from the player's own ROM and played by the rules of the game's effect
// engine (fragment79 of the decompilation). No game data is in this file: only addresses and rules.

const FRAGMENT = 0x84100000, FRAGMENT_ROM = 0x36F890, MAIN = 0x80000400, MAIN_ROM = 0x1000, RESOURCE = 0x8ff00000;
const EFFECT_TABLE = 0x84182A5C, SCRIPT_TABLE = 0x84182154, PAIR_TABLE = 0x84182A18, LIST_TABLE = 0x84182A30;
const EFFECT_ARCHIVE = 0x437634, SLOT_MODES = 0x800949A4, SLOT_COMBINES = 0x80094AAC;
const COMMAND_SIZE = [4, 4, 4, 4, 8, 8, 8, 8, 8, 4, 4, 4, 16, 8, 8, 8, 4, 4];
const LAYER_KIND = { 4: 'particles', 8: 'particles', 14: 'particles', 5: 'light', 6: 'flash', 15: 'flash', 7: 'tint', 13: 'light' };
const SPAWN_KIND = { 4: 0, 8: 1, 14: 7, 5: 2, 6: 4, 15: 8, 7: 5, 13: 6 };
const PSYBEAM_BEAM = 0x3000;

const s16 = v => v << 16 >> 16;
const sin = a => Math.sin((a & 0xFFF0) * Math.PI / 32768);
const cos = a => Math.cos((a & 0xFFF0) * Math.PI / 32768);

// ---------------------------------------------------------------- ROM and packed files

// Any byte order of a Nintendo 64 ROM file, returned as .z64 bytes.
function normaliseRom(buffer) {
  const bytes = new Uint8Array(buffer);
  if (bytes.length < 0x1000) throw new Error('This file is too small to be a Nintendo 64 ROM.');
  const swap = { 0x80: null, 0x37: [1, 0, 3, 2], 0x40: [3, 2, 1, 0] }[bytes[0]];
  if (swap === undefined) throw new Error('This file is not a Nintendo 64 ROM (.z64, .n64 or .v64).');
  if (swap) {
    const word = [0, 0, 0, 0];
    for (let i = 0; i + 3 < bytes.length; i += 4) {
      for (let k = 0; k < 4; k++) word[k] = bytes[i + swap[k]];
      for (let k = 0; k < 4; k++) bytes[i + k] = word[k];
    }
  }
  const name = String.fromCharCode(...bytes.subarray(0x20, 0x34)).trim();
  if (name !== 'POKEMON STADIUM 2') throw new Error(`This ROM is "${name || 'unnamed'}", not Pokémon Stadium 2.`);
  if (bytes[0x3E] !== 0x45) throw new Error('This is Pokémon Stadium 2, but not the US version. The previewer needs the US ROM.');
  return bytes;
}

function unpackYay0(source) {
  const view = new DataView(source.buffer, source.byteOffset, source.byteLength);
  const size = view.getUint32(4), out = new Uint8Array(size);
  let mask = 16, link = view.getUint32(8), chunk = view.getUint32(12), bits = 0, left = 0, at = 0;
  while (at < size) {
    if (!left) { bits = view.getUint32(mask); mask += 4; left = 32; }
    if (bits & 0x80000000) out[at++] = source[chunk++];
    else {
      const pair = view.getUint16(link); link += 2;
      let count = pair >> 12, from = at - (pair & 0xFFF) - 1;
      count = count ? count + 2 : source[chunk++] + 18;
      while (count-- && at < size) out[at++] = out[from++];
    }
    bits <<= 1; left--;
  }
  return out;
}

// Memory as an effect sees it: the ROM's code data plus one unpacked effect file at 0x8ff00000.
class Memory {
  constructor(rom, file, key) {
    this.rom = rom; this.key = key;
    this.romView = new DataView(rom.buffer, rom.byteOffset, rom.byteLength);
    this.file = file; this.fileView = file && new DataView(file.buffer, file.byteOffset, file.byteLength);
  }
  place(a) {
    a >>>= 0;
    if (a >= RESOURCE && a < RESOURCE + 0x100000 && this.file) return [this.fileView, a - RESOURCE];
    if (a >= FRAGMENT && a < 0x84200000) return [this.romView, a - FRAGMENT + FRAGMENT_ROM];
    if (a >= 0x80000400 && a < 0x80100000) return [this.romView, a - MAIN + MAIN_ROM];
    throw new Error('Address outside the effect data: ' + a.toString(16));
  }
  u8(a) { const [v, o] = this.place(a); return v.getUint8(o); }
  s8(a) { return this.u8(a) << 24 >> 24; }
  u16(a) { const [v, o] = this.place(a); return v.getUint16(o); }
  s16(a) { const [v, o] = this.place(a); return v.getInt16(o); }
  u32(a) { const [v, o] = this.place(a); return v.getUint32(o); }
  s32(a) { return this.u32(a) | 0; }
  bytes(a, n) { const out = []; for (let i = 0; i < n; i++) out.push(this.u8(a + i)); return out; }
  region(a, n) {
    const [v, o] = this.place(a);
    return new Uint8Array(v.buffer, v.byteOffset + o, Math.max(0, Math.min(n, v.byteLength - o)));
  }
}

// The ROM's moves, scripts and effect files.
class Library {
  constructor(buffer) {
    this.rom = normaliseRom(buffer);
    this.code = new Memory(this.rom, null, 'code');
    this.files = new Map(); this.emitters = new Map();
    const view = this.code.romView;
    this.archive = view.getUint32(EFFECT_ARCHIVE);
    this.assets = new Map(); // id -> [{file, kind, address}]
    for (let i = 0; i < 131; i++) {
      const memory = this.fileOf(i);
      for (let a = RESOURCE + 0x20; memory && memory.s16(a); a += 8) {
        const id = memory.s16(a + 2);
        if (!this.assets.has(id)) this.assets.set(id, []);
        this.assets.get(id).push({ id, file: i, memory, kind: memory.s16(a), address: memory.u32(a + 4) });
      }
    }
    this.slotModes = []; this.slotCombines = [];
    for (let i = 0; i < 11; i++) this.slotModes.push(this.code.u32(SLOT_MODES + 44 + 4 * i));
    for (let i = 0; i < 15; i++) this.slotCombines.push(this.code.bytes(SLOT_COMBINES + 16 * i, 16));
    this.moves = []; for (let m = 0; m <= 251; m++) this.moves.push(m ? this.readMove(m) : null);
  }
  fileOf(i) {
    if (!this.files.has(i)) {
      const view = this.code.romView, at = this.archive + view.getUint32(this.archive + 16 + 16 * i), size = view.getUint32(this.archive + 20 + 16 * i);
      const raw = this.rom.subarray(at, at + size);
      let k = 0; while (k < 64 && !(raw[k] === 0x59 && raw[k + 1] === 0x61 && raw[k + 2] === 0x79 && raw[k + 3] === 0x30)) k++;
      this.files.set(i, k < 64 ? new Memory(this.rom, unpackYay0(raw.subarray(k)), 'f' + i) : null);
    }
    return this.files.get(i);
  }
  asset(id, move) {
    const all = this.assets.get(id); if (!all) return null;
    const files = move ? this.moves[move].files : [];
    return all.find(a => files.includes(a.file)) || all[0];
  }
  words(w) {
    const m = this.code, out = [];
    if (!(w & 0x8000)) return [w];
    for (let p = m.u32(LIST_TABLE + 4 * (w - 0x8000)); m.u16(p); p += 2) out.push(m.u16(p));
    return out;
  }
  layersOf(words) {
    const m = this.code, out = [];
    for (const w of words) {
      if (w >= 561) { out.push({ kind: 'code', word: w & ~0x1000 | (w & 0x3000 ? w & 0x3000 : 0), script: w }); continue; }
      const start = m.u32(SCRIPT_TABLE + 4 * w); if (!start) continue;
      for (let a = start, n = 0; n < 200; n++) {
        const c = m.u8(a); if (!c || COMMAND_SIZE[c] === undefined) break;
        // 9 opens a choice, 10 starts each version, 11 leaves it and 3 ends the choice. The first version is the usual one.
        if (c === 9 || c === 11) {
          let p = a + 4; for (let v; (v = m.u8(p)) && v !== 3 && !(c === 9 && v === 10); ) p += COMMAND_SIZE[v];
          if (c === 11 && m.u8(p) === 3 && m.u8(a + 4) !== 3) out.versions = true;
          a = p; continue;
        }
        if (LAYER_KIND[c]) {
          const source = m.u32(a + 4);
          out.push({ kind: LAYER_KIND[c], spawn: SPAWN_KIND[c], source, script: w, assets: SPAWN_KIND[c] < 2 || c === 14 ? this.assetsOf(source) : [] });
        }
        a += COMMAND_SIZE[c];
      }
    }
    return out;
  }
  assetsOf(source) {
    const look = this.emitter(source).look; if (!look || !look.model) return [];
    return look.animation ? [look.model, look.animation] : [look.model];
  }
  readMove(n) {
    const m = this.code, r = EFFECT_TABLE + 8 * n, a = m.u16(r), b = m.u16(r + 2);
    let first = [a], second = [];
    if (a & 0x8000) first = this.words(a);
    else if (a & 0x4000) { const p = m.u32(PAIR_TABLE - 0x10000 + 4 * a) && PAIR_TABLE + 4 * (a - 0x4000); first = this.words(m.u16(p)); second = this.words(m.u16(p + 2)); }
    const files = []; for (let p = m.u32(r + 4); m.u8(p) !== 0x83 && files.length < 20; p++) files.push(m.u8(p));
    return { number: n, files, startup: this.layersOf(first), charge: this.layersOf(second), impact: this.layersOf(this.words(b)) };
  }
  // An emitter and everything it points to, as plain objects.
  emitter(a) {
    if (this.emitters.has(a)) return this.emitters.get(a);
    const m = this.code, at = (p, f) => p ? f(p) : null, shorts = (p, n) => { const o = []; for (let i = 0; i < n; i++) o.push(m.s16(p + 2 * i)); return o; };
    const table = p => at(p, p => ({ step: m.u8(p), loops: m.u8(p + 1) === 0, cycle: m.u8(p + 2), count: m.u8(p + 3), times: m.u32(p + 4) ? shorts(m.u32(p + 4), m.u8(p + 3)) : [] }));
    const track = p => at(p, p => { const t = table(m.u32(p)); return { table: t, values: at(m.u32(p + 4), v => i => m.s16(v + 2 * i)), range: m.s16(p + 8), base: m.s16(p + 10) }; });
    const axes = (p, f) => at(p, p => [0, 4, 8].map(k => at(m.u32(p + k), f)));
    const o = { address: a, delay: m.u8(a), period: m.u8(a + 1), repeat: m.u8(a + 2), count: m.u8(a + 3), flags: m.u32(a + 4), flags2: m.u32(a + 8) };
    if (!o.count) { this.emitters.set(a, o); return o; } // Thunder Shock has one that is not a real emitter and makes nothing
    o.shape = at(m.u32(a + 12), p => ({ selectors: m.u16(p),
      scales: at(m.u32(p + 4), q => i => shorts(q + 8 * i, 4)), rotations: at(m.u32(p + 8), q => i => shorts(q + 6 * i, 3)),
      offsets: at(m.u32(p + 12), q => i => shorts(q + 6 * i, 3)), alphas: at(m.u32(p + 16), q => i => m.s16(q + 2 * i)) }));
    o.spawn = at(m.u32(a + 16), p => ({
      count: at(m.u32(p), q => ({ mode: m.s16(q), value: m.s16(q + 2) })),
      placement: at(m.u32(p + 4), q => ({
        jitter: at(m.u32(q + 4), r => ({ mode: m.s16(r), range: [m.u16(r + 2), m.u16(r + 4), m.u16(r + 6)] })),
        euler: at(m.u32(q + 8), r => ({ mode: m.s16(r), range: [m.u16(r + 2), m.u16(r + 4), m.u16(r + 6)] })) })),
      size: at(m.u32(p + 8), q => track(m.u32(q))),
      motion: at(m.u32(p + 12), q => ({
        dynamics: at(m.u32(q), r => ({
          speed: at(m.u32(r), s => ({ direction: m.s16(s), ramp: at(m.u32(s + 4), t => shorts(t, 6)), track: track(m.u32(s + 8)) })),
          rise: at(m.u32(r + 4), s => ({ start: m.u8(s), step: m.s8(s + 1), range: m.u8(s + 2), base: m.u8(s + 3), limit: m.s16(s + 4) })),
          fall: at(m.u32(r + 8), s => ({ start: m.s16(s), step: m.s16(s + 2) })) })),
        spin: axes(m.u32(q + 4), r => ({ flags: m.u16(r), start: m.s16(r + 2), end: m.s16(r + 4), target: m.s16(r + 6), range: m.s16(r + 8), step: m.s16(r + 10) })),
        drift: axes(m.u32(q + 8), r => ({ shared: m.s16(r) === 1, start: m.s16(r + 2), end: m.s16(r + 4), from: m.s16(r + 6), target: m.s16(r + 8), step: m.s16(r + 10), range: m.u16(r + 12) })),
        velocity: track(m.u32(q + 12)) })),
      anchor: at(m.u32(p + 16), q => ({ kind: m.s16(q), index: m.s16(q + 2) })) }));
    o.look = at(m.u32(a + 20), p => ({ model: m.s16(p), animation: m.s16(p + 2), end: m.s16(p + 4), ray: m.s16(p + 6), colors: this.colors(m.u32(p + 8), table),
      fade: at(m.u32(p + 12), q => ({ out: at(m.u32(q), r => m.bytes(r, 4)), in: at(m.u32(q + 4), r => ({ target: m.u8(r), step: m.u8(r + 1), frame: m.s16(r + 2) })) })) }));
    this.emitters.set(a, o);
    return o;
  }
  colors(p, table) {
    const m = this.code; if (!p) return null;
    const keys = q => q ? i => m.bytes(q + 4 * i, 4) : null;
    return { table: table(m.u32(p)), prim: keys(m.u32(p + 4)), env: keys(m.u32(p + 8)) };
  }
  cue(kind, a) { // the colour cues: kinds 2, 4 and 8 one track, 5 a tint, 6 three lights
    const m = this.code, key = kind + ':' + a; if (this.emitters.has(key)) return this.emitters.get(key);
    const table = p => p ? { step: m.u8(p), loops: m.u8(p + 1) === 0, cycle: m.u8(p + 2), count: m.u8(p + 3), times: m.u32(p + 4) ? [...Array(m.u8(p + 3))].map((_, i) => m.s16(m.u32(p + 4) + 2 * i)) : [] } : null;
    const one = p => { if (!p) return null; const q = m.u32(p + 4); return { table: table(m.u32(p)), prim: q ? i => m.bytes(q + 4 * i, 4) : null }; };
    let o;
    if (kind === 5) o = { delay: m.u16(a), end: m.u16(a + 2), colors: this.colors(m.u32(a + 4), table) };
    else if (kind === 6) o = { delay: m.u16(a), end: m.u16(a + 2), lights: [4, 8, 12].map(k => one(m.u32(a + k))) };
    else o = { delay: m.u32(a), track: one(m.u32(a + 4)) };
    this.emitters.set(key, o);
    return o;
  }
}

// ---------------------------------------------------------------- matrices (row vectors, as the game's)

const identity = () => [1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1];
function multiply(a, b) {
  const o = new Array(16);
  for (let r = 0; r < 4; r++) for (let c = 0; c < 4; c++) o[4 * r + c] = a[4 * r] * b[c] + a[4 * r + 1] * b[4 + c] + a[4 * r + 2] * b[8 + c] + a[4 * r + 3] * b[12 + c];
  return o;
}
function scaleRows(m, s) { const o = m.slice(); for (let r = 0; r < 3; r++) for (let c = 0; c < 3; c++) o[4 * r + c] *= s[r]; return o; }
// MtxF_SetRotationTranslationF, also ParticleGfx_BuildTransformMatrix with a scale
function yawPitchRoll(p, r, s = 1) {
  const sx = sin(r[0]), cx = cos(r[0]), sy = sin(r[1]), cy = cos(r[1]), sz = sin(r[2]), cz = cos(r[2]);
  return [(cy * cz + sx * sy * sz) * s, cx * sz * s, (-sy * cz + sx * cy * sz) * s, 0, (-cy * sz + sx * sy * cz) * s, cx * cz * s, (sy * sz + sx * cy * cz) * s, 0,
    cx * sy * s, -sx * s, cx * cy * s, 0, p[0], p[1], p[2], 1];
}
// MtxF_SetRotationScaleTranslation
function partMatrix(p, r, s) {
  const sx = sin(r[0]), cx = cos(r[0]), sy = sin(r[1]), cy = cos(r[1]), sz = sin(r[2]), cz = cos(r[2]);
  return [cy * cz * s[0], cy * sz * s[0], -sy * s[0], 0, (sx * sy * cz - cx * sz) * s[1], (sx * sy * sz + cx * cz) * s[1], sx * cy * s[1], 0,
    (cx * sy * cz + sx * sz) * s[2], (cx * sy * sz - sx * cz) * s[2], cx * cy * s[2], 0, p[0], p[1], p[2], 1];
}
// MtxF_BuildBillboard: faces the camera, keeps the size of the matrix it stands in
function billboard(view, at, p, s = 1) {
  const len = r => Math.hypot(at[4 * r], at[4 * r + 1], at[4 * r + 2]) * s, l = [len(0), len(1), len(2)], o = identity();
  for (let r = 0; r < 3; r++) for (let c = 0; c < 3; c++) o[4 * r + c] = view[4 * c + r] * l[r];
  for (let c = 0; c < 3; c++) o[12 + c] = at[c] * p[0] + at[4 + c] * p[1] + at[8 + c] * p[2] + at[12 + c];
  return o;
}
function lookAt(eye, at) {
  let z = [eye[0] - at[0], eye[1] - at[1], eye[2] - at[2]]; const n = v => { const l = Math.hypot(...v) || 1; return v.map(x => x / l); };
  z = n(z); const x = n([z[2], 0, -z[0]]), y = [z[1] * x[2] - z[2] * x[1], z[2] * x[0] - z[0] * x[2], z[0] * x[1] - z[1] * x[0]], d = v => -(v[0] * eye[0] + v[1] * eye[1] + v[2] * eye[2]);
  return [x[0], y[0], z[0], 0, x[1], y[1], z[1], 0, x[2], y[2], z[2], 0, d(x), d(y), d(z), 1];
}
function perspective(fov, aspect, near, far) {
  const f = 1 / Math.tan(fov * Math.PI / 360);
  return [f / aspect, 0, 0, 0, 0, f, 0, 0, 0, 0, (near + far) / (near - far), -1, 0, 0, 2 * near * far / (near - far), 0];
}
const rotateY = (v, yaw) => [v[0] * cos(yaw) + v[2] * sin(yaw), v[1], -v[0] * sin(yaw) + v[2] * cos(yaw)];

// ---------------------------------------------------------------- transform animations

class Curve {
  constructor(memory, a) {
    this.m = memory; this.flags = memory.s16(a); this.start = memory.s16(a + 4); this.loop = memory.s16(a + 6);
    this.count = memory.u16(a + 8); this.end = memory.u16(a + 10);
    [this.channels, this.sizes, this.turns, this.places] = [12, 16, 20, 24].map(k => memory.u32(a + k));
  }
  packed(base, index, bits) {
    const at = base + ((index * bits) >> 4) * 2; let hi; try { hi = this.m.u32(at); } catch { hi = this.m.u16(at) << 16; }
    return hi << ((index * bits) % 16) >> (32 - bits);
  }
  keys(base, count, frame, tangents) { // Hermite keyframes {frame, value, tangent (in, out)}
    const n = tangents ? 4 : 3, k = (i, f) => this.m.s16(base + 2 * (i * n + f));
    if (k(0, 0) >= frame) return k(0, 1);
    if (frame >= k(count - 1, 0)) return k(count - 1, 1);
    let i = 0; while (i < count - 2 && frame >= k(i + 1, 0)) i++;
    const x = (frame - k(i, 0)) / 30, y = 30 / (k(i + 1, 0) - k(i, 0)), x2 = x * x, x3 = x2 * x, y2 = y * y, y3 = y2 * y;
    return k(i, 1) * (2 * x3 * y3 - 3 * x2 * y2 + 1) + k(i + 1, 1) * (3 * x2 * y2 - 2 * x3 * y3) + k(i, tangents ? 3 : 2) * (x3 * y2 - 2 * x2 * y + x) + k(i + 1, 2) * (x3 * y2 - x2 * y);
  }
  // position, rotation and scale of an animated part, or null to keep the model's own
  part(channel, frame) {
    channel *= 3; if (channel < 0 || channel + 2 >= this.count) return null;
    const m = this.m, out = { position: [], rotation: [], scale: [] };
    for (let i = 0; i < 3; i++) {
      const c = this.channels + 10 * (channel + i), [ns, nr, np, kind] = m.bytes(c, 4), last = n => Math.min(frame, n - 1);
      if (this.flags & 8) {
        out.scale.push((ns < 2 ? m.s16(c + 4) : this.keys(this.sizes + 2 * m.u16(c + 4), ns, frame, kind & 4)) / 100);
        let turn = (nr < 2 ? m.s16(c + 6) : this.keys(this.turns + 2 * m.u16(c + 6), nr, frame, kind & 2)) / 10;
        out.rotation.push(s16(Math.trunc((turn % 360 + 360) % 360 / 360 * 65536)));
        out.position.push(np < 2 ? m.s16(c + 8) : this.keys(this.places + 2 * m.u16(c + 8), np, frame, kind & 1));
      } else {
        out.scale.push((ns === 1 ? m.u16(c + 4) : m.s16(this.sizes + 2 * (m.u16(c + 4) + last(ns)))) / 1000);
        out.rotation.push(s16((nr === 1 ? m.u16(c + 6) : this.packed(this.turns, m.u16(c + 6) + last(nr), 12)) * 16));
        const wide = this.flags & 4;
        out.position.push(np === 1 ? (wide ? m.s16(c + 8) : s16(m.u16(c + 8) * 16) >> 4) : this.packed(this.places, m.u16(c + 8) + last(np), wide ? 16 : 12));
      }
    }
    return out;
  }
}

// ---------------------------------------------------------------- the RDP's state, and what it draws

const newTile = () => ({ fmt: 0, siz: 0, line: 0, tmem: 0, cms: 0, cmt: 0, masks: 0, maskt: 0, shifts: 0, shiftt: 0, uls: 0, ult: 0, lrs: 0, lrt: 0, pal: 0 });

// Black, the colour, white: how bright and how grey each drawn colour is stays.
function tinted(r, g, b, t) {
  const top = Math.max(r, g, b), grey = top > 0 ? Math.min(r, g, b) / top : 0, y = (0.7 * top + 0.3 * (0.299 * r + 0.587 * g + 0.114 * b)) / 255;
  return t.map(c => (c + (255 - c) * grey) * y);
}

class Painter {
  constructor() { this.draws = []; this.textures = new Map(); this.reset(); }
  reset() {
    this.tiles = [...Array(8)].map(newTile); this.tmem = new Map(); this.image = null; this.palette = null;
    this.prim = [255, 255, 255, 255]; this.env = [255, 255, 255, 255]; this.lod = 255; this.combine = new Array(16).fill(31);
    this.modeL = 0x00104240; this.modeH = 0x00102000; this.geometry = 0x200004; this.scale = [1, 1]; this.vertices = []; this.matrix = identity(); this.tint = null; this.screen = false; this.marked = false;
    this.batch = null;
  }
  begin(view) { this.draws = []; this.batch = null; this.view = view; this.lights = { ambient: [90, 90, 90], sun: [235, 235, 235], direction: [0.35, 0.8, 0.5] }; }
  colour(c) { return this.tint ? [...tinted(c[0], c[1], c[2], this.tint), c[3]] : c; }
  setPrim(c, lod) { this.prim = this.colour(c); this.lod = lod; this.batch = null; }
  setEnv(c) { this.env = this.colour(c); this.batch = null; }
  setCombine(c) { this.combine = c.map((v, i) => [15, 15, 31, 7, 7, 7, 7, 7][i & 7] & v); this.batch = null; }
  setRenderMode(m) { this.modeL = this.modeL & 7 | m; this.batch = null; }
  setGeometry(clear, set) { this.geometry = this.geometry & ~clear | set; this.batch = null; }
  loadTile(memory, address, tmem, tile, t) { // gDPLoadMultiTile
    const bits = 4 << t.siz, line = (t.w * (t.siz === 3 ? 2 : bits / 8) + 7) >> 3;
    this.tmem.set(tmem, { memory, address, stride: t.w * bits / 8, w: t.w, h: t.h });
    this.tiles[tile] = { fmt: t.fmt, siz: t.siz, line, tmem, cms: t.cms, cmt: t.cmt, masks: t.masks, maskt: t.maskt, shifts: t.shifts, shiftt: t.shiftt, uls: 0, ult: 0, lrs: (t.w - 1) << 2, lrt: (t.h - 1) << 2, pal: 0 };
    this.batch = null;
  }
  setTileSize(tile, uls, ult, lrs, lrt) { Object.assign(this.tiles[tile], { uls, ult, lrs, lrt }); this.batch = null; }

  run(memory, a, segments = null, depth = 0) {
    for (let n = 0; n < 4000; n++, a += 8) {
      const w0 = memory.u32(a), w1 = memory.u32(a + 4), op = w0 >>> 24;
      if (op === 0xDF) return;
      if (op === 0xDE) { if (w1 && depth < 8) this.run(memory, w1, segments, depth + 1); if (w0 >> 16 & 255) return; continue; }
      if (op === 0x01) {
        const count = w0 >> 12 & 255, first = (w0 >> 1 & 127) - count, alpha = w1 >>> 24 === 0x0F && segments ? segments.alpha : 1;
        this.load(memory, w1 >>> 24 === 0x0F && segments ? segments.vertices + (w1 & 0xFFFFFF) : w1, count, first, alpha);
      } else if (op === 0x05) this.triangle(w0 >> 17 & 127, w0 >> 9 & 127, w0 >> 1 & 127);
      else if (op === 0x06) { this.triangle(w0 >> 17 & 127, w0 >> 9 & 127, w0 >> 1 & 127); this.triangle(w1 >> 17 & 127, w1 >> 9 & 127, w1 >> 1 & 127); }
      else this.state(memory, op, w0, w1);
    }
  }
  state(memory, op, w0, w1) {
    this.batch = null;
    switch (op) {
      case 0xD9: this.geometry = this.geometry & w0 & 0xFFFFFF | w1; break;
      case 0xD7: this.scale = [(w1 >>> 16) / 65536, (w1 & 0xFFFF) / 65536]; break;
      case 0xE2: case 0xE3: {
        const len = (w0 & 255) + 1, shift = 32 - (w0 >> 8 & 255) - len, mask = (len === 32 ? -1 : (1 << len) - 1) << shift, k = op === 0xE2 ? 'modeL' : 'modeH';
        this[k] = this[k] & ~mask | w1 & mask; break;
      }
      case 0xFA: this.setPrim([w1 >>> 24, w1 >> 16 & 255, w1 >> 8 & 255, w1 & 255], w0 & 255); break;
      case 0xFB: this.setEnv([w1 >>> 24, w1 >> 16 & 255, w1 >> 8 & 255, w1 & 255]); break;
      case 0xFC: this.combine = [w0 >> 20 & 15, w1 >>> 28, w0 >> 15 & 31, w1 >> 15 & 7, w0 >> 12 & 7, w1 >> 12 & 7, w0 >> 9 & 7, w1 >> 9 & 7,
        w0 >> 5 & 15, w1 >> 24 & 15, w0 & 31, w1 >> 6 & 7, w1 >> 21 & 7, w1 >> 3 & 7, w1 >> 18 & 7, w1 & 7]; break;
      case 0xFD: this.image = { memory, address: w1, siz: w0 >> 19 & 3, width: (w0 & 0xFFF) + 1 }; break;
      case 0xF5: Object.assign(this.tiles[w1 >> 24 & 7], { fmt: w0 >> 21 & 7, siz: w0 >> 19 & 3, line: w0 >> 9 & 0x1FF, tmem: w0 & 0x1FF, pal: w1 >> 20 & 15, cmt: w1 >> 18 & 3, maskt: w1 >> 14 & 15, shiftt: w1 >> 10 & 15, cms: w1 >> 8 & 3, masks: w1 >> 4 & 15, shifts: w1 & 15 }); break;
      case 0xF2: this.setTileSize(w1 >> 24 & 7, w0 >> 12 & 0xFFF, w0 & 0xFFF, w1 >> 12 & 0xFFF, w1 & 0xFFF); break;
      case 0xF3: { const t = this.tiles[w1 >> 24 & 7]; if (this.image) this.tmem.set(t.tmem, { ...this.image, bytes: ((w1 >> 12 & 0xFFF) + 1) * (4 << t.siz) / 8, stride: 0 }); break; }
      case 0xF4: { const t = this.tiles[w1 >> 24 & 7]; if (this.image) this.tmem.set(t.tmem, { ...this.image, stride: this.image.width * (4 << this.image.siz) / 8, h: ((w1 & 0xFFF) >> 2) + 1 }); break; }
      case 0xF0: this.palette = this.image && { memory: this.image.memory, address: this.image.address }; break;
    }
  }
  load(memory, address, count, first, alpha) {
    const M = this.matrix, lit = this.geometry & 0x20000, L = this.lights;
    for (let i = 0; i < count; i++) {
      const v = address + 16 * i, x = memory.s16(v), y = memory.s16(v + 2), z = memory.s16(v + 4), c = memory.bytes(v + 12, 4);
      const w = [x * M[0] + y * M[4] + z * M[8] + M[12], x * M[1] + y * M[5] + z * M[9] + M[13], x * M[2] + y * M[6] + z * M[10] + M[14]];
      let s, t, rgb;
      if (lit) {
        const n = [c[0], c[1], c[2]].map(q => q << 24 >> 24), g = [0, 1, 2].map(k => n[0] * M[k] + n[1] * M[4 + k] + n[2] * M[8 + k]), len = Math.hypot(...g) || 1;
        const d = Math.max(0, (g[0] * L.direction[0] + g[1] * L.direction[1] + g[2] * L.direction[2]) / len);
        rgb = L.ambient.map((a, k) => Math.min(255, a + L.sun[k] * d)); if (this.tint) rgb = tinted(...rgb, this.tint);
      } else rgb = this.tint ? tinted(c[0], c[1], c[2], this.tint) : c.slice(0, 3);
      if (lit && this.geometry & 0x40000) { // the texture is looked up by the direction the surface faces
        const n = [c[0], c[1], c[2]].map(q => (q << 24 >> 24) / 127), g = [0, 1, 2].map(k => n[0] * M[k] + n[1] * M[4 + k] + n[2] * M[8 + k]), len = (Math.hypot(...g) || 1) / Math.hypot(...n), V = this.view;
        [s, t] = [0, 1].map(k => { const d = Math.max(-1, Math.min(1, (g[0] * V[k] + g[1] * V[4 + k] + g[2] * V[8 + k]) / len)); return (this.geometry & 0x80000 ? Math.acos(-d) / (2 * Math.PI) : (d + 1) / 4) * this.scale[k] * 65536 / 32; });
      } else { s = memory.s16(v + 8) / 32 * this.scale[0]; t = memory.s16(v + 10) / 32 * this.scale[1]; }
      this.vertices[first + i] = [w[0], w[1], w[2], s, t, rgb[0], rgb[1], rgb[2], c[3] * alpha];
    }
  }
  triangle(a, b, c) {
    const v = [this.vertices[a], this.vertices[b], this.vertices[c]]; if (!v[0] || !v[1] || !v[2]) return;
    if (!this.batch) this.draws.push(this.batch = this.snapshot());
    this.batch.data.push(...v[0], ...v[1], ...v[2]);
  }
  snapshot() {
    const mode = this.modeL, m2a = mode >> 20 & 3, m2b = mode >> 16 & 3, uses = k => { const c = this.combine; return [0, 1, 2, 3, 8, 9, 10, 11].some(i => c[i] === k && !(i % 4 === 3 && k > 5)) || [4, 5, 6, 7, 12, 13, 14, 15].some(i => c[i] === k) || c[2] === k + 7 || c[10] === k + 7; };
    return { data: [], marked: this.marked, combine: this.combine, prim: this.prim, env: this.env, lod: this.lod, blend: m2a === 1 && m2b === 0, cutout: (mode & 0x3000) !== 0 && m2b !== 0,
      depthTest: !!(mode & 0x10) && !!(this.geometry & 1), depthWrite: !!(mode & 0x20) && !!(this.geometry & 1), decal: (mode & 0xC00) === 0xC00, cull: this.geometry >> 9 & 3, screen: this.screen, one: (this.modeH >> 20 & 3) === 0,
      t0: uses(1) ? this.bound(0) : null, t1: uses(2) || uses(1) ? this.bound(1) : null };
  }
  bound(i) {
    const tile = this.tiles[i], source = this.tmem.get(tile.tmem); if (!source || !source.address) return null;
    return { ...tile, image: this.decode(tile, source) };
  }
  decode(tile, source) {
    const bits = 4 << tile.siz, stride = source.stride || tile.line * 8 * (tile.siz === 3 ? 2 : 1); if (!stride) return null;
    const w = Math.max(1, Math.floor(stride * 8 / bits)), h = Math.max(1, source.h || Math.floor((source.bytes || stride) / stride));
    const pal = tile.fmt === 2 ? this.palette : null, key = [source.memory.key, source.address, tile.fmt, tile.siz, w, h, pal ? pal.address + ':' + tile.pal : ''].join('/');
    if (this.textures.has(key)) return this.textures.get(key);
    const d = source.memory.region(source.address, stride * h), out = new Uint8Array(w * h * 4), five = v => v << 3 | v >> 2;
    const p = pal && pal.memory.region(pal.address, 512);
    for (let y = 0; y < h; y++) for (let x = 0; x < w; x++) {
      const o = 4 * (y * w + x), at = y * stride + (x * bits >> 3); let r = 0, g = 0, b = 0, a = 0;
      const colour16 = v => { r = five(v >> 11 & 31); g = five(v >> 6 & 31); b = five(v >> 1 & 31); a = v & 1 ? 255 : 0; };
      if (bits === 32) [r, g, b, a] = [d[at], d[at + 1], d[at + 2], d[at + 3]];
      else if (bits === 16) { if (tile.fmt === 3) { r = g = b = d[at]; a = d[at + 1]; } else colour16(d[at] << 8 | d[at + 1]); }
      else {
        const v = bits === 8 ? d[at] : x & 1 ? d[at] & 15 : d[at] >> 4;
        if (tile.fmt === 2) { if (p) { const k = 2 * (bits === 4 ? tile.pal * 16 + v : v); colour16(p[k] << 8 | p[k + 1]); } }
        else if (tile.fmt === 3) { if (bits === 8) { r = g = b = (v >> 4) * 17; a = (v & 15) * 17; } else { const i = v >> 1; r = g = b = i << 5 | i << 2 | i >> 1; a = v & 1 ? 255 : 0; } }
        else r = g = b = a = bits === 8 ? v : v * 17;
      }
      out[o] = r; out[o + 1] = g; out[o + 2] = b; out[o + 3] = a;
    }
    const image = { key, w, h, data: out }; this.textures.set(key, image); return image;
  }
}

// ---------------------------------------------------------------- material records ("layers") of models and sprites

const has = (o, bits) => (o.flags & bits) !== 0;
function between(t0, t1, v0, v1, t) { return t === t0 ? v0 : (v1 - v0) / (t1 - t0) * (t - t0) + v0; }
function trackColour(memory, track, base, size, frame) {
  const type = memory.s16(track), keys = memory.s16(track + 4), times = memory.u32(track + 8), time = i => memory.s16(times + 2 * i), value = (i, k) => memory.u8(base + size * i + k), out = [];
  if (type === 0) return memory.bytes(base + size * frame, size);
  if (type === 1) {
    let i = 0; for (; i < keys - 1; i++) if (frame >= time(i) && frame < time(i + 1)) break; if (i >= keys - 1) i = keys - 2;
    for (let k = 0; k < size; k++) out.push(Math.trunc(between(time(i), time(i + 1), value(i, k), value(i + 1, k), frame)) & 255);
    return out;
  }
  for (let k = 0; k < size; k++) { // Lagrange through every key
    let total = 0;
    for (let i = 0; i < keys; i++) { let p = value(i, k); for (let j = 0; j < keys; j++) if (j !== i) p *= (frame - time(j)) / (time(i) - time(j)); total += p; }
    out.push(Math.max(0, Math.min(255, Math.trunc(total))));
  }
  return out;
}
function applyLayers(painter, memory, a, particle, curveFrame, clock) { // func_810024E0, mode 0
  if (!a) return;
  const first = memory.u32(a), second = memory.u32(a + 4), at = (p, k) => p ? memory.u32(p + k) : 0;
  const frameOf = layer => {
    const an = at(layer, 4); if (!an) return 0; const selector = memory.s16(an) || 1;
    if (memory.s16(an + 2) === 0) return has(particle, 0x100) ? Math.trunc(particle.frame / selector) : selector >= 2 && selector <= 4 ? Math.trunc(clock / selector) : clock;
    return Math.trunc((curveFrame !== null ? curveFrame : particle.frame) / selector);
  };
  const setPrim = c => {
    let rgb = has(particle, 4) ? particle.prim.slice(0, 3) : c.slice(0, 3), alpha = c[3];
    if (has(particle, 0x10)) alpha = has(particle, 0x40) && !has(particle, 4) ? Math.trunc(particle.prim[3] * c[3] / 255) : particle.prim[3];
    painter.setPrim([...rgb, alpha], c[4]);
  };
  const setEnv = c => {
    let rgb = has(particle, 8) ? particle.env.slice(0, 3) : c.slice(0, 3), alpha = c[3];
    if (has(particle, 0x20)) alpha = has(particle, 0x40) && !has(particle, 8) ? Math.trunc(particle.env[3] * c[3] / 255) : particle.env[3];
    painter.setEnv([...rgb, alpha]);
  };
  const texture = (layer, tmem, tile, frame) => {
    const base = at(layer, 0), an = at(layer, 4), sequence = at(an, 12); let image = at(base, 0);
    if (sequence) { const n = memory.u32(sequence), i = memory.s16(an + 2) === 1 && frame >= n ? n - 1 : frame % n; image = memory.u32(memory.u32(sequence + 4) + 4 * i); }
    const t = at(base, 8);
    if (image && t) { const b = memory.bytes(t, 8); painter.loadTile(memory, image, tmem, tile, { fmt: b[0], siz: b[1], cms: b[2], cmt: b[3], masks: b[4], maskt: b[5], shifts: b[6], shiftt: b[7], w: memory.s16(t + 8), h: memory.s16(t + 10) }); }
    const scroll = at(an, 4);
    if (scroll) { const v = [0, 2, 4, 6, 8, 10].map(k => memory.s16(scroll + k)), s = v[0] + v[2] * frame, u = v[1] - v[3] * frame; painter.setTileSize(tile, s, u, (s + v[4] - 1) << 2, (u + v[5] - 1) << 2); }
  };
  if (first) {
    const color = at(first, 8), geometry = at(first, 12), an = at(first, 4), track = at(an, 8); let frame = 0;
    if (color) {
      painter.setCombine(memory.bytes(memory.u32(color), 16));
      if (!track) { if (at(color, 4)) setPrim(memory.bytes(at(color, 4), 5)); if (at(color, 8)) setEnv(memory.bytes(at(color, 8), 4)); }
    }
    if (geometry) { painter.setGeometry(0, memory.u32(geometry)); painter.scale = [memory.u16(geometry + 4) / 65536, memory.u16(geometry + 6) / 65536]; }
    if (an) {
      frame = frameOf(first);
      if (track) {
        const count = memory.s16(track + 2) || 1, i = memory.s16(an + 2) === 1 && frame >= count ? count - 1 : frame % count;
        if (at(track, 12)) setPrim(trackColour(memory, track, at(track, 12), 5, i));
        if (at(track, 16)) setEnv(trackColour(memory, track, at(track, 16), 4, i));
      }
    }
    if (at(at(first, 0), 0) && !geometry) painter.scale = [1, 1];
    texture(first, 0, 0, frame);
  }
  if (second) texture(second, at(at(first, 0), 0) !== at(at(second, 0), 0) || !at(second, 0) ? 0x100 : 0, 1, frameOf(second));
}

// ---------------------------------------------------------------- models (geo layouts)

const GEO_SIZE = { 0: 8, 1: 4, 2: 8, 3: 8, 4: 4, 5: 4, 6: 4, 7: 8, 8: 12, 9: 4, 10: 8, 11: 24, 12: 4, 13: 4, 14: 4, 15: 4, 16: 4, 17: 4, 18: 4, 19: 8, 20: 12, 21: 12, 22: 4, 23: 20, 24: 8, 25: 8, 26: 4, 27: 16, 28: 16, 29: 28, 30: 8, 31: 24, 32: 20, 33: 16, 34: 8, 35: 16, 36: 4, 37: 4, 38: 20, 39: 8, 40: 4, 41: 4, 42: 8 };
function readModel(memory, start) {
  const root = { op: -1, children: [] }, parents = [root], back = []; let last = root, a = start;
  for (let n = 0; n < 4000; n++) {
    const op = memory.u8(a), size = GEO_SIZE[op]; if (!size) break;
    if (op === 0 || op === 3) { back.push(a + 8); a = memory.u32(a + 4); continue; }
    if (op === 2) { a = memory.u32(a + 4); continue; }
    if (op === 1 || op === 4) { if (!back.length) break; a = back.pop(); continue; }
    if (op === 5) parents.push(last);
    else if (op === 6) { last = parents.pop() || root; }
    else if (op === 8) last.callback = { fn: memory.u32(a + 4), data: memory.u32(a + 8) };
    else if (op === 0x25) last.restore = true;
    else {
      const node = { op, a, children: [] };
      if (op === 0x17) Object.assign(node, { textures: memory.u32(a + 8), palettes: memory.u32(a + 12), vertices: memory.u32(a + 16) });
      if (op === 0x1C) node.move = [4, 8, 12].map(k => memory.s32(a + k) / 65536);
      if (op === 0x1B) Object.assign(node, { turn: [4, 6, 8].map(k => s16(Math.trunc(memory.s16(a + k) * 32768 / 180))), move: [10, 12, 14].map(k => memory.s16(a + k)) });
      if (op === 0x1D) Object.assign(node, { part: memory.u8(a + 1), bits: memory.u8(a + 2), channel: memory.u8(a + 3), position: [4, 6, 8].map(k => memory.s16(a + k)), rotation: [10, 12, 14].map(k => memory.s16(a + k)), scale: [16, 20, 24].map(k => memory.s32(a + k) / 65536) });
      if (op === 0x22) Object.assign(node, { format: memory.u8(a + 1), list: memory.u32(a + 4) });
      if (op === 0x21) Object.assign(node, { format: memory.u8(a + 1), list: memory.u32(a + 12), move: [2, 4, 6].map(k => memory.s16(a + k)), size: memory.s32(a + 8) / 65536 });
      if (op === 0x20) Object.assign(node, { format: memory.u8(a + 1), list: memory.u32(a + 16), turn: [4, 6, 8].map(k => s16(Math.trunc(memory.s16(a + k) * 32768 / 180))), move: [10, 12, 14].map(k => memory.s16(a + k)) });
      if (op === 0x23) Object.assign(node, { mode: memory.u8(a + 1), texture: memory.s16(a + 8), palette: memory.s16(a + 10), list: memory.u32(a + 4), color: memory.bytes(a + 12, 4) });
      parents[parents.length - 1].children.push(node); last = node;
    }
    a += size;
  }
  return root;
}

const SLOT_THIN = { 1: 5, 2: 7, 3: 8, 4: 6 }, NO_TEXTURE = [0, 5, 10];

// Models go through twelve material slots that the game draws one after the other (GeoRender_SubmitMaterial).
class ModelPass {
  constructor(library, painter) { this.library = library; this.painter = painter; this.slots = [...Array(12)].map(() => []); }
  submit(slot, item) { this.slots[slot].push(item); }
  flush() {
    const p = this.painter, lib = this.library;
    this.slots.forEach((items, slot) => {
      if (!items.length) return;
      let state = null;
      const combine = (mode, level) => { const c = (lib.slotCombines[mode] || lib.slotCombines[0]).slice(); if (level === 255) { c[12] = 7; c[13] = 7; c[14] = 7; c[15] = 0; } p.setCombine(c); };
      const apply = () => { state.texture = null; p.setPrim(state.prim, state.level); combine(state.mode, state.level); p.setGeometry(0x10000 | 0xC0000, 0x200405); p.scale = [1, 1]; };
      for (const item of items) {
        p.tint = item.tint;
        p.batch = null; p.marked = !!item.marked;
        if (!state) { state = { prim: [255, 255, 255, 255], level: 255, mode: 0, texture: null }; p.modeH = 0x00102000; p.setRenderMode((lib.slotModes[slot] | 0x0C080000) >>> 0); p.modeL = (lib.slotModes[slot] | 0x0C080000); p.geometry = 0x20001; apply(); }
        const s = item.material;
        if (NO_TEXTURE.includes(s.mode)) state.texture = null;
        else if (s.texture >= 0 && s.list && state.texture !== s.key) {
          const t = s.textures + 12 * s.texture, m = item.memory;
          if (s.palette >= 0 && s.palettes) p.run(m, m.u32(s.palettes + 12 * s.palette + 8));
          p.image = { memory: m, address: m.u32(t + 8), siz: m.u8(t + 1), width: m.s16(t + 2) };
          p.run(m, s.list); state.texture = s.key;
        }
        if (item.level !== state.level || s.color.some((c, i) => c !== state.prim[i]) || item.tint !== state.tint) { state.prim = s.color; state.level = item.level; state.tint = item.tint; p.setPrim(s.color, item.level); }
        if (state.mode !== s.mode) { state.mode = s.mode; combine(s.mode, item.level); }
        p.matrix = item.matrix;
        if (item.callback && (item.callback.fn === 0x81000138 || item.callback.fn === 0x81000178)) applyLayers(p, item.memory, item.callback.data, item.particle, item.curveFrame, item.clock);
        if (item.list) p.run(item.memory, item.list, { vertices: item.vertices, alpha: item.particle.prim[3] / 255 });
        if (item.restore) apply();
      }
    });
    p.tint = null; p.marked = false;
  }
}

// ---------------------------------------------------------------- the effect engine

const FPS = 30;
class Random { constructor(seed) { this.s = seed >>> 0 || 1; } below(n) { if (n <= 0) return 0; this.s = (Math.imul(this.s, 1664525) + 1013904223) >>> 0; return Math.floor(this.s / 4294967296 * n); } signed(n) { return this.below(n * 2) - n; } }

const keyOf = (t, frame) => { if (t.loops) frame %= t.cycle; for (let i = 0; i < t.count - 1; i++) if (frame >= t.times[i] && frame < t.times[i + 1]) return i; return t.count - 1; };
function sample(track, frame, phase = frame) {
  const t = track.table, i = keyOf(t, frame); if (i + 1 >= t.count) return track.values(i);
  return Math.trunc(between(t.times[i], t.times[i + 1], track.values(i), track.values(i + 1), phase));
}
function sampleColour(table, keys, frame) {
  if (!table) return keys(0);
  if (table.step === 0) return keys(frame);
  const i = keyOf(table, frame); if (i + 1 >= table.count) return keys(i);
  const a = keys(i), b = keys(i + 1); return a.map((v, k) => Math.trunc(between(table.times[i], table.times[i + 1], v, b[k], frame)) & 255);
}
const approach = (v, target, step) => v < target ? Math.min(v + step, target) : v > target ? Math.max(v - step, target) : v;

// One Pokémon stand-in: where it stands, which way it faces and where the engine finds its parts.
function standIn(side, distance, size) {
  const x = side * distance / 2, face = -side, h = 60 * size;
  return { side, position: [x, 0, 0], yaw: s16(face * 0x4000), size, height: h, middle: [x, h * 0.55, 0], mouth: [x + face * 17 * size, h * 0.6, 0], eyes: [x + face * 15 * size, h * 0.85, 0],
    parts: [[0, 0.9, 0], [10, 0.65, 14], [10, 0.65, -14], [0, 0.4, 0], [6, 0.12, 12], [6, 0.12, -12]].map(p => [x + face * p[0] * size, h * p[1], p[2] * size]) };
}

const PHASES = ['startup', 'impact', 'charge'];
// Plays a list of effects. `effects`: [{phase (0 startup, 1 impact, 2 charge turn), move, part ('startup', 'impact', 'charge': which of the move's own phases to take), layers (indices), color [r,g,b], delay, scale, rotate, id, at}]
class Player {
  constructor(library, effects, options) {
    this.library = library; this.effects = effects; this.options = options; this.curves = new Map(); this.models = new Map(); this.restart();
  }
  restart() {
    const o = this.options;
    this.random = new Random(o.seed || 7); this.frame = 0; this.clock = 0; this.particles = []; this.spawns = []; this.pending = []; this.trails = []; this.places = new Map(); this.shared = {};
    this.user = standIn(-1, o.distance, o.userSize); this.target = standIn(1, o.distance, o.targetSize);
    this.backdrop = null; this.veil = null; this.flash = null; this.lamps = null; this.tints = [null, null]; this.fades = [255, 255]; this.warnings = new Set(); this.ending = false;
    this.effects.forEach((e, index) => {
      const layers = this.library.moves[e.move][e.part];
      layers.forEach((layer, i) => {
        if (e.layers && !e.layers.includes(i)) return;
        const start = [o.turnAt || 0, o.impactAt, 0][e.phase] + (e.delay || 0), owner = e.phase === 1 ? this.target : this.user;
        this.pending.push({ at: start, effect: e, index, layer, owner });
      });
    });
  }
  begin(p) {
    const { layer, effect, owner } = p;
    if (layer.kind === 'code') {
      if (layer.word === PSYBEAM_BEAM) this.startBeam(effect); else this.warnings.add(effect.move);
      return;
    }
    const s = { kind: layer.spawn, layer, effect, owner, done: 0, repeat: 1, period: 0, impact: effect.phase === 1 };
    if (layer.spawn < 2 || layer.spawn === 7) { s.source = this.library.emitter(layer.source); Object.assign(s, { delay: s.source.delay, period: s.source.period, repeat: s.source.repeat }); }
    else { s.source = this.library.cue(layer.spawn, layer.source); s.delay = s.source.delay; }
    this.spawns.push(s);
  }
  step(camera) {
    this.camera = camera;
    if (this.frame === this.options.impactAt) this.ending = true;
    if (this.options.turnAt && this.frame === this.options.turnAt) { // the charge turn is over: the attack is a later turn
      this.pending = this.pending.filter(p => p.effect.phase !== 2); this.particles = []; this.spawns = []; this.trails = []; this.places = new Map(); this.backdrop = this.veil = this.flash = this.lamps = null; this.tints = [null, null]; this.fades = [255, 255];
    }
    for (const p of this.particles) if (has(p, 0x800)) { if (p.wait) p.wait--; if (!p.wait) p.flags &= ~0x800; } else if (!has(p, 0x80)) p.frame = p.frame + 1 & 255;
    this.pending = this.pending.filter(p => p.at > this.frame || (this.begin(p), false));
    for (const s of this.spawns) {
      if (s.delay) s.delay--;
      if (s.delay) continue;
      if (s.kind === 7) this.burst(s, true); else if (s.kind < 2) this.emit(s); else this.particles.push(this.cueParticle(s));
      s.done++; if (s.done >= Math.max(1, s.repeat)) s.over = true; else s.delay = s.period;
    }
    this.spawns = this.spawns.filter(s => !s.over);
    this.backdrop = this.veil = this.flash = this.lamps = null; this.tints = [null, null]; this.fades = [255, 255];
    for (const p of this.particles) {
      if (p.kind < 2 || p.kind === 7) { if (p.kind === 0 || !has(p, 0x800)) this.update(p); if (p.kind === 0) this.finishModel(p); }
      else this.cueUpdate(p);
      if (!p.alive || (p.frame === 255 && !has(p, 1)) || (has(p, 0x20000) && p.position[1] <= 0)) p.dead = true;
    }
    this.particles = this.particles.filter(p => !p.dead);
    for (const t of this.trails) this.beamStep(t);
    this.trails = this.trails.filter(t => !t.dead);
    for (const p of this.particles) if (p.model && !has(p, 0x800)) this.advanceCurve(p);
    this.frame++; this.clock = (this.clock + 1) >>> 0;
  }
  get idle() { return !this.pending.length && !this.spawns.length && !this.trails.length && !this.particles.some(p => !has(p, 1) || p.kind > 1); }

  // --- spawning (ParticleEmitter_SpawnWorldBurst and what it calls)
  emit(s) {
    const e = s.source;
    if (e.flags2 & 1) s.owner.parts.forEach((_, i) => this.burst(s, false, i)); else this.burst(s, false, -1);
  }
  newParticle(s) {
    return { kind: s.kind, source: s.source, effect: s.effect, owner: s.owner, impact: s.impact, flags: 0, frame: 0, alive: true, wait: 0, spot: -1, rotation: [0, 0, 0], turn: [0, 0, 0], position: [0, 0, 0], origin: [0, 0, 0],
      anchor: [0, 0, 0], offset: [0, 0, 0], travel: [0, 0, 0], prim: [255, 255, 255, 255], env: [255, 255, 255, 255], size: 1, scale: 1, sizeScale: 0, speedScale: 0, speed: 0, rise: 0, height: 0, velocity: 0, shapeIndex: 0 };
  }
  burst(s, flat, spot) {
    const e = s.source;
    for (let i = 0; i < e.count && this.particles.length < 300; i++) {
      const p = this.newParticle(s), f = e.flags; p.spot = spot;
      p.flags = (f & 0x10 ? 1 : 0) | (f & 0x400 ? 0x40 : 0) | (f & 8 ? 0x200 : 0) | (f & 0x20000000 ? 0x10000 : 0) | (f & 4 ? 0x100 : 0) | (f & 0x100 ? 0x400 : 0) | (f & 0x10000000 ? 0x20000 : 0) | (f & 0x08000000 ? 0x8000 : 0) | (f & 0x80000000 ? 0x40000 : 0) | (e.flags2 & 4 ? 0x80000 : 0);
      if (flat) p.flags |= 0x3000; else p.rotation[1] = s.owner.yaw;
      const scale = flat || f & 0x80 ? 1 : s.owner.size;
      this.shape(p, s, i, scale, flat); this.setUp(p, e, i, scale); p.scale = p.size * scale;
      if (flat) { p.offset[0] = 160; p.offset[1] = 120; }
      this.look(p, e);
      if (e.look && s.kind === 0 && e.look.model) this.addModel(p, e); else if (s.kind === 1) { p.flags |= 0x1000; this.findAnchor(p); }
      this.particles.push(p);
    }
  }
  shape(p, s, i, scale, flat) {
    const e = s.source, h = e.shape; if (!h) return;
    const pick = shift => { const k = h.selectors >> shift & 15; return [k, k === 2 || k === 5 ? e.count * s.done + i : k === 3 || k === 4 ? i : k === 6 ? s.done : 0]; };
    if (h.scales) { p.shapeIndex = pick(0)[1] & 255; p.size = h.scales(p.shapeIndex)[0] * 0.001; }
    if (h.rotations) { const [k, n] = pick(4), r = h.rotations(k === 4 || k === 5 ? 0 : n), times = k === 4 || k === 5 ? n : 1; p.rotation = p.rotation.map((v, a) => s16(v + r[a] * times)); }
    if (h.offsets && !(e.flags & 1)) {
      const o = h.offsets(pick(8)[1]);
      if (flat) { p.origin[0] += o[0]; p.origin[1] += o[1]; } else this.push(p, o, scale, s.owner);
    }
    if (h.alphas) { p.prim[3] = h.alphas(pick(12)[1]) & 255; if (!(e.flags & 0x200) || e.flags & 0x800) p.flags |= 0x10; }
  }
  push(p, v, scale, owner) { rotateY(v, owner.yaw).forEach((x, i) => { p.origin[i] += x * scale; }); }
  scatter(signed, range) { if (!range) return 0; const n = range === 0xFFFF ? 0x10000 : range; return s16(signed ? this.random.signed(n) : this.random.below(n)); }
  setUp(p, e, i, scale) {
    const w = e.spawn; if (!w) return;
    if (w.count) { p.flags |= 0x800; const c = w.count; p.wait = (c.mode === 1 ? c.value * i + 1 : c.mode === 2 ? i % c.value + 1 : c.mode === 3 ? this.random.below(c.value) : c.value) & 255; }
    if (w.placement) {
      const j = w.placement.jitter, u = w.placement.euler;
      if (j) {
        if (j.mode === 4) { if (i === 0) this.shared.jitter = j.range.map(r => this.scatter(0, r)); p.rotation = p.rotation.map((v, k) => s16(v + (this.shared.jitter || [0, 0, 0])[k])); }
        else if (j.mode < 2) p.rotation = p.rotation.map((v, k) => s16(v + this.scatter(j.mode, j.range[k])));
      }
      if (u) {
        const [rx, ry, rz] = p.rotation; let v = [0, 0, 0];
        if (u.mode < 2) v = u.range.map(r => this.scatter(u.mode, r));
        else {
          const d = this.random.below(u.range[0]) + u.range[1];
          if (u.mode === 5) v = [sin(rx) * d, cos(rx) * d, 0];
          else v = [(sin(rx) * cos(ry) * sin(rz) + cos(rx) * sin(ry)) * d, -d * sin(rx) * cos(rz), (cos(rx) * cos(ry) - sin(rx) * sin(ry) * sin(rz)) * d];
        }
        this.push(p, v, scale, p.owner);
      }
    }
    if (w.size) p.sizeScale = w.size.range ? w.size.base + this.random.signed(w.size.range) : 1000;
    const m = w.motion; if (!m) return;
    const speed = m.dynamics && m.dynamics.speed;
    if (speed && speed.track) p.speedScale = speed.track.range ? speed.track.base + this.random.signed(speed.track.range) : 100;
    else if (speed && speed.ramp) {
      const r = speed.ramp;
      if (r[0] === 1) p.speed = (r[2] + this.random.below(r[5])) * 0.01; else if (r[0] === 2) p.speed = (r[2] + r[5] * i) * 0.01;
    }
    if (m.drift) m.drift.forEach((d, k) => { if (!d) return; if (!d.shared || i === 0) this.shared['drift' + k] = this.scatter(1, d.range); p.offset[k] += (d.from + this.shared['drift' + k]) * scale; });
    const rise = m.dynamics && m.dynamics.rise; if (rise) p.height = rise.range ? rise.base + this.random.signed(rise.range) & 255 : 100;
  }
  look(p, e) {
    const k = e.look, thin = !(e.flags & 0x200) || e.flags & 0x800; if (!k) return;
    if (k.colors && k.colors.prim) { p.prim = k.colors.prim(0); p.flags |= 4 | (thin ? 0x10 : 0); }
    if (k.colors && k.colors.env) { p.env = k.colors.env(0); p.flags |= 0x28; }
    if (k.fade && k.fade.out) { p.prim = [...p.prim.slice(0, 3), k.fade.out[0]]; if (thin) p.flags |= 0x10; if (e.flags & 0x1000) { p.env = [...p.env.slice(0, 3), k.fade.out[0]]; p.flags |= 0x20; } }
  }
  addModel(p, e) {
    const asset = this.library.asset(e.look.model, p.effect.move); if (!asset || asset.kind !== 768) return;
    if (!this.models.has(asset)) this.models.set(asset, readModel(asset.memory, asset.address));
    p.model = this.models.get(asset); p.memory = asset.memory;
    if (e.flags & 1) p.anchor = this.onRay(e.look.ray); else this.findAnchor(p);
    if (e.flags2 & 16) this.shared.place = p.anchor.map((v, i) => v + p.origin[i]);
    const anim = e.look.animation && this.library.asset(e.look.animation, p.effect.move);
    if (anim && anim.kind === 1024) {
      if (!this.curves.has(anim)) this.curves.set(anim, new Curve(anim.memory, anim.address));
      const c = p.curve = this.curves.get(anim); p.back = !!(e.flags & 0x4000); p.curveStep = p.back ? -1 : 1;
      p.curveFrame = (e.flags & 0xC000 ? c.end - 1 : c.start) - p.curveStep;
    }
  }
  onRay(d) { const c = this.camera, v = [0, 1, 2].map(i => c.at[i] - c.eye[i]), l = Math.hypot(...v) || 1; return v.map((x, i) => c.eye[i] + x / l * d); }
  findAnchor(p) { // BattleAnim_UpdateParticleAnchor
    const e = p.source, f = e.flags, o = p.owner, a = e.spawn && e.spawn.anchor;
    if (a && a.kind === 1) p.anchor = (this.shared['anchor' + a.index] || o.middle).slice();
    else if (f & 0x1000000) p.anchor = [0, 0, 0];
    else if (f & 0x4000000) p.anchor = [o.position[0], 0, 0];
    else {
      p.anchor = (f & 0x300000 ? o.middle : p.spot >= 0 ? o.parts[p.spot] : p.impact ? o.middle : o.mouth).slice();
      if (f & 0x40000 || f & 0x80000) p.anchor[1] = 0;
    }
    if (e.flags2 & 0x20 && this.shared.place) { p.origin = [0, 0, 0]; p.anchor = this.shared.place.slice(); }
  }

  // --- every frame (Particle_UpdateStandard)
  update(p) {
    const e = p.source, f = p.frame, own = p.owner.size, size = e.flags & 0xC0 || has(p, 0x2000) ? 1 : own;
    if (e.flags & 0x20000) this.findAnchor(p);
    if (e.flags & 1) p.anchor = this.onRay(e.look.ray);
    if (e.shape && e.shape.scales) { const s = e.shape.scales(p.shapeIndex); if (s[2]) { if (f >= s[3]) p.size = approach(p.size, s[1] * 0.001, s[2] * 0.001); p.scale = p.size * size; } }
    const w = e.spawn, m = w && w.motion;
    if (m) {
      if (m.spin) m.spin.forEach((s, k) => s && this.spin(p, k, s));
      if (m.drift) m.drift.forEach((d, k) => { if (d && !(d.end && f >= d.end) && f >= d.start) p.offset[k] = approach(p.offset[k], d.target, d.step); });
      if (m.velocity) {
        const v = m.velocity, t = v.table; p.velocity = !t ? v.values(0) : t.step === 0 ? v.values(f % t.cycle) : sample(v, f);
        p.travel = rotateY([0, 0, p.velocity * own], p.rotation[1]);
      }
      const d = m.dynamics;
      if (d && d.speed) { this.ramp(p, d.speed); this.advance(p, d.speed.direction, own); }
      if (d && d.rise) {
        const r = d.rise; if (r.start === f && !r.step) p.rise = r.limit;
        if (f >= r.start) { if (r.step > 0) p.rise = Math.min(p.rise + r.step, r.limit); else if (r.step < 0) p.rise = Math.max(p.rise + r.step, r.limit); p.offset[1] += p.height / 100 * 0.01 * p.rise * own; }
      }
      if (d && d.fall && f >= d.fall.start) p.offset[1] -= 0.01 * d.fall.step * own;
    }
    if (w && w.size) { const t = w.size.table; p.size = sample(w.size, f, t.loops ? f % t.cycle : f) * (p.sizeScale & 0xFFFF) * 1e-6; p.scale = p.size * size; }
    if (e.flags & 0x10000) { const c = this.camera; p.rotation[1] = s16(Math.round(Math.atan2(c.eye[0] - c.at[0], c.eye[2] - c.at[2]) * 32768 / Math.PI)); }
    if (e.look) this.colours(p, e, f);
    p.position = [0, 1, 2].map(i => p.anchor[i] + p.origin[i] + p.offset[i] + p.travel[i]);
  }
  colours(p, e, f) {
    const k = e.look, thin = !(e.flags & 0x200) || e.flags & 0x800;
    if (k.end && k.end === f) { if (e.flags & 2) p.flags |= 0x80; else p.alive = false; }
    if (k.colors && k.colors.table) { const c = k.colors, n = Math.min(f, c.table.cycle - 1); if (c.prim) p.prim = sampleColour(c.table, c.prim, n).slice(); if (c.env) p.env = sampleColour(c.table, c.env, n).slice(); }
    if (!k.fade) return;
    const fadeTo = (target, step) => { if (thin) p.flags |= 0x10; p.prim[3] = approach(p.prim[3], target, step); if (e.flags & 0x1000) { p.flags |= 0x20; p.env[3] = p.prim[3]; } };
    let done = false;
    if (k.fade.in) {
      const n = k.fade.in; let go = false;
      if (has(p, 0x80000)) go = false; else if (has(p, 1)) { if (this.ending || this.lastFrame(p)) { p.late = (p.late || 0) + 1; go = p.late >= n.frame; } } else go = f >= n.frame;
      if (go) { done = true; fadeTo(n.target, n.step); if (e.flags & 0x40000000 && p.prim[3] === n.target) p.alive = false; }
    }
    if (k.fade.out && !done && f >= k.fade.out[3]) fadeTo(k.fade.out[1], k.fade.out[2]);
  }
  lastFrame(p) { return p.impact && this.frame > this.options.impactAt + 60; } // the game's own end of the phase comes from the Pokémon's animation
  spin(p, k, s) {
    const f = p.frame; if (s.end && f >= s.end) return;
    if (f === s.start) { const mode = s.flags & 0xFF00; let v = s.step; if (s.range) { if (mode === 0x100) v += this.random.below(s.range); else { const r = this.random.signed(s.range); v = mode === 0x200 && r < 0 ? r - v : r + v; } } p.turn[k] = s16(v); }
    if (f < s.start) return;
    if (s.flags) p.rotation[k] = s16(p.rotation[k] + p.turn[k]);
    else if (s.target < p.rotation[k]) p.rotation[k] = Math.max(p.rotation[k] - p.turn[k], s.target); else if (s.target > p.rotation[k]) p.rotation[k] = Math.min(p.rotation[k] + p.turn[k], s.target);
  }
  ramp(p, s) {
    const r = s.ramp;
    if (r) { if (r[0] === 0 && r[1] === p.frame) p.speed = (r[2] + this.random.below(r[5])) * 0.01; if (r[1] < p.frame && r[4]) p.speed = approach(p.speed, r[3] * 0.01, r[4] * 0.01); }
    else if (s.track) p.speed = sample(s.track, p.frame) * 0.01 * (p.speedScale & 0xFFFF) * 0.01;
  }
  advance(p, way, own) {
    const v = p.speed, yaw = p.owner.yaw, [rx, ry] = p.rotation; let d = [0, 0, 0];
    if (way < 4) d = rotateY([0, 0, v], s16(yaw + [0, 0x8000, 0x4000, 0xC000][way]));
    else if (way === 4) d = [0, v, 0]; else if (way === 5) d = [0, -v, 0]; else if (way === 6) d = rotateY([0, 0, v], ry);
    else if (way < 9) d = [v * cos(rx) * sin(ry), -v * sin(rx), v * cos(rx) * cos(ry)];
    if (!has(p, 0x400)) d = d.map(x => x * own);
    p.offset = way === 8 ? d : p.offset.map((x, i) => x + d[i]);
  }
  advanceCurve(p) {
    const c = p.curve; if (!c) return; let f = p.curveFrame + p.curveStep;
    if (p.curveStep > 0) { if (f >= c.end) f = c.flags & 2 ? c.end - 1 : c.loop; } else if (f < c.loop) f = c.flags & 2 ? c.loop : c.end - 1;
    p.curveFrame = f;
  }
  finishModel(p) {
    if (!p.model) { if (p.source.look && p.source.look.model) p.alive = false; return; }
    if (!p.curve || !(p.curve.flags & 2) || p.source.flags & 0x2000 || has(p, 0x800)) return;
    if (p.back ? p.curveFrame === 0 : p.curveFrame >= p.curve.end - 1) p.alive = false;
  }

  // --- colour cues: the arena's light, the flash over the picture, the Pokémon's tint
  cueParticle(s) { const p = this.newParticle(s); return p; }
  cueUpdate(p) {
    const c = p.source, f = p.frame, mix = v => p.effect.color ? [...tinted(v[0], v[1], v[2], p.effect.color), v[3]] : v;
    if (p.kind === 6) {
      let ended = true; this.lamps = this.lamps || [];
      c.lights.forEach((l, i) => { if (!l || !l.prim) return; if (f < l.table.cycle) ended = false; this.lamps[i] = mix(sampleColour(l.table, l.prim, Math.min(f, l.table.cycle - 1))); });
      if (ended) p.alive = false; return;
    }
    const t = p.kind === 5 ? c.colors && c.colors.table : c.track && c.track.table; if (!t || f >= t.cycle) { p.alive = false; return; }
    if (p.kind === 5) { const n = c.colors; if (n.prim) this.tints[p.owner === this.user ? 0 : 1] = mix(sampleColour(t, n.prim, f)); if (n.env) this.fades[p.owner === this.user ? 0 : 1] = sampleColour(t, n.env, f)[3]; return; }
    if (!c.track.prim) return; const v = mix(sampleColour(t, c.track.prim, f));
    if (p.kind === 2) this.backdrop = v; else if (p.kind === 4) this.veil = v; else this.flash = v;
  }

  // --- Psybeam's beam (DoubleTextureTrail)
  startBeam(effect) {
    if (this.trails.length + 2 > 4) { this.warnings.add('beams'); return; }
    const make = o => { this.trails.push({ effect, age: 0, stage: 0, radii: new Array(10).fill(o.size[0]), scrollA: [0, 0], scrollB: [0, 0], fade: 1, end: 65, points: [], ...o }); };
    make({ size: [2, 10], textures: [23, 23], moveA: [5, 10], moveB: [-5, 5], shiftB: [15, 15], combine: [0x84187130, 0x84187150], prim: [200, 200, 0, 100], lod: 0, env: [0, 200, 0, 255], halo: [0, 255, 0, 90] });
    make({ size: [3, 15], textures: [21, 21], moveA: [-2, 10], moveB: [5, 15], shiftB: [15, 15], combine: [0x84187170, 0x84187190], prim: [255, 50, 100, 200], lod: 0, env: [100, 50, 255, 255], halo: [0, 0, 0, 0] });
  }
  beamStep(t) {
    t.age++;
    let from = this.user.mouth, to = this.target.middle.slice(); to[1] = Math.min(to[1], 200);
    if (t.effect.at) { const i = this.effects.findIndex(e => e.id && e.id === t.effect.at.effect), q = this.places.get(i + ':' + t.effect.at.part); if (q) from = q; }
    if (this.ending && t.stage === 0) { t.stage = 1; t.end = t.age + 30; } else if (t.stage === 1 && t.age >= t.end - 15) t.stage = 2;
    const reach = Math.min(1, t.age / 19), full = t.size[1];
    for (let i = 0; i < 10; i++) {
      const k = i / 9 * reach; t.points[i] = [0, 1, 2].map(a => from[a] * (1 - k) + to[a] * k);
      const r = t.radii[i];
      t.radii[i] = t.stage === 2 ? Math.max(r - 1, 0.1) : i === 0 ? 1 : i === 9 ? t.age < 5 ? 1 : Math.min(r + 0.5, full) : Math.min(r + 5, full * (i === 1 ? 0.5 : i === 2 ? 0.75 : 1));
    }
    if (t.stage === 2) { t.fade = Math.max(0, 1 - (t.age - t.end + 15) * 0.07); if (t.age > t.end) t.dead = true; }
    t.scrollA = t.scrollA.map((v, i) => v + t.moveA[i]); t.scrollB = t.scrollB.map((v, i) => v + t.moveB[i]);
  }
  drawBeam(painter, t, view) {
    const lib = this.library, code = lib.code, c = t.effect.color, soft = c && c.map(v => v + (255 - v) * 0.75), prim = c ? [...soft, t.prim[3]] : t.prim, env = c ? [...c, t.env[3]] : t.env, halo = c && t.halo[3] ? [...c, t.halo[3]] : t.halo;
    const a = t.points[0], b = t.points[9]; if (!a || !b) return;
    painter.matrix = identity(); painter.tint = null;
    if (halo[3]) {
      const u = b.map((v, i) => v - a[i]), w = a.map((v, i) => v - this.camera.eye[i]); let n = [u[1] * w[2] - u[2] * w[1], u[2] * w[0] - u[0] * w[2], u[0] * w[1] - u[1] * w[0]]; const l = Math.hypot(...n) || 1; n = n.map(v => v / l * 20);
      const along = k => a.map((v, i) => v + (b[i] - v) * k), off = (q, k) => q.map((v, i) => v + n[i] * k);
      const at = [off(a, 2), off(b, 2), off(along(-0.2), 1), off(along(1.2), 1), a, b, off(along(-0.2), -1), off(along(1.2), -1), off(a, -2), off(b, -2)];
      painter.run(code, 0x84187940); painter.setEnv([halo[0], halo[1], halo[2], Math.trunc(halo[3] * t.fade)]);
      painter.vertices = at.map((q, i) => { const v = 0x841879D0 + 16 * i, rgba = i === 4 || i === 5 ? [halo[0], halo[1], halo[2], halo[3] * t.fade] : code.bytes(v + 12, 4); return [...q, code.s16(v + 8) / 32 * painter.scale[0], code.s16(v + 10) / 32 * painter.scale[1], ...rgba]; });
      [[0, 4, 2], [2, 4, 6], [0, 1, 4], [1, 5, 4], [1, 3, 5], [3, 7, 5], [6, 4, 8], [4, 5, 8], [8, 5, 9], [5, 7, 9]].forEach(k => painter.triangle(...k));
    }
    painter.run(code, 0x84187D48);
    const words = q => [0, 4, 8, 12, 16, 20, 24, 28].map(k => code.u32(q + k)); painter.setCombine([...words(t.combine[0]), ...words(t.combine[1])]);
    t.textures.forEach((id, i) => {
      const asset = lib.asset(id, 60), scroll = i ? t.scrollB : t.scrollA; if (!asset) return;
      painter.loadTile(asset.memory, asset.address, i ? 0x100 : 0, i, { fmt: 4, siz: 0, cms: 0, cmt: 0, masks: 5, maskt: 5, shifts: 15, shiftt: 15, w: 32, h: 32 });
      painter.setTileSize(i, scroll[0], scroll[1], (scroll[0] + 31) << 2, (scroll[1] + 31) << 2);
    });
    painter.setPrim([...prim.slice(0, 3), Math.trunc(prim[3] * t.fade)], t.lod); painter.setEnv([...env.slice(0, 3), Math.trunc(env[3] * t.fade)]);
    const ring = (i, k) => { const g = 2 * (k % 8) * Math.PI / 8, r = t.radii[i], q = t.points[i]; return [q[0], q[1] - r * Math.sin(g), q[2] + r * Math.cos(g), k * 128 / 32, Math.trunc(i * 1024 / 10) / 32, 0, 0, 0, 0]; };
    for (const cull of [0x200, 0x400]) {
      painter.setGeometry(0x600, cull);
      for (let i = 0; i < 9; i++) { painter.vertices = []; for (let r = 0; r < 2; r++) for (let k = 0; k < 9; k++) painter.vertices.push(ring(i + r, k)); for (let j = 0; j < 8; j++) { painter.triangle(j, j + 9, j + 1); painter.triangle(j + 9, j + 10, j + 1); } }
    }
  }

  // --- drawing
  draw(painter, view) {
    const pass = new ModelPass(this.library, painter);
    for (const p of this.particles) if (p.model && !has(p, 0x800)) this.drawModel(pass, p, view);
    pass.flush();
    for (const p of this.particles) if (p.kind === 1 && !has(p, 0x102800)) this.drawSprite(painter, p, view);
    for (const t of this.trails) this.drawBeam(painter, t, view);
    for (const p of this.particles) if (p.kind === 7 && !has(p, 0x100800)) this.drawSprite(painter, p, view, true);
  }
  drawModel(pass, p, view) {
    const m = p.memory, e = p.effect, grow = e.scale || 1, wide = p.source.flags & 1 ? Math.max(1, this.options.aspect * 0.75) : 1, index = this.effects.indexOf(e);
    let context = {}, material = { mode: 0, texture: -1, list: 0, color: [255, 255, 255, 255], key: '' };
    const s = p.scale * grow, top = scaleRows(yawPitchRoll(p.position, p.rotation), [s * wide, s, s * wide]), level = p.prim[3] & 255; if (!level) return;
    const lit = this.highlight && this.highlight.effect === index ? this.highlight.part : -1; let glow = false;
    const draw = (node, matrix) => {
      if (!node.list && !node.callback) return;
      const slot = level < 255 && SLOT_THIN[node.format & 15] ? SLOT_THIN[node.format & 15] : node.format & 15; if (slot > 10) return;
      pass.submit(slot, { memory: m, matrix, list: node.list, callback: node.callback, restore: node.restore, material: { ...material, textures: context.textures, palettes: context.palettes }, level, tint: e.color || null, marked: glow, particle: p, curveFrame: p.curve ? Math.max(0, p.curveFrame) : null, clock: this.clock, vertices: context.vertices });
    };
    const walk = (node, matrix, sizes) => {
      for (const n of node.children) {
        let next = matrix, inner = sizes;
        if (n.op === 0x17) { const before = context; context = n; walk(n, matrix, sizes); context = before; continue; }
        if (n.op === 0x1C) next = scaleRows(matrix, n.move);
        else if (n.op === 0x1B) next = multiply(yawPitchRoll(n.move, n.turn), matrix);
        else if (n.op === 0x1D) {
          const a = p.curve && p.curve.part(n.channel, Math.max(0, p.curveFrame)) || n; let turn = a.rotation; const extra = e.rotate && e.rotate[n.part];
          if (extra) turn = [turn[0], turn[1], s16(turn[2] + Math.trunc(extra * 65536 / 360))];
          if (n.bits & 2) next = scaleRows(multiply(yawPitchRoll([0, 0, 0], turn), billboard(view, matrix, a.position)), a.scale);
          else if (n.bits & 1) { // the scale is not handed to the part's own turn
            const bare = scaleRows(matrix, sizes.map(v => v ? 1 / v : 0)); next = multiply(partMatrix(a.position.map((v, i) => v * sizes[i]), a.rotation === turn ? a.rotation : turn, [1, 1, 1]), bare);
            inner = sizes.map((v, i) => v * a.scale[i]); next = scaleRows(next, inner);
          } else next = multiply(partMatrix(a.position, turn, a.scale), matrix);
          if (e.id) this.places.set(index + ':' + n.part, [next[12], next[13], next[14]]);
        } else if (n.op === 0x23) material = { ...n, key: [n.list, n.texture, n.palette].join() };
        else if (n.op === 0x22) draw(n, matrix);
        else if (n.op === 0x21) { next = billboard(view, matrix, n.move, n.size); draw(n, next); }
        else if (n.op === 0x20) { next = multiply(yawPitchRoll(n.move, n.turn), matrix); draw(n, next); }
        if (n.op === 0x1A) { walk({ children: n.children.slice(0, 1) }, next, inner); continue; }
        const before = glow; if (n.op === 0x1D && n.part === lit) glow = true; walk(n, next, inner); glow = before;
      }
    };
    walk(p.model, top, [1, 1, 1]);
  }
  drawSprite(painter, p, view, flat) {
    const look = p.source.look, asset = look && look.model && this.library.asset(look.model, p.effect.move); if (!asset || asset.kind !== 512 && asset.kind !== 256) return;
    const m = asset.memory, a = asset.address, type = m.u16(a), count = m.u16(a + 2), parts = m.u32(a + 4), s = p.scale * (p.effect.scale || 1), r = p.rotation, q = p.position; let M;
    if (type === 0) M = yawPitchRoll(q, r, s);
    else if (type === 2) M = scaleRows(yawPitchRoll(q, r), [1, s, 1]);
    else if (type === 1) M = scaleRows(billboard(view, identity(), q), [s, s, s]);
    else if (type === 3 || type === 4) { const c = cos(r[2]), z = sin(r[2]), b = billboard(view, identity(), q); M = scaleRows(multiply([c, z, 0, 0, -z, c, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1], b), type === 4 ? [s, s, s] : [1, s, 1]); }
    else { const c = cos(r[2]), z = sin(r[2]), wide = type === 5 ? s : 1; M = [c * wide, -z * wide, 0, 0, z * s, c * s, 0, 0, 0, 0, 1, 0, q[0], q[1], 0, 1]; }
    painter.screen = type >= 5 || !!flat; painter.matrix = M; painter.tint = p.effect.color || null;
    painter.run(this.library.code, 0x8416A1C0);
    for (let i = 0; i < count; i++) {
      const at = parts + 16 * i; applyLayers(painter, m, m.u32(at), p, null, this.clock);
      const w = m.u16(at + 6), v = (w >> 6 & 1) + (w >> 6 & 2), kind = w & 63;
      painter.setRenderMode((kind === 1 ? [0x0F0A4000, 0x0C192048, 0x0C192230, 0x0C192078] : kind === 4 ? [0x0F0A7008, 0x0C193048, 0x0C193078, 0x0C193078] : kind === 6 ? [0x0C184240, 0x0C1841C8, 0x0C184A50, 0x0C1849D8] : [0x0C184240, 0x0C184240, 0x0C184240, 0x0C184240])[v]);
      painter.run(m, m.u32(at + 8));
    }
    painter.screen = false; painter.tint = null;
  }
}

// ---------------------------------------------------------------- what moves have in common

// For each move, the drawn things it shares with others: the same asset, or a copy in other colours.
class Overlap {
  constructor(library) {
    this.library = library; this.users = new Map(); this.copies = new Map();
    library.moves.forEach(m => m && PHASES.forEach(phase => m[phase].forEach(l => (l.assets || []).slice(0, 1).forEach(id => {
      if (!this.users.has(id)) this.users.set(id, new Set()); this.users.get(id).add(m.number);
    }))));
    // Files of the same length that differ in a few bytes are one design in several colours.
    const files = [...library.files].filter(([, m]) => m).map(([i, m]) => [i, m.file]);
    for (const [i, a] of files) for (const [j, b] of files) {
      if (j <= i || a.length !== b.length) continue; let n = 0; const most = a.length * 0.02; for (let k = 0; k < a.length && n <= most; k++) if (a[k] !== b[k]) n++;
      if (n <= most) for (const [x, y] of [[i, j], [j, i]]) { if (!this.copies.has(x)) this.copies.set(x, new Set()); this.copies.get(x).add(y); }
    }
  }
  // Other moves whose effect files hold at least 80% of the same shapes and textures, wherever they lie in the file.
  relatives(move, layers) {
    if (!this.pieces) {
      this.pieces = new Map();
      for (const [i, m] of this.library.files) {
        if (!m) continue; const set = new Set(), v = new DataView(m.file.buffer, m.file.byteOffset, m.file.length);
        for (let k = 0; k + 32 <= m.file.length; k += 8) { const w = [0, 4, 8, 12, 16, 20, 24, 28].map(o => v.getUint32(k + o)); if (new Set(w).size > 3) set.add(w.join()); }
        this.pieces.set(i, set);
      }
    }
    const mine = new Set(layers.flatMap(l => (l.assets || []).slice(0, 1).map(id => (this.library.asset(id, move) || {}).file))), out = new Set();
    for (const f of mine) for (const [g, set] of this.pieces) {
      const own = this.pieces.get(f); if (!own || g === f || !own.size || !set.size) continue; let n = 0; for (const x of own) if (set.has(x)) n++;
      if (n < 0.8 * Math.max(own.size, set.size)) continue;
      this.library.moves.forEach(m => { if (m && m.number !== move && m.startup.concat(m.charge, m.impact).some(l => l.assets && l.assets.length && (this.library.asset(l.assets[0], m.number) || {}).file === g)) out.add(m.number); });
    }
    return [...out].sort((x, y) => x - y);
  }
  sharing(id, move) { return [...(this.users.get(id) || [])].filter(m => m !== move); }
  recoloured(id, move) {
    const asset = this.library.asset(id, move); if (!asset) return []; const files = this.copies.get(asset.file) || new Set(), out = new Set();
    const order = RESOURCE + 0x20, spot = [...Array(40).keys()].find(i => asset.memory.s16(order + 8 * i + 2) === id);
    for (const f of files) { const other = this.library.fileOf(f).s16(order + 8 * spot + 2); if (other !== id) this.sharing(other, move).forEach(m => out.add(m)); }
    return [...out];
  }
}
