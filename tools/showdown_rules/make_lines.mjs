// Writes src/port/showdown_lines.inc, what the battle screen says about moves, abilities, items and conditions that
// Stadium 2 has no text for:
//   node tools/showdown_rules/make_lines.mjs
// The lines are the built simulator's own (data/text/ in pokemon-showdown-stateful), by effect and by what happens to it.
import { createRequire } from 'node:module';
import { writeFileSync } from 'node:fs';
import { dirname, join } from 'node:path';
import { fileURLToPath } from 'node:url';

const here = dirname(fileURLToPath(import.meta.url));
const require = createRequire(join(here, '../../pokemon-showdown-stateful/package.json'));
const text = file => Object.values(require('./dist/data/text/' + file))[0];
const sources = [text('items'), text('abilities'), text('moves'), text('default')]; // (the last one that has a line gives it)
const kKeys = ['start', 'end', 'activate', 'activateNoTarget', 'cant', 'damage', 'heal', 'block', 'prepare', 'removeItem', 'addItem', 'takeItem',
	'changeAbility', 'transform', 'transformEnd', 'typeChange', 'typeAdd', 'fail', 'upkeep', 'clearBoost', 'invertBoost', 'copyBoost', 'swapBoost',
	'swapOffensiveBoost', 'swapDefensiveBoost', 'mega', 'transformMega', 'primal', 'zPower', 'zBroken', 'terastallize'];

const lines = new Map();
for (const source of sources) {
	for (const [id, entry] of Object.entries(source)) {
		for (const key of kKeys) {
			let line = entry[key];
			for (let tries = 0; typeof line === 'string' && line.startsWith('#') && tries < 4; tries++) { // "#id" or "#id.key"
				const [other, otherKey = key] = line.slice(1).split('.');
				line = (other ? sources.map(source => source[other]?.[otherKey]).findLast(Boolean) : entry[otherKey]);
			}
			if (typeof line !== 'string') continue;
			line = line.trim().replace(/^\((.*)\)$/, '$1').replaceAll('**', '').replaceAll('’', "'");
			lines.set(`${id} ${key}`, line);
		}
	}
}
const sorted = [...lines].sort(([a], [b]) => a < b ? -1 : 1);
writeFileSync(join(here, '../../src/port/showdown_lines.inc'),
	'// Written by tools/showdown_rules/make_lines.mjs: the effect and what happens to it, and the line for it.\n' +
	'// The lines are Pokémon Showdown\'s (MIT license, Copyright (c) 2011-2026 Guangcong Luo and other contributors)\n' +
	sorted.map(([key, line]) => `{ ${JSON.stringify(key)}, ${JSON.stringify(line)} },\n`).join(''));
console.log(`${sorted.length} lines, the longest ${Math.max(...sorted.map(([, line]) => line.length))} letters`);
