// Writes src/port/saved_mon_tables.inc, what saved_mons.cpp needs to know about the games:
//   node tools/saves/make_tables.mjs
// The simulator's names for the games' numbers come from the built simulator (pokemon-showdown-stateful). game_numbers.json
// has what it does not know: the numbers and letters that some games have of their own, how fast each Pokémon grows, and
// what it is called in the languages of Generation 3, which does not note whether a name is a nickname.
import { createRequire } from 'node:module';
import { readFileSync, writeFileSync } from 'node:fs';
import { dirname, join } from 'node:path';
import { fileURLToPath } from 'node:url';

const here = dirname(fileURLToPath(import.meta.url));
const require = createRequire(join(here, '../../pokemon-showdown-stateful/package.json'));
const { Dex } = require('./dist/sim');
const own = JSON.parse(readFileSync(join(here, 'game_numbers.json'), 'utf8'));
const dex = Dex.mod('gen9'), gen3 = Dex.mod('gen3');

const kSpecies = 1025;
// Numbers with several names: Gen 2's berries and bows are not meant here, and Gen 7 calls the Leek the Stick
const kOldItems = new Set(['pinkbow', 'polkadotbow', 'leek']);

const byNumber = (things, skip = () => false) => {
	const names = [];
	for (const thing of things) {
		if (thing.num > 0 && !skip(thing) && !names[thing.num]) names[thing.num] = thing.name;
	}
	return Array.from(names, name => name || '');
};
const species = [''];
for (const mon of dex.species.all()) {
	if (mon.num < 1 || mon.num > kSpecies || mon.forme) continue;
	// a save has a form's place in this list
	species[mon.num] = (mon.formeOrder || [mon.name]).map(name => dex.species.get(name).name).join('|');
}
const items = byNumber(dex.items.all(), item => item.gen === 2 && item.isNonstandard === 'Past' && item.isBerry || kOldItems.has(item.id));
const moves = byNumber(dex.moves.all(), move => move.isMax || move.id !== 'hiddenpower' && move.id.startsWith('hiddenpower'));
const abilities = byNumber(dex.abilities.all());
// (the simulator has one number for three of them)
for (const [num, id] of [[284, 'Vessel of Ruin'], [286, 'Tablets of Ruin'], [287, 'Beads of Ruin']]) abilities[num] = id;

const strings = list => list.map(name => `    "${name.normalize('NFC').replaceAll('’', "'")}",\n`).join('');
const numbers = list => {
	let out = '';
	for (let i = 0; i < list.length; i += 24) out += `    ${list.slice(i, i + 24).join(', ')},\n`;
	return out;
};
const letters = text => numbers([...text].map(letter => '0x' + letter.codePointAt(0).toString(16).toUpperCase()));
// a gender by the personality value: female below this, 255 without one
const female = mon => mon.gender === 'N' ? 255 : mon.gender === 'M' ? 0 : mon.gender === 'F' ? 254 : Math.min(Math.floor((mon.genderRatio.F) * 256), 254) - (mon.genderRatio.F ? 1 : 0);
const old = Array.from({ length: 387 }, (_, num) => num ? gen3.species.get(species[num].split('|')[0]) : null);
const slot = (mon, at) => mon ? gen3.abilities.get(mon.abilities[at] || mon.abilities[0]).num : 0;

writeFileSync(join(here, '../../src/port/saved_mon_tables.inc'), `// Written by tools/saves/make_tables.mjs
// The simulator's names by the National Dex number, a Pokémon's forms in the order of the games' form numbers
const char* const kSpecies[] = {
${strings(species)}};
const char* const kMoves[] = {
${strings(moves)}};
const char* const kAbilities[] = {
${strings(abilities)}};
// Since Generation 4
const char* const kItems[] = {
${strings(items)}};
// The games' own numbers -> National Dex. kSpecies9: from kFirstSpecies9 on
const uint8_t kSpecies1[] = {
${numbers(own.species1)}};
const uint16_t kSpecies3[] = {
${numbers(own.species3)}};
constexpr int kFirstSpecies9 = 917;
const uint16_t kSpecies9[] = {
${numbers(own.species9)}};
// Generation 3's items -> Generation 4's, 0: gone
const uint16_t kItems3[] = {
${numbers(own.items3)}};
// By the National Dex: experience groups (0 medium fast, 1 erratic, 2 fluctuating, 3 medium slow, 4 fast, 5 slow)
const uint8_t kGrowth[] = {
${numbers(own.growth)}};
// Generation 3's Pokémon: both abilities, and the personality value's low byte below which one is female (255: neither)
const uint8_t kAbilities3[][2] = {
${numbers(old.map(mon => `{ ${slot(mon, 0)}, ${slot(mon, 1)} }`))}};
const uint8_t kFemale3[] = {
${numbers(old.map(mon => mon ? female(mon) : 255))}};
// What each is called, in every language
const char* const kNames3[] = {
${strings(own.names3)}};
// The letters of Generations 3 and 4, 0 for what is none
const uint16_t kLetters3[] = {
${letters(own.letters3)}};
const uint16_t kLetters3Japanese[] = {
${letters(own.letters3Japanese)}};
const uint16_t kLetters4[] = {
${letters(own.letters4)}};
constexpr int kFirstKorean4 = ${own.firstKorean4};
const uint16_t kLetters4Korean[] = {
${letters(own.letters4Korean)}};
`);
