#pragma once
// "enforceLegality" of a custom cup (docs/CUP_MODS.md): asks Showdown whether Pokémon are legal. Runs in Node ahead of the
// simulator's program (ShowdownCup::Check), with `asked` set in front of it: { format, strict, sets }. A set is a Pokémon as
// Showdown has it, and "mod", the simulator's data for the game it is out of; without one it is the cup's own. Writes a list
// for each: the moves it cannot learn, or with strict what Showdown's team validator says
const char* const kLegalityScript = R"JS(
const path = require('path');
const sim = path.join(path.dirname(process.argv[1]), 'dist', 'sim');
const { Dex, toID } = require(path.join(sim, 'dex.js'));
const { TeamValidator } = require(path.join(sim, 'team-validator.js'));

// What the games' own Pokémon are checked with: the generation's data, and that of the games with other learnsets
const OTHERS = ['gen2', 'gen7letsgo', 'gen8bdsp', 'gen8legends', 'gen9legends'];
const cupMod = Dex.forFormat(asked.format).currentMod;
const validators = new Map();

function validator(mod) {
	if (!validators.has(mod)) {
		const base = Dex.formats.get(`gen${Dex.mod(mod).gen}customgame`);
		const rules = ['Obtainable'];
		if (Dex.mod(mod).gen === 1) rules.push('Allow Tradeback');
		// (the simulator marks moves these games have as not in their generation)
		if (mod.endsWith('legends')) rules.push('+Past', '+Future', '+Unobtainable');
		validators.set(mod, new TeamValidator({ ...base, mod, ruleset: rules, banlist: [], unbanlist: [], restricted: [], customRules: null, ruleTable: null }));
	}
	return validators.get(mod);
}

// Whether Sketch could copy the move in one of the generations
function sketched(id) {
	for (let gen = 2; gen <= Dex.gen; gen++) {
		const move = Dex.mod(`gen${gen}`).moves.get(id);
		if (move.exists && !move.isNonstandard && !move.flags['nosketch']) return true;
	}
	return false;
}

const known = new Map();
function learns(species, move) {
	if (!known.has(species)) {
		const moves = new Set();
		for (const dex of [Dex, Dex.mod(cupMod), ...OTHERS.map(mod => Dex.mod(mod))]) {
			if (!dex.species.get(species).exists) continue;
			for (const { learnset } of dex.species.getFullLearnset(species)) {
				for (const id of Object.keys(learnset)) moves.add(id);
			}
		}
		known.set(species, moves);
	}
	const moves = known.get(species);
	return moves.has(move) || (moves.has('sketch') && sketched(move));
}

function check({ mod, ...set }) {
	const dex = Dex.mod(mod || cupMod);
	if (!asked.strict) {
		const species = toID(set.species);
		return set.moves.map(toID).filter(move => !learns(species, move.startsWith('hiddenpower') ? 'hiddenpower' : move));
	}
	const species = dex.species.get(set.species);
	if (!set.ability) set.ability = species.abilities[0];
	if (set.item && !(species.requiredItems || []).includes(dex.items.get(set.item).name)) delete set.item; // (what it holds is not asked)
	if (mod === undefined && dex.gen === 2) { // a cup's own has no color or letter of its own: its DVs tell
		const dv = stat => set.ivs[stat] >> 1;
		if (species.id === 'unown') {
			const letter = Math.floor(['atk', 'def', 'spe', 'spa'].reduce((n, stat) => n * 4 + (dv(stat) >> 1 & 3), 0) / 10);
			if (letter > 0) set.species = `Unown-${String.fromCharCode(65 + letter)}`;
		}
		set.shiny = dv('def') === 10 && dv('spe') === 10 && dv('spa') === 10 && (dv('atk') & 2) !== 0;
	}
	return validator(dex.currentMod).validateSet(set, {}) || [];
}

require('fs').writeSync(1, JSON.stringify(asked.sets.map(set => {
	try {
		return check(set);
	} catch (e) {
		return [`It cannot be checked: ${e.message}`];
	}
})));
process.exit(0);
)JS";
