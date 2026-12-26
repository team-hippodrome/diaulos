#!/usr/bin/env node
// Saves the models and particles of a move's effect from your own Pokémon Stadium 2 ROM (US) as .glb files, which Blender
// opens with File > Import > glTF 2.0. Needs Node.js 18 or later and nothing else. See README.md.
//   node effect_export.js <rom> <move> [folder]     the move's effects, one file for each layer
//   node effect_export.js <rom> all [folder]        every move, a folder for each
//   node effect_export.js <rom>                     what each move has
const fs = require('fs'), path = require('path');
const [rom, move, folder = 'effects'] = process.argv.slice(2);
const fail = text => { console.error(text); process.exit(1); };
if (!rom) fail('node effect_export.js <rom> [<move, such as ancientpower> | all] [folder]');
const read = f => fs.readFileSync(path.join(__dirname, f), 'utf8');
// (the two files are plain scripts, so that a web page can hold them as well)
(0, eval)(read('engine.js') + read('export.js') + ';globalThis.tool = { Library, exportLayer };');
const PARTS = ['charge', 'startup', 'impact'], id = s => s.toLowerCase().replace(/[^a-z0-9]/g, ''), names = read('moves.txt').trim().split('|').map(id);

let library;
try {
  const file = fs.readFileSync(rom);
  library = new tool.Library(file.buffer.slice(file.byteOffset, file.byteOffset + file.length));
} catch (problem) { fail(`${rom}: ${problem.message}`); }
const layersOf = number => PARTS.flatMap(part => library.moves[number][part].map((layer, i) => ({ part, i, layer })));
const hasModel = ({ layer }) => layer.assets && layer.assets[0];

async function save(number, to) {
  const found = layersOf(number).filter(hasModel); let files = 0;
  if (found.length) fs.mkdirSync(to, { recursive: true });
  for (const { part, i } of found) {
    const name = `${names[number - 1]}-${part}-${i + 1}`, glb = await tool.exportLayer(library, number, part, i, name);
    if (glb) { fs.writeFileSync(path.join(to, name + '.glb'), glb); files++; }
  }
  return files;
}
(async () => {
  if (!move) {
    names.forEach((name, i) => console.log(name.padEnd(14), PARTS.map(part => [part, layersOf(i + 1).filter(l => l.part === part && hasModel(l)).map(l => l.i + 1).join()]).filter(p => p[1]).map(p => p.join(' ')).join('   ') || 'no models')); return;
  }
  if (move === 'all') {
    let files = 0; for (let n = 1; n <= names.length; n++) files += await save(n, path.join(folder, names[n - 1]));
    console.log(`${files} files in ${folder}`); return;
  }
  const number = names.indexOf(id(move)) + 1; if (!number) fail(`Stadium 2 has no move "${move}"`);
  console.log(`${await save(number, folder)} files in ${folder}`);
})();
