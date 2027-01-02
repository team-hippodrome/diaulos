// Writes a rules file for battles decided by Showdown (docs/SHOWDOWN_BATTLES.md, "Other rules"):
//   node tools/showdown_rules/make_rules.mjs [gen7 gen1...]      (without names: all of them)
// It asks the built simulator (pokemon-showdown-stateful) what exists under those rules: the Pokémon with their types,
// abilities and other base stats, the moves with their types and all that is not as in Stadium 2 (docs, "Moves"), the
// type chart, and what each item of Stadium 2 is called there. Pokémon and moves that Stadium 2 does not have come after
// its own, with a name and everything about them.
import { createRequire } from 'node:module';
import { readFileSync, writeFileSync } from 'node:fs';
import { dirname, join } from 'node:path';
import { fileURLToPath } from 'node:url';

const here = dirname(fileURLToPath(import.meta.url));
const require = createRequire(join(here, '../../pokemon-showdown-stateful/package.json'));
const { Dex } = require('./dist/sim');

// (Stadium 2's own rules as a file are for custom cups: the game shows them as it shows the others, and mods can add to them)
const kRules = {
	stadium2: { name: 'Stadium 2', mod: 'gen2stadium2', format: 'gen2stadiumou@@@!Team Preview' },
	gen1: { name: 'Gen 1', format: 'gen1customgame' },
	gen2: { name: 'Gen 2', format: 'gen2customgame' },
	gen3: { name: 'Gen 3', format: 'gen3customgame' },
	gen4: { name: 'Gen 4', format: 'gen4customgame' },
	gen5: { name: 'Gen 5', format: 'gen5customgame@@@!Team Preview' },
	gen6: { name: 'Gen 6', format: 'gen6customgame@@@!Team Preview' },
	gen7: { name: 'Gen 7', format: 'gen7customgame@@@!Team Preview' },
	gen8: { name: 'Gen 8', format: 'gen8customgame@@@!Team Preview' },
	gen9: { name: 'Gen 9', format: 'gen9customgame@@@!Team Preview' },
};
// Gen 2's berries by what they cure, as Gen 3 renamed them
const kBerries = {
	berry: 'oranberry', goldberry: 'sitrusberry', psncureberry: 'pechaberry', przcureberry: 'cheriberry',
	mintberry: 'chestoberry', burntberry: 'aspearberry', iceberry: 'rawstberry', bitterberry: 'persimberry',
	miracleberry: 'lumberry', mysteryberry: 'leppaberry',
};
// From Gen 3 on Metronome would call moves with conditions the game cannot show
const bannedIn = dex => dex.gen >= 3 ? ['metronome'] : [];

// The numbers of the game's move effects (pret/pokecrystal's move_effect_constants.asm), for the stats in this order
const kStats = ['atk', 'def', 'spe', 'spa', 'spd', 'accuracy', 'evasion'];
const kRaise = { 1: 10, 2: 50 }, kLower = { 1: 18, 2: 58 }, kHitLowers = 68;
const kHitRaises = { def: 138, atk: 139 }, kHitRaisesAll = 140;
const kHit = { psn: 2, brn: 4, frz: 5, par: 6, flinch: 31, confusion: 76 };
const kNoEffect = { Status: 85, other: 0 }; // (85: Splash)
const kTriAttack = 36;
// Moves whose effect in the game is more than effectsOf tells and also changes: what stays (75: charges for a turn)
const kStays = { skyattack: 75 };
const kPlain = /^EFFECT_(NORMAL_HIT|TRI_ATTACK|FORCE_SWITCH|(BURN|FREEZE|PARALYZE|POISON|FLINCH|CONFUSE)_HIT|\w+_(UP|DOWN)(_2|_HIT)?)$/;

const kStadium2 = Dex.mod('gen2stadium2');

// What a move does besides damage: [the game's effect, chance in %]
function effectsOf(move) {
	const effects = [];
	const lower = (boosts, first) => {
		for (const stat in boosts) effects.push([first[-boosts[stat]] + kStats.indexOf(stat), 100]);
	};
	if (move.category === 'Status' && move.boosts) {
		if (Object.values(move.boosts).every(by => by > 0)) {
			for (const stat in move.boosts) effects.push([kRaise[move.boosts[stat]] + kStats.indexOf(stat), 100]);
		} else {
			lower(move.boosts, kLower);
		}
	}
	for (const secondary of move.secondaries || []) {
		const kind = secondary.status || secondary.volatileStatus;
		if (kind in kHit) effects.push([kHit[kind], secondary.chance]);
		for (const stat in secondary.boosts || {}) effects.push([kHitLowers + kStats.indexOf(stat), secondary.chance]);
		const raised = Object.keys(secondary.self?.boosts || {});
		if (raised.length) effects.push([raised.length > 1 ? kHitRaisesAll : kHitRaises[raised[0]], secondary.chance]);
		if (secondary.onHit && move.id === 'triattack') effects.push([kTriAttack, secondary.chance]);
	}
	if (move.forceSwitch) effects.push([28, 100]);
	return effects;
}

// The same for a move Stadium 2 does not have, as far as the game's COM has a number for it. The first effect of a move
// with damage is one the COM reckons damage for
const kStatus = { slp: 1, psn: 66, tox: 33, par: 67 }, kHeal = 32, kConfuse = 49, kDrain = 3, kRecoil = 48;
const kSelfdestruct = 7, kRampage = 27, kMultiHit = 29, kTrap = 42, kDoubleHit = 44, kCharge = 75, kRecharge = 80, kPriority = 103;
const kMeanLook = 106, kProtect = 111, kPhaze = 28;
// New moves that do what one of the game's does, in a way the simulator's data does not tell
const kLike = {
	willowisp: [kHit.brn], aromatherapy: [102], junglehealing: [kHeal, 102], lunarblessing: [kHeal, 102], takeheart: [13, 14],
	shoreup: [kHeal], strengthsap: [kHeal, 18], partingshot: [18, 21], tidyup: [10, 12], laserfocus: [47], dragoncheer: [47], focusenergy: [47],
	copycat: [83], assist: [83], naturepower: [83], mefirst: [83], block: [kMeanLook], octolock: [kMeanLook, 19],
	odorsleuth: [113], miracleeye: [113], stuffcheeks: [51], acupressure: [140], venomdrench: [18, 20],
	ceaselessedge: [0, 112], anchorshot: [0, kMeanLook], spiritshackle: [0, kMeanLook], thousandwaves: [0, kMeanLook],
	jawlock: [0, kMeanLook], poisonfang: [2], syrupbomb: [70],
};
const kLikeChance = { acupressure: 40 }; // (two stages of one stat in five)
function newEffectsOf(move) {
	const like = kLike[move.id];
	if (like) return like.map(effect => [effect, kLikeChance[move.id] ?? move.secondaries?.[0]?.chance ?? 100]);
	const effects = [];
	if (move.category === 'Status') {
		if (move.stallingMove && move.volatileStatus && move.target === 'self') effects.push([kProtect, 100]);
		if (move.status in kStatus) effects.push([kStatus[move.status], 100]);
		if (move.volatileStatus === 'confusion') effects.push([kConfuse, 100]);
		const own = ['self', 'allies', 'adjacentAllyOrSelf'].includes(move.target);
		if (move.heal && own) effects.push([kHeal, 100]);
		for (const [stat, by] of Object.entries(move.boosts || {})) {
			if (own === by > 0) effects.push([(own ? kRaise : kLower)[Math.min(Math.abs(by), 2)] + kStats.indexOf(stat), 100]);
		}
	} else {
		if (move.drain) effects.push([kDrain, 100]);
		else if (move.recoil) effects.push([kRecoil, 100]);
		else if (move.selfdestruct) effects.push([kSelfdestruct, 100]);
		else if (move.multihit) effects.push([move.multihit === 2 ? kDoubleHit : kMultiHit, 100]);
		else if (move.flags.charge) effects.push([kCharge, 100]);
		else if (move.self?.volatileStatus === 'mustrecharge') effects.push([kRecharge, 100]);
		else if (move.self?.volatileStatus === 'lockedmove') effects.push([kRampage, 100]);
		else if (move.volatileStatus === 'partiallytrapped') effects.push([kTrap, 100]);
		effects.push(...effectsOf(move));
		if (!effects.length && move.priority > 0) effects.push([kPriority, 100]);
		if (effects[0]?.[0] === kPhaze) effects.unshift([kNoEffect.other, 100]);
	}
	const known = effects.filter(effect => Number.isInteger(effect[0]));
	return known.length ? known.slice(0, 2) : [[kNoEffect[move.category] ?? kNoEffect.other, 0]];
}

// What the COM weighs besides, by the weight for it (src/port/com_weights.cpp): the game has nothing like it, or sees no
// use in it at the time a new move has one
const kWeights = {
	stealthRock: ['stealthrock', 'stoneaxe'],
	toxicSpikes: ['toxicspikes'],
	stickyWeb: ['stickyweb'],
	hazardRemoval: ['defog', 'tidyup', 'courtchange', 'mortalspin'],
	tailwind: ['tailwind'],
	trickRoom: ['trickroom'],
	auroraVeil: ['auroraveil'],
	hail: ['hail', 'snowscape', 'chillyreception'],
	terrain: ['electricterrain', 'grassyterrain', 'mistyterrain', 'psychicterrain'],
	gravity: ['gravity', 'magicroom', 'wonderroom'],
	wish: ['wish'],
	aquaRing: ['aquaring', 'ingrain'],
	healingWish: ['healingwish', 'lunardance', 'revivalblessing'],
	pivot: ['uturn', 'voltswitch', 'flipturn', 'partingshot', 'shedtail', 'chillyreception'],
	taunt: ['taunt', 'imprison', 'throatchop'],
	torment: ['torment'],
	healBlock: ['healblock', 'psychicnoise'],
	yawn: ['yawn'],
	knockOff: ['knockoff', 'corrosivegas', 'incinerate', 'bugbite', 'pluck', 'embargo'],
	trick: ['trick', 'switcheroo'],
	abilityChange: ['gastroacid', 'worryseed', 'simplebeam', 'entrainment', 'skillswap', 'roleplay', 'doodle', 'coreenforcer'],
	typeChange: ['soak', 'magicpowder', 'trickortreat', 'forestscurse', 'reflecttype', 'camouflage'],
	statSwap: ['powerswap', 'guardswap', 'heartswap', 'speedswap', 'powersplit', 'guardsplit', 'powertrick', 'topsyturvy', 'clearsmog', 'spectralthief'],
	stockpile: ['stockpile'],
	magnetRise: ['magnetrise', 'telekinesis'],
	otherNew: ['magiccoat', 'snatch', 'mudsport', 'watersport', 'iondeluge', 'electrify', 'powder', 'quickguard', 'matblock'],
	// the game's own weights
	statusCure: ['refresh', 'psychoshift', 'takeheart'],
	safeguard: ['luckychant'],
	thief: ['recycle'],
	hpRecovery: ['swallow'],
	combo: ['charge'],
	leechSeed: ['saltcure'],
	spite: ['grudge'],
};
// Nothing to weigh: for a partner, for a berry or type of Pokémon few have, or no effect at all
const kNoUse = ['afteryou', 'allyswitch', 'aromaticmist', 'bestow', 'celebrate', 'coaching', 'craftyshield', 'decorate', 'fairylock',
	'floralhealing', 'flowershield', 'followme', 'gearup', 'happyhour', 'healpulse', 'helpinghand', 'holdhands', 'howl', 'instruct',
	'magneticflux', 'purify', 'quash', 'ragepowder', 'rototiller', 'spotlight', 'teatime', 'wideguard'];
const weightsOf = move => Object.keys(kWeights).filter(weight => kWeights[weight].includes(move.id));

const nameOf = thing => thing.name.normalize('NFD').replace('\u2019', "'").replace(/[^ -~]/g, '').toUpperCase();

// (the game's font has no | and >)
const descriptionOf = (dex, move) => dex.text.get(move).shortDesc.replaceAll('|', '/').replaceAll(' > ', ' over ');

function newRuleOf(dex, move) {
	const effects = newEffectsOf(move);
	const rule = {
		name: nameOf(move), type: move.type, category: move.category === 'Status' ? undefined : move.category,
		// (1: it depends, as the game's own table has it)
		power: move.basePower || (move.category === 'Status' ? 0 : 1),
		accuracy: move.accuracy === true ? 100 : move.accuracy, pp: move.pp,
		effects: effects.map(effect => effect[0]), chance: effects.find(effect => effect[1] !== 100)?.[1] ?? (effects.some(effect => effect[0] !== 0 && effect[0] !== 85) ? 100 : 0),
	};
	const weights = weightsOf(move);
	if (weights.length) rule.weights = weights;
	else if (rule.effects[0] === kNoEffect.Status && !kNoUse.includes(move.id)) throw new Error(`${move.id}: the COM would see no use in it`);
	const fails = failsOn(dex, move);
	if (fails.length) rule.failsOn = fails;
	rule.description = descriptionOf(dex, move);
	return rule;
}

// Whether a Pokémon can be put in a team as it is, and is not just another look of its base species
function isOwn(dex, mon) {
	if (!mon.forme) return true;
	if (mon.battleOnly || mon.isMega || mon.requiredItem || mon.requiredItems || mon.requiredMove || /Totem/.test(mon.forme)) return false;
	const base = dex.species.get(mon.baseSpecies);
	return `${mon.types}` !== `${base.types}` || JSON.stringify(mon.baseStats) !== JSON.stringify(base.baseStats);
}

// Types a move with a status or powder does nothing to (or, for a move with damage, its added status), other than by
// the type chart
function failsOn(dex, move) {
	const added = (move.secondaries || []).map(secondary => secondary.status).filter(Boolean);
	const causes = [move.status, ...added, move.flags.powder && 'powder'].filter(Boolean);
	const types = dex.types.all().filter(type => type.gen <= dex.gen && !type.isNonstandard);
	const fails = types.filter(type => causes.some(cause => type.damageTaken[cause] === 3)).map(type => type.name);
	if (dex.gen === 1 && added.some(status => status !== 'psn')) fails.push(move.type); // (gen1/scripts.ts)
	return [...new Set(fails)];
}

function ruleOf(dex, move) {
	const old = kStadium2.moves.get(move.id);
	const rule = { type: move.type, description: descriptionOf(dex, move) }; // (for a mod's move based on it: the game has its own text)
	if (dex.gen >= 4 && move.category !== 'Status') rule.category = move.category; // (before, the type decides it)
	if (move.id === 'struggle') return rule;
	if (dex.gen >= 8 && move.id === 'teleport') rule.weights = ['pivot'];
	if (dex.gen >= 3 && move.id === 'lowkick') rule.powerByWeight = true;
	else if (move.basePower !== old.basePower && move.basePower > 1) rule.power = move.basePower;
	const percent = accuracy => accuracy === true ? 100 : accuracy;
	if (percent(move.accuracy) !== percent(old.accuracy)) rule.accuracy = percent(move.accuracy);
	if (move.pp !== old.pp) rule.pp = move.pp;
	const effects = effectsOf(move), was = effectsOf(old);
	const ids = list => list.map(effect => effect[0]);
	if (`${ids(effects)}` !== `${ids(was)}`) {
		if (!kPlain.test(kEffectNames[move.id]) && !kStays[move.id]) throw new Error(`${move.id}: tell what stays of ${kEffectNames[move.id]}`);
		rule.effects = kStays[move.id] ? [kStays[move.id], ...ids(effects)] : ids(effects);
		if (!rule.effects.length) rule.effects.push(kNoEffect[move.category] ?? kNoEffect.other);
		if (rule.effects.length > 2) throw new Error(`${move.id}: the game's COM can weigh two effects`);
	}
	const chance = list => list.find(effect => effect[1] !== 100)?.[1];
	if (chance(effects) !== undefined && chance(effects) !== chance(was)) rule.chance = chance(effects);
	const fails = failsOn(dex, move);
	if (fails.length && `${fails}` !== `${failsOn(kStadium2, old)}`) rule.failsOn = fails;
	return rule;
}

// Z-Moves and Max Moves: Stadium 2's strongest move of the type lends its animation
const kLooksLike = {
	Normal: 'hyperbeam', Fire: 'fireblast', Water: 'hydropump', Electric: 'thunder', Grass: 'petaldance', Ice: 'blizzard', Fighting: 'dynamicpunch',
	Poison: 'sludgebomb', Ground: 'earthquake', Flying: 'aeroblast', Psychic: 'psychic', Bug: 'megahorn', Rock: 'rockslide', Ghost: 'shadowball',
	Dragon: 'outrage', Dark: 'crunch', Steel: 'irontail', Fairy: 'swift',
};
const kStatusLooksLike = { maxguard: 'protect', extremeevoboost: 'bellydrum' };

const rows = readFileSync(join(here, '../showdown_replay/gen2.tsv'), 'utf8').split('\n').map(line => line.split('\t'));
const idOf = name => name.toLowerCase().replace(/[^a-z0-9]/g, '').replace('blackbelti', 'blackbelt').replace('psychicm', 'psychic');
const names = kind => rows.filter(row => row[0] === kind)
	.map(row => idOf(row[2]));
const kEffectNames = Object.fromEntries(rows.filter(row => row[0] === 'move').map(row => [idOf(row[2]), row[6]]));

for (const file of process.argv.length > 2 ? process.argv.slice(2) : Object.keys(kRules)) {
	const dex = Dex.mod(kRules[file].mod ?? file);
	const has = thing => thing.exists && thing.gen <= dex.gen && !thing.isNonstandard;
	const list = object => Object.entries(object).map(([key, value]) => `  ${JSON.stringify(key)}: ${JSON.stringify(value)}`).join(',\n');
	const species = {}, moves = {}, items = {};
	const stats = ({ hp, atk, def, spe, spa, spd }) => [hp, atk, def, spe, spa, spd];
	const abilitiesOf = mon => Object.values(mon.abilities).filter(a => has(dex.abilities.get(a)));
	for (const name of names('species')) {
		const mon = dex.species.get(name);
		if (!has(mon)) continue;
		species[mon.id] = { types: mon.types };
		if (`${stats(mon.baseStats)}` !== `${stats(kStadium2.species.get(name).baseStats)}`) species[mon.id].baseStats = stats(mon.baseStats);
		if (dex.gen < 3) continue;
		species[mon.id].abilities = abilitiesOf(mon);
		species[mon.id].weight = mon.weightkg;
	}
	for (const name of names('move')) {
		const move = dex.moves.get(name);
		if (has(move) && !bannedIn(dex).includes(move.id)) moves[move.id] = ruleOf(dex, move);
	}
	for (const mon of dex.species.all()) {
		if (!has(mon) || species[mon.id] || !isOwn(dex, mon)) continue;
		species[mon.id] = { name: nameOf(mon), types: mon.types, baseStats: stats(mon.baseStats), abilities: abilitiesOf(mon), weight: mon.weightkg };
	}
	for (const move of dex.moves.all()) {
		if (has(move) && !moves[move.id] && !move.isZ && !move.isMax && !bannedIn(dex).includes(move.id) && move.id !== 'struggle')
			moves[move.id] = newRuleOf(dex, move);
	}
	if (dex.gen >= 2) {
		for (const name of names('item')) {
			const old = Dex.mod('gen2').items.get(name);
			const item = dex.items.get(dex.gen >= 3 && kBerries[old.id] || old.id);
			if (old.exists && !old.isNonstandard && has(item)) items[old.id] = item.id;
		}
	}
	// what only the generation's gimmicks need: Mega Stones, Z-Crystals and the orbs, and the moves they turn others into
	const gimmickItems = {}, gimmickMoves = {};
	for (const item of dex.items.all()) {
		if (has(item) && (item.megaStone || item.zMove || ['redorb', 'blueorb', 'ultranecroziumz'].includes(item.id))) gimmickItems[item.id] = nameOf(item);
	}
	for (const move of dex.moves.all()) {
		if (has(move) && (move.isZ || move.isMax)) gimmickMoves[move.id] = { name: nameOf(move), type: move.type, looks: kStatusLooksLike[move.id] || kLooksLike[move.type] };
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
	const section = (key, entries) => Object.keys(entries).length ? `,\n ${JSON.stringify(key)}: {\n${list(entries)}\n }` : '';
	const { name, format } = kRules[file];
	writeFileSync(join(here, file + '.json'), `{
 "name": ${JSON.stringify(name)},
 "format": ${JSON.stringify(format)},
 "gen": ${dex.gen},
 "species": {\n${list(species)}\n },
 "typeChart": {\n${list(chart)}\n },
 "moves": {\n${list(moves)}\n },
 "items": {\n${list(items)}\n }${section('gimmickItems', gimmickItems)}${section('gimmickMoves', gimmickMoves)}
}
`);
	console.log(`${file}.json: ${Object.keys(species).length} Pokémon, ${Object.keys(moves).length} moves, ${Object.keys(items).length} items`);
}
