// Writes a rules file for battles decided by Showdown (docs/SHOWDOWN_BATTLES.md, "Other rules"):
//   node tools/showdown_rules/make_rules.mjs gen7 gen1
// It asks the built simulator (pokemon-showdown-stateful) what of Stadium 2 exists under those rules: the Pokémon with
// their types and abilities, the moves with their types, the type chart, and what each item is called there.
import { createRequire } from 'node:module';
import { readFileSync, writeFileSync } from 'node:fs';
import { dirname, join } from 'node:path';
import { fileURLToPath } from 'node:url';

const here = dirname(fileURLToPath(import.meta.url));
const require = createRequire(join(here, '../../pokemon-showdown-stateful/package.json'));
const { Dex } = require('./dist/sim');

const kRules = {
	gen7: { name: 'Gen 7', format: 'gen7customgame@@@!Team Preview' },
	gen1: { name: 'Gen 1', format: 'gen1customgame' },
};
// Gen 2's berries by what they cure, as Gen 3 renamed them
const kBerries = {
	berry: 'oranberry', goldberry: 'sitrusberry', psncureberry: 'pechaberry', przcureberry: 'cheriberry',
	mintberry: 'chestoberry', burntberry: 'aspearberry', iceberry: 'rawstberry', bitterberry: 'persimberry',
	miracleberry: 'lumberry', mysteryberry: 'leppaberry',
};
// Metronome would call moves Stadium 2 does not have
const kBanned = { gen7: ['metronome'], gen1: [] };

const rows = readFileSync(join(here, '../showdown_replay/gen2.tsv'), 'utf8').split('\n').map(line => line.split('\t'));
const names = kind => rows.filter(row => row[0] === kind)
	.map(row => row[2].toLowerCase().replace(/[^a-z0-9]/g, '').replace('blackbelti', 'blackbelt').replace('psychicm', 'psychic'));

for (const mod of process.argv.slice(2)) {
	const dex = Dex.mod(mod);
	const has = thing => thing.exists && thing.gen <= dex.gen && !thing.isNonstandard;
	const list = object => Object.entries(object).map(([key, value]) => `  ${JSON.stringify(key)}: ${JSON.stringify(value)}`).join(',\n');
	const species = {}, moves = {}, items = {};
	for (const name of names('species')) {
		const mon = dex.species.get(name);
		if (!has(mon)) continue;
		species[mon.id] = { types: mon.types };
		if (dex.gen >= 3) species[mon.id].abilities = Object.values(mon.abilities).filter(a => has(dex.abilities.get(a)));
	}
	for (const name of names('move')) {
		const move = dex.moves.get(name);
		if (has(move) && !kBanned[mod].includes(move.id)) moves[move.id] = move.type;
	}
	if (dex.gen >= 2) {
		for (const name of names('item')) {
			const old = Dex.mod('gen2').items.get(name);
			const item = dex.items.get(kBerries[old.id] || old.id);
			if (old.exists && !old.isNonstandard && has(item)) items[old.id] = item.id;
		}
	}
	// only what is not neutral, as the game's own table; 0 stands for no effect
	const chart = {};
	const types = dex.types.all().filter(type => has(type) && type.name !== 'Stellar' && type.name !== '???').map(type => type.name);
	for (const attacker of types) {
		chart[attacker] = {};
		for (const defender of types) {
			const times = dex.getImmunity(attacker, defender) ? 2 ** dex.getEffectiveness(attacker, defender) : 0;
			if (times !== 1) chart[attacker][defender] = times;
		}
	}
	const { name, format } = kRules[mod];
	writeFileSync(join(here, mod + '.json'), `{
 "name": ${JSON.stringify(name)},
 "format": ${JSON.stringify(format)},
 "gen": ${dex.gen},
 "species": {\n${list(species)}\n },
 "typeChart": {\n${list(chart)}\n },
 "moves": {\n${list(moves)}\n },
 "items": {\n${list(items)}\n }
}
`);
	console.log(`${mod}.json: ${Object.keys(species).length} Pokémon, ${Object.keys(moves).length} moves, ${Object.keys(items).length} items`);
}
