// Writes an effect's model or particle as a .glb file, which Blender opens with File > Import > glTF 2.0.
// Sizes are the game's own units (a Pokémon is 40 to 100 tall), Y is up, and time runs at the game's 30 frames a second.
// Each moving part becomes an object with its own keyframes. Colours are worked into the textures the way the game mixes them.

const sideOf = (i, mode, mask, last) => {
  if (mode & 2 || !mask) i = Math.max(0, Math.min(last, i));
  if (mask) { const n = 1 << mask, turn = mode & 1 && i & n; i &= n - 1; if (turn) i = n - 1 - i; } return i;
};
const shiftOf = s => s === 0 ? 1 : s <= 10 ? 1 / (1 << s) : 1 << (16 - s);
function texelOf(t, x, y) {
  if (!t || !t.image) return null; const i = t.image;
  const u = Math.min(i.w - 1, sideOf(x, t.cms, t.masks, (t.lrs - t.uls) / 4 & 0x3FF)), v = Math.min(i.h - 1, sideOf(y, t.cmt, t.maskt, (t.lrt - t.ult) / 4 & 0x3FF)), o = 4 * (v * i.w + u);
  return [i.data[o] / 255, i.data[o + 1] / 255, i.data[o + 2] / 255, i.data[o + 3] / 255];
}
// The colour combiner for one texel, with the shade given
function combined(d, t0, t1, shade) {
  const c = d.combine, prim = d.prim.map(v => v / 255), env = d.env.map(v => v / 255), lod = d.lod / 255; let before = [0, 0, 0, 0]; t0 = t0 || [1, 1, 1, 1]; t1 = t1 || t0;
  const rgb = (i, slot, k) => {
    if (i <= 5) return [before, t0, t1, prim, shade, env][i][k];
    if (slot === 0) return i === 6 ? 1 : i === 7 ? 0.5 : 0; if (slot === 1) return 0; if (slot === 3) return i === 6 ? 1 : 0;
    return i === 7 ? before[3] : i === 8 ? t0[3] : i === 9 ? t1[3] : i === 10 ? prim[3] : i === 11 ? shade[3] : i === 12 ? env[3] : i === 14 ? lod : 0;
  };
  const alpha = (i, slot) => i >= 1 && i <= 5 ? [t0, t1, prim, shade, env][i - 1][3] : slot === 2 ? (i === 6 ? lod : 0) : i === 0 ? before[3] : i === 6 ? 1 : 0;
  const cycle = n => { const out = [0, 1, 2].map(k => (rgb(c[n], 0, k) - rgb(c[n + 1], 1, k)) * rgb(c[n + 2], 2, k) + rgb(c[n + 3], 3, k)); out.push((alpha(c[n + 4], 0) - alpha(c[n + 5], 1)) * alpha(c[n + 6], 2) + alpha(c[n + 7], 3)); return out.map(v => Math.max(0, Math.min(1, v))); };
  before = cycle(0); if (!d.one) { [t0, t1] = [t1, t0]; before = cycle(8); } return before;
}
function bake(d) {
  const t = d.t0 && d.t0.image ? d.t0 : d.t1 && d.t1.image ? d.t1 : null, usesShade = [0, 1].some(k => { const x = combined(d, [0.7, 0.6, 0.5, 0.8], [0.4, 0.5, 0.6, 0.7], [1, 1, 1, 1]), y = combined(d, [0.7, 0.6, 0.5, 0.8], [0.4, 0.5, 0.6, 0.7], [k * 0.5, k * 0.5, k * 0.5, k * 0.5]); return x.some((v, i) => Math.abs(v - y[i]) > 0.01); });
  if (!t) return { image: null, colour: combined(d, null, null, [1, 1, 1, 1]), usesShade };
  const w = Math.min(t.image.w, t.masks ? 1 << t.masks : ((t.lrs - t.uls) / 4 & 0x3FF) + 1), h = Math.min(t.image.h, t.maskt ? 1 << t.maskt : ((t.lrt - t.ult) / 4 & 0x3FF) + 1), out = new Uint8Array(w * h * 4);
  for (let y = 0; y < h; y++) for (let x = 0; x < w; x++) {
    const s = (x + t.uls / 4) / shiftOf(t.shifts), v = (y + t.ult / 4) / shiftOf(t.shiftt), at = q => q && q.image ? texelOf(q, Math.floor(s * shiftOf(q.shifts) - q.uls / 4 + 1e-6), Math.floor(v * shiftOf(q.shiftt) - q.ult / 4 + 1e-6)) : null;
    const c = combined(d, at(d.t0), at(d.t1), [1, 1, 1, 1]); if (!d.blend && !d.cutout) c[3] = 1; for (let k = 0; k < 4; k++) out[4 * (y * w + x) + k] = Math.round(c[k] * 255);
  }
  return { image: { w, h, data: out }, tile: t, w, h, usesShade };
}
const crcTable = [...Array(256).keys()].map(n => { for (let k = 0; k < 8; k++) n = n & 1 ? 0xEDB88320 ^ n >>> 1 : n >>> 1; return n >>> 0; });
async function png(image) {
  const rows = new Uint8Array(image.h * (image.w * 4 + 1)); for (let y = 0; y < image.h; y++) rows.set(image.data.subarray(y * image.w * 4, (y + 1) * image.w * 4), y * (image.w * 4 + 1) + 1);
  const packed = new Uint8Array(await new Response(new Blob([rows]).stream().pipeThrough(new CompressionStream('deflate'))).arrayBuffer());
  const chunk = (name, body) => { const o = new Uint8Array(body.length + 12), v = new DataView(o.buffer); v.setUint32(0, body.length); for (let i = 0; i < 4; i++) o[4 + i] = name.charCodeAt(i); o.set(body, 8); let c = ~0; for (let i = 4; i < o.length - 4; i++) c = crcTable[(c ^ o[i]) & 255] ^ c >>> 8; v.setUint32(o.length - 4, ~c); return o; };
  const head = new Uint8Array(13), v = new DataView(head.buffer); v.setUint32(0, image.w); v.setUint32(4, image.h); head[8] = 8; head[9] = 6;
  return join([Uint8Array.of(137, 80, 78, 71, 13, 10, 26, 10), chunk('IHDR', head), chunk('IDAT', packed), chunk('IEND', new Uint8Array(0))]);
}
const join = parts => { const out = new Uint8Array(parts.reduce((n, p) => n + p.length, 0)); let at = 0; for (const p of parts) { out.set(p, at); at += p.length; } return out; };
// The turn yawPitchRoll and partMatrix make, as a quaternion
function quaternion(m) {
  const r = [0, 1, 2].map(i => { const v = [0, 1, 2].map(k => m[4 * i + k]), l = Math.hypot(...v) || 1; return v.map(x => x / l); }), [a, b, c] = r, t = a[0] + b[1] + c[2]; let q;
  if (t > 0) { const s = Math.sqrt(t + 1) * 2; q = [(b[2] - c[1]) / s, (c[0] - a[2]) / s, (a[1] - b[0]) / s, s / 4]; }
  else if (a[0] > b[1] && a[0] > c[2]) { const s = Math.sqrt(1 + a[0] - b[1] - c[2]) * 2; q = [s / 4, (a[1] + b[0]) / s, (c[0] + a[2]) / s, (b[2] - c[1]) / s]; }
  else if (b[1] > c[2]) { const s = Math.sqrt(1 + b[1] - a[0] - c[2]) * 2; q = [(a[1] + b[0]) / s, s / 4, (b[2] + c[1]) / s, (c[0] - a[2]) / s]; }
  else { const s = Math.sqrt(1 + c[2] - a[0] - b[1]) * 2; q = [(c[0] + a[2]) / s, (b[2] + c[1]) / s, s / 4, (a[1] - b[0]) / s]; }
  const l = Math.hypot(...q); return q.map(x => x / l);
}

// The particle of a layer at its most visible moment: its colours are the ones the file gets
function brightest(library, move, part, layer) {
  const p = new Player(library, [{ phase: 0, move, part, layers: [layer], color: null, delay: 0, scale: 1, rotate: {}, id: '', at: null }], { distance: 300, userSize: 1, targetSize: 1, impactAt: 999, aspect: 1.78, seed: 7 }), camera = { eye: [0, 40, 0], at: [-150, 35, 0] }; let best = null, most = -1;
  for (let i = 0; i < 150; i++) { p.step(camera); for (const q of p.particles) { const a = q.prim[3] & 255; if (q.source.look && q.source.look.model && a > most) { most = a; best = { ...q, prim: q.prim.slice(), env: q.env.slice() }; } } if (i > 5 && p.idle) break; }
  return best;
}
async function exportLayer(library, move, part, layer, name) {
  const l = library.moves[move][part][layer]; if (!l || !l.assets || !l.assets[0]) return null;
  const asset = library.asset(l.assets[0], move), particle = brightest(library, move, part, layer); if (!asset || !particle) return null;
  const json = { asset: { version: '2.0', generator: 'Diaulos move effect previewer' }, scene: 0, scenes: [{ nodes: [0] }], nodes: [], meshes: [], materials: [], textures: [], images: [], samplers: [], accessors: [], bufferViews: [], buffers: [{}], extensionsUsed: ['KHR_materials_unlit'] }, parts = []; let size = 0;
  const view = (bytes, target) => { while (size % 4) { parts.push(new Uint8Array(1)); size++; } json.bufferViews.push({ buffer: 0, byteOffset: size, byteLength: bytes.length, ...(target ? { target } : {}) }); parts.push(bytes); size += bytes.length; return json.bufferViews.length - 1; };
  const accessor = (values, type, bounds, target) => { const n = { SCALAR: 1, VEC2: 2, VEC3: 3, VEC4: 4 }[type], f = new Float32Array(values), a = { bufferView: view(new Uint8Array(f.buffer), target), componentType: 5126, count: f.length / n, type }; if (bounds) { a.min = Array(n).fill(Infinity); a.max = Array(n).fill(-Infinity); f.forEach((v, i) => { a.min[i % n] = Math.min(a.min[i % n], v); a.max[i % n] = Math.max(a.max[i % n], v); }); } json.accessors.push(a); return json.accessors.length - 1; };
  const node = (name, parent, extra) => { json.nodes.push({ name, ...extra }); const i = json.nodes.length - 1; if (parent !== null) (json.nodes[parent].children = json.nodes[parent].children || []).push(i); return i; };
  const materials = new Map();
  const materialOf = async (d, lit) => {
    const b = bake(d), key = b.image ? b.image.data.join() + [b.tile.cms, b.tile.cmt, d.cull, d.blend, d.cutout, lit] : b.colour + [d.cull, d.blend, lit].join();
    if (!materials.has(key)) {
      const m = { name: `${name} ${json.materials.length + 1}`, doubleSided: !d.cull, alphaMode: d.blend ? 'BLEND' : d.cutout ? 'MASK' : 'OPAQUE', pbrMetallicRoughness: { metallicFactor: 0, roughnessFactor: 1 } }; if (!lit) m.extensions = { KHR_materials_unlit: {} };
      if (b.image) {
        const wrap = (mode, mask) => mode & 2 || !mask ? 33071 : mode & 1 ? 33648 : 10497;
        json.images.push({ name: m.name, mimeType: 'image/png', bufferView: view(await png(b.image)) }); json.samplers.push({ magFilter: 9729, minFilter: 9729, wrapS: wrap(b.tile.cms, b.tile.masks), wrapT: wrap(b.tile.cmt, b.tile.maskt) });
        json.textures.push({ source: json.images.length - 1, sampler: json.samplers.length - 1 }); m.pbrMetallicRoughness.baseColorTexture = { index: json.textures.length - 1 };
      } else m.pbrMetallicRoughness.baseColorFactor = b.colour;
      json.materials.push(m); materials.set(key, [json.materials.length - 1, b]);
    }
    return materials.get(key);
  };
  const meshFrom = async (draws, parent, label, lit) => {
    const primitives = [];
    for (const d of draws) {
      if (!d.data.length) continue; const [material, b] = await materialOf(d, lit), pos = [], uv = [], colour = [];
      // vertex colours are linear in glTF; the game's are as shown on the screen
      for (let i = 0; i < d.data.length; i += 9) { const v = d.data.slice(i, i + 9); if (lit) v[5] = v[6] = v[7] = 255; pos.push(...v.slice(0, 3)); if (b.image) uv.push((v[3] * shiftOf(b.tile.shifts) - b.tile.uls / 4 + 0.5) / b.w, (v[4] * shiftOf(b.tile.shiftt) - b.tile.ult / 4 + 0.5) / b.h); colour.push(...v.slice(5, 8).map(c => (c / 255) ** 2.2), v[8] / 255); }
      const attributes = { POSITION: accessor(pos, 'VEC3', true, 34962) }; if (b.image) attributes.TEXCOORD_0 = accessor(uv, 'VEC2', false, 34962); if (b.usesShade && colour.some(c => c < 0.99)) attributes.COLOR_0 = accessor(colour, 'VEC4', false, 34962);
      primitives.push({ attributes, material });
    }
    if (primitives.length) { json.meshes.push({ name: label, primitives }); json.nodes[parent].mesh = json.meshes.length - 1; }
  };
  const root = node(name, null, {}), painter = new Painter(); painter.clock = 0; painter.begin(identity());
  if (asset.kind === 512 || asset.kind === 256) {
    const m = asset.memory, a = asset.address; painter.run(library.code, 0x8416A1C0);
    for (let i = 0; i < m.u16(a + 2); i++) { const at = m.u32(a + 4) + 16 * i; applyLayers(painter, m, m.u32(at), particle, null, 0); painter.modeL = 0x0C184A50; painter.batch = null; painter.run(m, m.u32(at + 8)); }
    painter.draws.forEach(d => { d.blend = true; d.cull = 0; }); await meshFrom(painter.draws, root, name, false);
  } else {
    const m = asset.memory, curve = particle.curve, end = curve ? Math.max(1, Math.min(300, curve.end)) : 0, moving = [], level = 255, colours = [];
    const item = async (n, context, material, parent) => {
      const slot = n.format & 15, one = { memory: m, matrix: identity(), list: n.list, callback: n.callback, restore: n.restore, vertices: context.vertices, material: { ...material, textures: context.textures, palettes: context.palettes }, level, tint: null, particle, curveFrame: Math.round(end * 0.35), clock: Math.round(end * 0.35) };
      if (!n.list) { if (n.callback) colours[slot] = one; return; } // sets the colours of the meshes after it
      const pass = new ModelPass(library, painter); painter.begin(identity()); painter.lights = { ambient: [255, 255, 255], sun: [0, 0, 0], direction: [0, 1, 0] };
      if (colours[slot]) pass.submit(slot, colours[slot]); pass.submit(slot, one); pass.flush();
      if (n.restore) colours[slot] = null;
      const holder = json.nodes[parent].mesh === undefined ? parent : node(json.nodes[parent].name + ' piece', parent, {}); await meshFrom(painter.draws, holder, json.nodes[holder].name, !!(painter.geometry & 0x20000));
    };
    // `chain`: the animated parts above whose size the game hands to places and meshes but not to turns
    let material = { mode: 0, texture: -1, list: 0, color: [255, 255, 255, 255], key: '' };
    const walk = async (n, parent, context, chain) => {
      for (const k of n.children) {
        let to = parent, sizes = chain, held = null;
        if (k.op === 0x17) { await walk(k, parent, k, chain); continue; }
        if (k.op === 0x1C) to = node('size', parent, { scale: k.move });
        else if (k.op === 0x1B || k.op === 0x20) to = node('place', parent, { translation: k.move, rotation: quaternion(yawPitchRoll([0, 0, 0], k.turn)) });
        else if (k.op === 0x21) to = node('faces the camera', parent, { translation: k.move, scale: [k.size, k.size, k.size] });
        else if (k.op === 0x1D) {
          to = node(`part ${k.part}${k.bits & 2 ? ' (faces the camera)' : ''}`, parent, {}); const own = !!(k.bits & 1); held = own ? node(`part ${k.part} shape`, to, {}) : to; sizes = own ? [...chain, k] : chain;
          moving.push({ k, node: to, shape: held, own, chain });
        } else if (k.op === 0x23) material = { ...k, key: [k.list, k.texture, k.palette].join() };
        if (k.op === 0x22 || k.op === 0x20 || k.op === 0x21) await item(k, context, material, k.op === 0x22 && json.nodes[parent].shape !== undefined ? json.nodes[parent].shape : to);
        if (held !== null && held !== to) json.nodes[to].shape = held;
        await walk(k.op === 0x1A ? { children: k.children.slice(0, 1) } : k, to, context, sizes);
      }
    };
    await walk(particle.model, root, {}, []);
    const values = (k, f) => curve && curve.part(k.channel, f) || k, matrixTurn = r => quaternion(partMatrix([0, 0, 0], r, [1, 1, 1])), channels = [], samplers = [], times = accessor([...Array(end + 1).keys()].map(f => f / 30), 'SCALAR', true);
    for (const p of moving) {
      const track = { translation: [], rotation: [], scale: [] }; let last = null;
      for (let f = 0; f <= end; f++) {
        const v = values(p.k, f), above = p.chain.reduce((s, c) => s.map((x, i) => x * values(c, f).scale[i]), [1, 1, 1]); let q = matrixTurn(v.rotation); if (last && last.reduce((s, x, i) => s + x * q[i], 0) < 0) q = q.map(x => -x); last = q;
        track.translation.push(p.own ? v.position.map((x, i) => x * above[i]) : v.position); track.rotation.push(q); track.scale.push(p.own ? v.scale.map((x, i) => x * above[i]) : v.scale);
      }
      for (const [path, list] of Object.entries(track)) {
        const target = path === 'scale' ? p.shape : p.node; json.nodes[target][path] = [...list[0]]; if (!list.some(v => v.some((x, i) => Math.abs(x - list[0][i]) > 1e-4))) continue;
        samplers.push({ input: times, output: accessor(list.flat(), path === 'rotation' ? 'VEC4' : 'VEC3'), interpolation: 'LINEAR' }); channels.push({ sampler: samplers.length - 1, target: { node: target, path } });
      }
    }
    json.nodes.forEach(n => { delete n.shape; }); if (channels.length) json.animations = [{ name, channels, samplers }];
  }
  for (const k of ['meshes', 'materials', 'textures', 'images', 'samplers', 'accessors', 'bufferViews']) if (!json[k].length) delete json[k];
  if (!json.meshes) return null; while (size % 4) { parts.push(new Uint8Array(1)); size++; } json.buffers[0].byteLength = size;
  let text = new TextEncoder().encode(JSON.stringify(json)); if (text.length % 4) text = join([text, new Uint8Array(4 - text.length % 4).fill(32)]);
  const head = new Uint8Array(20), h = new DataView(head.buffer), mid = new Uint8Array(8), d = new DataView(mid.buffer); [0x46546C67, 2, 28 + text.length + size, text.length, 0x4E4F534A].forEach((v, i) => h.setUint32(4 * i, v, true)); d.setUint32(0, size, true); d.setUint32(4, 0x4E4942, true);
  return join([head, text, mid, ...parts]);
}
// Files side by side in a .zip, not compressed again (the pictures inside already are)
function zip(files) {
  const crcOf = b => { let c = ~0; for (const v of b) c = crcTable[(c ^ v) & 255] ^ c >>> 8; return ~c >>> 0; }, out = [], index = []; let at = 0;
  for (const [name, body] of files) {
    const n = new TextEncoder().encode(name), fields = [0x0800, 0, 0, 0x21], crc = crcOf(body);
    const head = (size, mark, first) => { const h = new Uint8Array(size), v = new DataView(h.buffer); let i = 4; v.setUint32(0, mark, true); if (first) { v.setUint16(i, 20, true); i += 2; } v.setUint16(i, 20, true); i += 2; for (const f of fields) { v.setUint16(i, f, true); i += 2; } for (const f of [crc, body.length, body.length]) { v.setUint32(i, f, true); i += 4; } v.setUint16(i, n.length, true); if (first) v.setUint32(42, at, true); return h; };
    index.push(head(46, 0x02014B50, true), n); const local = [head(30, 0x04034B50, false), n, body]; out.push(...local); at += local.reduce((s, l) => s + l.length, 0);
  }
  const list = join(index), end = new Uint8Array(22), v = new DataView(end.buffer); v.setUint32(0, 0x06054B50, true); v.setUint16(8, files.length, true); v.setUint16(10, files.length, true); v.setUint32(12, list.length, true); v.setUint32(16, at, true);
  return join([...out, list, end]);
}
