// Uses every move and ability that the rules files have in battles of the game's own, and lists what it could not show:
//   node tools/showdown_rules/sweep.mjs plan <folder> [--only taunt,moxie]     writes the battles (<folder>/*.json)
//   node tools/showdown_rules/sweep.mjs random <folder> [count] [first]        or battles with everything at random
//   node tools/showdown_rules/sweep.mjs run <folder> [battle...]               fights them in the game, a few at a time
//   node tools/showdown_rules/sweep.mjs report <folder>                        what came of each: <folder>/report.tsv
//   node tools/showdown_rules/sweep.mjs show <rules> <move or ability>         the events of its own battle
// Each move and ability is tested under the newest generation that has it. A battle is fought here first, by the same
// simulator and seed, to choose the commands; the game then gets them as a script (PORT_SHOWDOWN_SCRIPT). `run` needs ROM
// and a display, as tools/screen_diff/run.py does. PORT_SHOWDOWN_ON_GAP=continue notes gaps, a real crash ends the battle.
import { createRequire } from 'node:module';
import { spawn } from 'node:child_process';
import { existsSync, mkdirSync, readFileSync, readdirSync, rmSync, writeFileSync } from 'node:fs';
import { dirname, join, resolve } from 'node:path';
import { fileURLToPath } from 'node:url';

const here = dirname(fileURLToPath(import.meta.url));
const require = createRequire(join(here, '../../pokemon-showdown-stateful/package.json'));
const kGens = ['gen9', 'gen8', 'gen7', 'gen6', 'gen5', 'gen4', 'gen3'];
const kJobs = Number(process.env.SWEEP_JOBS || 4);
const idOf = text => `${text}`.replace(/^[^:]*: /, '').toLowerCase().replace(/[^a-z0-9]/g, '');

// ---- what to test with ----

const kBulky = ['snorlax', 'slowbro', 'umbreon', 'dragonite', 'tyranitar', 'ampharos', 'vaporeon', 'blissey', 'donphan', 'quagsire', 'skarmory', 'steelix'];
// Moves only one Pokémon can use, and abilities that only do something with a certain move, item or Pokémon
const kUser = { aurawheel: 'morpeko', darkvoid: 'darkrai', hyperspacefury: 'hoopaunbound', burnup: 'charizard', doubleshock: 'ampharos' };
const kOwner = { zenmode: 'darmanitan', schooling: 'wishiwashi', shieldsdown: 'minior', multitype: 'arceus', rkssystem: 'silvally', forecast: 'castform', battlebond: 'greninjabond' };
const kAbilityMoves = {
	stancechange: ['kingsshield', 'shadowball'], baddreams: ['spore'], battlebond: ['surf', 'watergun'], asonespectrier: ['tackle', 'watergun'], gulpmissile: ['surf'], disguise: ['shadowclaw'], unburden: ['acrobatics'], contrary: ['leafstorm'],
	dancer: ['rest'], hungerswitch: ['protect'], liquidooze: ['rest'], corrosion: ['toxic'], poisonpuppeteer: ['toxic'],
	electromorphosis: ['thunderbolt'], flashfire: ['flamethrower'], truant: ['bodyslam', 'bodyslam'],
	magician: ['bodyslam'], scrappy: ['bodyslam'], stench: ['bodyslam'], poisontouch: ['bodyslam'],
};
const kFoeMoves = ['falseswipe', 'watergun', 'growl', 'recover'];
// What an ability is faced with, in this order: each status on another Pokémon (Roar), then one of each kind, a foe that is
// easily knocked out (Tail Whip) and one that knocks out (Close Combat)
const kFaced = ['falseswipe', 'falseswipe', 'growl', 'attract', 'thunderwave', 'falseswipe', 'roar', 'toxic', 'falseswipe', 'roar',
	'willowisp', 'roar', 'spore', 'falseswipe', 'confuseray',
	'surf', 'thunderbolt', 'icebeam', 'flamethrower', 'earthquake', 'knockoff', 'bugbite', 'shadowball', 'gigadrain', 'stealthrock',
	'raindance', 'raindance', 'sunnyday', 'sunnyday', 'sandstorm', 'hail', 'falseswipe', 'falseswipe', ...Array(5).fill('tailwhip'), ...Array(3).fill('closecombat')];
// What brings out the abilities that do nothing at any of that
const kFacedBy = {
	aftermath: Array(5).fill('crunch'), innardsout: Array(9).fill('crunch'), angerpoint: ['stormthrow', 'frostbreath', 'falseswipe'], anticipation: ['fissure'], sturdy: ['fissure', 'closecombat'],
	armortail: ['quickattack'], dazzling: ['quickattack'], queenlymajesty: ['quickattack'], leafguard: ['sunnyday', 'thunderwave', 'yawn'],
	bigpecks: ['leer'], keeneye: ['sandattack'], illuminate: ['sandattack'], mindseye: ['sandattack'],
	sweetveil: ['spore', 'yawn'], damp: ['explosion'], opportunist: ['swordsdance', 'dragondance'], steadfast: ['fakeout', 'fakeout', 'ironhead', 'ironhead', 'ironhead'],
	windrider: ['icywind', 'tailwind'], mimicry: ['electricterrain', 'falseswipe', 'falseswipe', 'falseswipe', 'falseswipe', 'falseswipe'], stickyhold: ['knockoff'],
	hydration: ['raindance', 'thunderwave', 'falseswipe'], limber: ['thunderwave', 'thunderwave'], poisonheal: ['toxic', 'falseswipe', 'falseswipe'],
	flowergift: ['sunnyday', ...Array(5).fill('falseswipe')], forecast: ['raindance', 'sunnyday', 'hail', ...Array(5).fill('falseswipe')], trace: ['falseswipe'],
	innerfocus: ['falseswipe'], scrappy: ['falseswipe'], owntempo: ['confuseray'], zenmode: Array(4).fill('closecombat'), powerconstruct: Array(4).fill('closecombat'),
	schooling: Array(5).fill('closecombat'), stancechange: Array(4).fill('falseswipe'), baddreams: Array(4).fill('falseswipe'), pickup: Array(3).fill('fling'), moxie: Array(6).fill('tailwhip'),
	chillingneigh: Array(6).fill('tailwhip'), asoneglastrier: Array(6).fill('tailwhip'), asonespectrier: Array(6).fill('tailwhip'), battlebond: Array(6).fill('tailwhip'),
	grimneigh: Array(6).fill('tailwhip'), soulheart: Array(6).fill('tailwhip'), beastboost: Array(6).fill('tailwhip'), supremeoverlord: Array(12).fill('closecombat'),
	dancer: ['swordsdance', 'dragondance', 'featherdance'], windpower: ['icywind', 'tailwind', 'icywind'], flowerveil: ['forestscurse', 'growl', 'thunderwave', 'yawn'],
	cheekpouch: Array(4).fill('closecombat'), justified: ['crunch', 'falseswipe'], waterveil: ['willowisp', 'willowisp'], waterbubble: ['willowisp', 'willowisp'],
	icebody: ['hail', ...Array(4).fill('closecombat')], screencleaner: ['reflect', 'falseswipe', 'roar', 'falseswipe'],
};
const kFoeAbility = { innerfocus: 'Intimidate', scrappy: 'Intimidate', trace: 'Intimidate', guarddog: 'Intimidate', magicguard: 'Rough Skin' };
// They do something only beside a partner, or after Terastallizing
const kOutOfReach = ['battery', 'commander', 'costar', 'curiousmedicine', 'friendguard', 'healer', 'hospitality', 'minus', 'plus', 'powerofalchemy', 'powerspot',
	'receiver', 'symbiosis', 'telepathy', 'teraformzero', 'embodyaspectcornerstone', 'embodyaspecthearthflame', 'embodyaspectteal', 'embodyaspectwellspring'];
const kStrong = ['closecombat', 'crunch'];

// ---- battles ----

function load(gen) {
	const { Dex } = require('./dist/sim');
	const rules = JSON.parse(readFileSync(join(here, gen + '.json'), 'utf8'));
	return { gen, rules, dex: Dex.mod(gen), has: move => !!rules.moves[move] };
}
const nameOf = (world, mon, n) => world.dex.species.get(mon).name.slice(0, 15) + (n ? ` ${n}` : '');

function team(world, mons) {
	const used = [];
	return mons.map(mon => {
		let name = nameOf(world, mon.species, 0);
		for (let n = 2; used.includes(name); n++) name = nameOf(world, mon.species, n);
		used.push(name);
		// hard to knock out and weak, so that everything gets its turn
		const stats = (bulk, force) => ({ hp: bulk, atk: force, def: bulk, spa: force, spd: bulk, spe: bulk });
		const strong = mon.strong;
		return { name, species: mon.species, item: mon.item || '', ability: mon.ability || 'No Ability', moves: mon.moves,
			nature: '', gender: mon.gender || '', level: mon.level || 100, happiness: 255, teraType: mon.teraType, evs: stats(strong ? 0 : 252, strong ? 252 : 0), ivs: stats(30, strong ? 30 : 0) };
	});
}

// Fights it to the end of both plans. pick(side, request, battle): the command, null to end the battle
// hidden: a refused command gives way to another one
function fight(world, mons, pick, most, seed = '1,2,3,4', hidden = false) {
	const { Battle } = require('./dist/sim');
	const teams = mons.map(side => team(world, side));
	const options = { formatid: world.rules.format, seed };
	const battle = new Battle(options);
	const start = [`>start ${JSON.stringify(options)}`];
	['p1', 'p2'].forEach((side, i) => {
		const player = { name: i ? '2P' : '1P', team: teams[i] };
		start.push(`>player ${side} ${JSON.stringify(player)}`);
		battle.setPlayer(side, JSON.parse(JSON.stringify(player)));
	});
	const steps = [];
	while (!battle.ended && steps.length < most) {
		const lines = [];
		const log = battle.stateLogs.at(-1);
		for (const side of ['p1', 'p2']) {
			const request = log.requests[side];
			if (!request || request.wait) continue;
			const command = pick(side, request, battle, log);
			if (command === null) {
				lines.length = 0;
				break;
			}
			lines.push(`>${side} ${command}`);
		}
		if (!lines.length) break;
		const count = battle.stateLogs.length;
		for (const line of [...lines]) {
			if (battle.choose(line.slice(1, 3), line.slice(4))) continue;
			// (Imprison and trapping abilities are not in the request: another command then)
			const others = (log.requests[line.slice(1, 3)].active?.[0].moves || []).map((move, i) => `move ${i + 1}`).concat('default');
			const other = others.find(command => battle.choose(line.slice(1, 3), command));
			if (!hidden || !other) throw new Error(`refused: ${line} (${JSON.stringify(log.requests)})`);
			lines[lines.indexOf(line)] = `>${line.slice(1, 3)} ${other}`;
		}
		if (battle.stateLogs.length === count) throw new Error(`no answer to ${lines}`);
		steps.push(lines);
	}
	if (!battle.ended) steps.push(['>forcelose p2']);
	return { script: { rules: join(here, world.gen + '.json'), '1P': teams[0], '2P': teams[1], start, steps }, logs: [...battle.stateLogs] };
}

const living = request => request.side.pokemon.map((mon, i) => ({ mon, at: i + 1 }))
	.filter(({ mon }) => !mon.active && !mon.condition.endsWith(' fnt'));
const share = mon => {
	const [hp, most] = mon.condition.split(' ')[0].split('/').map(Number);
	return most ? hp / most : 0;
};
const canSwitch = request => !request.active[0].trapped && !request.active[0].maybeTrapped;
const usable = request => request.active[0].moves.map((move, i) => ({ move, at: i + 1 }))
	.filter(({ move }) => !move.disabled && (move.pp === undefined || move.pp > 0));

function replace(request, wanted = () => 0) {
	const reviving = request.side.pokemon.findIndex(mon => mon.reviving);
	if (reviving >= 0) return `switch ${request.side.pokemon.findIndex(mon => mon.condition.endsWith(' fnt')) + 1}`;
	const choice = living(request).sort((a, b) => wanted(b.mon) - wanted(a.mon))[0];
	return choice ? `switch ${choice.at}` : 'pass';
}

// Six Pokémon use four moves each, twice, on foes that hit, lower stats and recover
function moveBattle(world, rows, seed) {
	const free = kBulky.filter(mon => world.rules.species[mon]);
	const mons = [];
	for (const four of rows) {
		mons.push({ species: four.map(move => kUser[move]).find(mon => mon && world.rules.species[mon]) || free[mons.length % free.length],
			item: mons.length % 2 ? 'leftovers' : 'sitrusberry', moves: four });
	}
	const foes = free.slice(-6).map((species, i) => ({ species, item: i % 2 ? 'leftovers' : 'sitrusberry', moves: kFoeMoves.filter(world.has) }));
	const uses = {};
	// what ends the user's stay comes last
	const leaves = move => { const data = world.dex.moves.get(move); return !!(data.selfdestruct || data.selfSwitch || data.id === 'teleport'); };
	const cost = move => (uses[move] || 0) + (leaves(move) ? 1.5 : 0);
	const left = mon => mon.moves.map(idOf).filter(move => (uses[move.replace(/\d+$/, '')] || 0) < 2).length;
	return fight(world, [mons, foes], (side, request, battle, log) => {
		if (side === 'p2') {
			if (request.forceSwitch) return replace(request);
			const moves = usable(request), heal = moves.find(({ move }) => move.id === 'recover');
			return heal && share(request.side.pokemon[0]) < 0.5 ? `move ${heal.at}` : `move ${moves[log.step % moves.length].at}`;
		}
		if (request.forceSwitch) return replace(request, left);
		const options = usable(request).sort((a, b) => cost(a.move.id) - cost(b.move.id));
		const next = living(request).find(({ mon }) => left(mon) > 0);
		if ((uses[options[0].move.id] || 0) >= 2 && !request.active[0].trapped) {
			if (!next) return null;
			if (canSwitch(request)) return `switch ${next.at}`;
		}
		uses[options[0].move.id] = (uses[options[0].move.id] || 0) + 1;
		return `move ${options[0].at}`;
	}, 180, seed);
}

// Two teams of anything that the rules have, and any commands
function randomBattle(world, number) {
	let state = number * 2654435761 >>> 0;
	const next = n => { state = Math.imul(state, 1664525) + 1013904223 >>> 0; return (state >>> 16) % n; };
	const any = list => list[next(list.length)];
	const species = Object.keys(world.rules.species), moves = Object.keys(world.rules.moves).filter(move => move !== 'struggle'), items = Object.values(world.rules.items);
	// Mega Stones and Z-Crystals for about half of them, if the rules have any
	const gimmicks = Object.keys(world.rules.gimmickItems || {}), types = Object.keys(world.rules.typeChart);
	const mons = [0, 1].map(() => Array.from({ length: 6 }, () => {
		const held = gimmicks.length && next(2) ? world.dex.items.get(any(gimmicks)) : null, users = held?.itemUser?.map(idOf).filter(user => world.rules.species[user]) || [];
		const mon = users.length ? any(users) : any(species), four = new Set(held?.zMoveFrom && world.has(idOf(held.zMoveFrom)) ? [idOf(held.zMoveFrom)] : []);
		while (four.size < 4) four.add(any(moves));
		return { species: mon, ability: any(world.rules.species[mon].abilities || ['']), moves: [...four], item: held ? held.id : next(4) ? any(items) : '', strong: next(2), teraType: any(types) };
	}));
	return fight(world, mons, (side, request) => {
		if (request.forceSwitch) return replace(request, () => next(100));
		if (living(request).length && canSwitch(request) && next(8) === 0) return `switch ${any(living(request)).at}`;
		const active = request.active[0], { at } = any(usable(request));
		const ways = ['terastallize', 'dynamax', 'mega', 'ultra', 'zmove'].filter((way, i) => [active.canTerastallize, active.canDynamax, active.canMegaEvo, active.canUltraBurst, active.canZMove?.[at - 1]][i]);
		return `move ${at}${ways.length && next(3) === 0 ? ' ' + any(ways) : ''}`;
	}, 200, [1, 2, 3, 4].map(k => number * k % 65521).join(), true);
}
function random(folder, count, first) {
	mkdirSync(folder, { recursive: true });
	for (let number = first; number < first + count; number++) {
		const gen = kGens[number % kGens.length], { script } = randomBattle(load(gen), number);
		writeFileSync(join(folder, `random-${gen}-${number}.json`), JSON.stringify(script));
	}
}

function ownerOf(world, ability) {
	const named = kOwner[ability];
	if (named) return world.rules.species[named] && named;
	const name = world.dex.abilities.get(ability).name;
	const all = Object.keys(world.rules.species);
	const bulk = mon => { const base = world.dex.species.get(mon).baseStats; return base.hp * Math.min(base.def, base.spd); };
	return all.filter(mon => world.rules.species[mon].abilities?.includes(name)).sort((a, b) => bulk(b) - bulk(a))[0];
}

// The owners of up to six abilities face foes one after the other. faced: the moves for each ability
function abilityBattle(world, abilities, faced, seed) {
	const known = move => world.has(move) ? move : move === 'hail' && world.has('snowscape') ? 'snowscape' : null;
	const alone = abilities.length === 1; // (then there are more of it, to go on when one leaves)
	const todo = abilities.map(ability => (faced?.[ability] || kFacedBy[ability] || kFaced).map(known).filter(Boolean));
	const needed = [...new Set(todo.flat())], plain = needed.filter(move => move !== 'tailwhip' && !kStrong.includes(move));
	const foes = [], species = kBulky.filter(mon => world.rules.species[mon]);
	for (let i = 0; i < plain.length; i += 4) foes.push({ species: species[foes.length], moves: plain.slice(i, i + 4), item: 'sitrusberry',
		ability: alone && kFoeAbility[abilities[0]] });
	if (needed.includes('tailwhip')) foes.push({ species: 'pichu', moves: ['tailwhip'], level: 5 });
	if (kStrong.some(move => needed.includes(move))) foes.push({ species: 'snorlax', moves: kStrong.filter(move => needed.includes(move)), strong: true });
	if (foes.length < 3) foes.push({ species: 'blissey', moves: ['falseswipe', 'tackle'].filter(world.has) });
	const mons = abilities.map(ability => ({ species: ownerOf(world, ability) || 'snorlax', ability: world.dex.abilities.get(ability).name, item: ['magician', 'pickup'].includes(ability) ? '' : 'sitrusberry',
		moves: [...new Set([...(kAbilityMoves[ability] || []), 'tackle', 'recover', 'swordsdance', 'watergun'])].filter(world.has).slice(0, 4) }));
	if (alone) for (let i = 0; i < 5; i++) mons.push({ ...mons[0] });
	return fight(world, [mons, foes], (side, request, battle, log) => {
		const plan = todo[alone ? 0 : log.endState.sides[0].active[0]] || [];
		if (side === 'p1') {
			const order = mon => alone ? 1 : todo[mon.teamIndex]?.length || 0;
			if (request.forceSwitch) return replace(request, order);
			if (!plan.length) {
				const next = !alone && living(request).find(({ mon }) => order(mon) > 0);
				if (!next) return null;
				if (canSwitch(request)) return `switch ${next.at}`;
			}
			const options = usable(request), heal = options.find(({ move }) => move.id === 'recover');
			if (heal && share(request.side.pokemon[0]) < 0.6 && !kStrong.includes(plan[0])) return `move ${heal.at}`;
			const others = options.filter(option => option !== heal);
			return `move ${(others[log.step % others.length] || options[0]).at}`;
		}
		const wants = mon => plan.length && mon.moves.map(idOf).includes(plan[0]) ? 1 : 0;
		if (request.forceSwitch) return replace(request, wants);
		while (plan.length) {
			const here = usable(request).find(({ move }) => move.id === plan[0]);
			if (here) {
				plan.shift();
				return `move ${here.at}`;
			}
			const other = living(request).find(({ mon }) => wants(mon));
			if (other && canSwitch(request)) return `switch ${other.at}`;
			plan.shift();
		}
		return `move ${usable(request)[0].at}`;
	}, alone ? 90 : 240, seed);
}

// The events that name a thing
const names = (event, id) => {
	if (/forme?change|detailschange/.test(event.type) && (kFacedBy[id] || id in kOwner)) return true;
	const tags = event.kwargs || {};
	return [event.ability, event.effect, event.move, event.reason, event.condition, tags.from, ...(event.args || [])].some(text => text && idOf(text) === id);
};

const kindOf = event => [event.type, event.effect, event.condition, event.stat, event.status, event.kwargs?.from].join('|');

function plan(folder, only) {
	mkdirSync(folder, { recursive: true });
	for (const file of readdirSync(folder)) if (/^(moves|abilities)-.*\.json$/.test(file)) rmSync(join(folder, file));
	const seen = new Set(), list = {};
	const note = (kind, id, gen, battle, events) => { list[`${kind} ${id}`] = { kind, id, gen, battle, events }; };
	const wanted = id => !only || only.includes(id);
	for (const gen of kGens) {
		const world = load(gen);
		const fresh = (kind, ids) => ids.filter(id => !seen.has(`${kind} ${id}`) && seen.add(`${kind} ${id}`) && wanted(id));
		const save = (battle, script) => writeFileSync(join(folder, battle + '.json'), JSON.stringify(script));
		// what a battle did not get to goes into another one
		let moves = fresh('move', Object.keys(world.rules.moves).filter(move => move !== 'struggle')), number = 0;
		for (let round = 0; round < 3 && moves.length; round++) {
			const alone = moves.filter(move => kUser[move]), rest = moves.filter(move => !kUser[move]);
			const rows = alone.map(move => [move, ...rest.splice(0, 3)]), missed = [];
			while (rest.length) rows.push(rest.splice(0, 4));
			for (let i = 0; i < rows.length; i += 4) {
				const six = rows.slice(i, i + 4), battle = `moves-${gen}-${++number}`;
				const { script, logs } = moveBattle(world, six);
				save(battle, script);
				const events = logs.flatMap(log => log.events);
				for (const move of six.flat()) {
					const uses = events.filter(event => event.type === 'move' && idOf(event.move) === move).length;
					note('move', move, gen, battle, uses);
					if (!uses) missed.push(move);
				}
			}
			moves = missed.reverse();
		}
		const abilities = fresh('ability', world.dex.abilities.all().filter(a => !a.isNonstandard && a.gen <= world.dex.gen && a.id !== 'noability').map(a => a.id).filter(id => ownerOf(world, id)));
		// alone first, to see which moves bring out something new in it
		const faced = {}, shown = {};
		for (const ability of abilities) {
			const { logs } = abilityBattle(world, [ability]), useful = [], kinds = shown[ability] = new Set();
			for (const log of logs) {
				const before = kinds.size;
				for (const event of log.events) if (names(event, ability)) kinds.add(kindOf(event));
				const move = log.events.find(event => event.type === 'move' && event.pokemon.side === 'p2');
				if (kinds.size > before && move && log.step > 0) useful.push(idOf(move.move));
			}
			faced[ability] = useful.length ? useful : ['falseswipe'];
		}
		number = 0;
		const fightAs = six => {
			const battle = `abilities-${gen}-${++number}`, { script, logs } = abilityBattle(world, six, faced);
			save(battle, script);
			const events = logs.flatMap(log => log.events), missed = [];
			for (const ability of six) {
				const kinds = new Set(events.filter(event => names(event, ability)).map(kindOf));
				note('ability', ability, gen, battle, kinds.size);
				if (kinds.size < shown[ability].size) missed.push(ability);
			}
			return missed;
		};
		const missed = [];
		const together = abilities.filter(ability => !kFacedBy[ability]);
		for (let i = 0; i < together.length; i += 6) missed.push(...fightAs(together.slice(i, i + 6)));
		missed.push(...abilities.filter(ability => kFacedBy[ability]));
		for (const ability of missed) { // as it was alone
			faced[ability] = kFacedBy[ability] || kFaced.slice(0, 20);
			fightAs([ability]);
		}
	}
	writeFileSync(join(folder, 'plan.json'), JSON.stringify(list, null, 1));
	const all = Object.values(list), files = new Set(all.map(entry => entry.battle));
	console.log(`${files.size} battles: ${all.filter(entry => entry.kind === 'move').length} moves, ${all.filter(entry => entry.kind === 'ability').length} abilities`);
	for (const kind of ['move', 'ability']) console.log(`${kind} without an event: ${all.filter(entry => entry.kind === kind && !entry.events).map(entry => entry.id).join(' ')}`);
}

// ---- in the game ----

function play(folder, battle) {
	const out = join(folder, 'run', battle);
	rmSync(out, { recursive: true, force: true });
	mkdirSync(out, { recursive: true });
	const flags = { PORT_BOOT_SCENE: 'debug:17', PORT_BOOT_SCENE_CHECK: 0, PORT_NO_RENDER: 1, PORT_NO_RTT: 1, PORT_NO_AUDIO: 1, PORT_SHOWDOWN_BATTLES: 1,
		PORT_SHOWDOWN_AUTO: 1, PORT_SHOWDOWN_ON_GAP: 'continue', PORT_SHOWDOWN_NO_DIALOG: 1, PORT_SHOWDOWN_SCRIPT: join(folder, battle + '.json') };
	// (the same way into the battle, with time for a long one)
	const route = join(out, 'sweep.route');
	writeFileSync(route, readFileSync(join(here, '../screen_diff/routes/showdown_battle.route'), 'utf8').replace('60000 shot:end', '300000 shot:end'));
	const args = ['-I', join(here, '../screen_diff/run.py'), route, out, '--port-only'];
	for (const [key, value] of Object.entries(flags)) args.push('--port-env', `${key}=${value}`);
	const env = { ...process.env, SCREEN_DIFF_PORT_WINDOW: '320x240', SCREEN_DIFF_PORT_RESOLUTION: '1x' };
	return new Promise(done => spawn('python3', args, { env, stdio: 'ignore' }).on('exit', () => done(result(folder, battle))));
}

// How a battle went: its gaps, by turn, and whether it came to its end
function result(folder, battle) {
	const file = join(folder, 'run', battle, 'port_home/showdown/mismatches.log');
	const log = existsSync(file) ? readFileSync(file, 'utf8') : '';
	const gaps = [...log.matchAll(/^GAP step (-?\d+) turn (\d+): (.*)$/gm)].map(([, step, turn, what]) => ({ step: +step, turn: +turn, what }));
	return { battle, gaps, ended: /---- the battle ended/.test(log) };
}

// Which of a battle's moves and abilities a gap is about: what its event names, else the move that was used
function causesOf(gap, tested, logs) {
	const event = gap.what.includes('{') ? JSON.parse(gap.what.slice(gap.what.indexOf('{'))) : null;
	const named = event ? tested.filter(({ id }) => names(event, id)) : [];
	if (named.length) return named;
	if (event?.kwargs?.upkeep) return []; // (a weather's next turns)
	// (a turn can end in a switch and go on: the gap is in the Log of its step)
	const events = logs.find(log => log.step === gap.step)?.events || [];
	const used = tested.filter(({ kind, id }) => events.some(other => names(other, id) && (kind === 'ability' || other.type === 'move')));
	return used.length ? used : tested.filter(({ id }) => logs.some(log => log.step < gap.step && log.events.some(other => names(other, id)))).slice(-1);
}

function report(folder) {
	const list = Object.values(JSON.parse(readFileSync(join(folder, 'plan.json'), 'utf8'))), others = [];
	for (const battle of new Set(list.map(entry => entry.battle))) {
		const { gaps, ended } = result(folder, battle), tested = list.filter(entry => entry.battle === battle);
		const file = join(folder, 'run', battle, 'port_home/showdown/last.log');
		const logs = existsSync(file) ? readFileSync(file, 'utf8').split('\n').filter(line => line.startsWith('{')).map(line => JSON.parse(line)) : [];
		for (const entry of tested) entry.result = logs.length ? entry.events ? 'shown' : kOutOfReach.includes(entry.id) ? 'out of reach' : 'no event' : 'not run';
		for (const gap of gaps) {
			const causes = causesOf(gap, tested, logs);
			for (const entry of causes) entry.gap ||= gap.what;
			if (!causes.length) others.push(`${battle}, turn ${gap.turn}: ${gap.what}`);
		}
		if (!ended && logs.length) others.push(`${battle}: stopped in step ${logs.at(-1).step}`);
	}
	for (const entry of list) if (entry.gap) entry.result = 'gap';
	const rows = list.map(({ kind, id, gen, battle, result, gap }) => [kind, id, gen, battle, result, gap || ''].join('\t'));
	writeFileSync(join(folder, 'report.tsv'), ['kind\tid\trules\tbattle\tresult\tgap', ...rows].join('\n') + '\n');
	for (const kind of ['move', 'ability']) {
		const count = {};
		for (const entry of list) if (entry.kind === kind) count[entry.result] = (count[entry.result] || 0) + 1;
		console.log(kind, count, list.filter(entry => entry.kind === kind && entry.gap).map(entry => entry.id).join(' '));
	}
	console.log(others.join('\n'));
}

async function run(folder, battles) {
	const queue = [...battles];
	await Promise.all(Array.from({ length: kJobs }, async () => {
		while (queue.length) {
			const began = Date.now(), { battle, gaps, ended } = await play(folder, queue.shift());
			console.log(`${battle}: ${ended ? 'to the end' : 'STOPPED'}, ${gaps.length} gaps, ${Math.round((Date.now() - began) / 1000)} s`);
		}
	}));
}

const [command, where, ...rest] = process.argv.slice(2);
const folder = where && resolve(where);
if (command === 'plan' && where) {
	const at = rest.indexOf('--only');
	plan(folder, at >= 0 ? rest[at + 1].split(',') : null);
} else if (command === 'random' && where) {
	random(folder, Number(rest[0] || 70), Number(rest[1] || 1));
} else if (command === 'run' && where) {
	await run(folder, rest.length ? rest : readdirSync(folder).filter(file => /^(moves|abilities|random)-.*json$/.test(file)).map(file => file.slice(0, -5)));
} else if (command === 'report' && where) {
	report(folder);
} else if (command === 'show' && rest.length) {
	const world = load(where), id = rest[0];
	const { logs } = world.has(id) ? moveBattle(world, [[id]]) : abilityBattle(world, [id]);
	const { formatProtocolLine } = require('./dist/sim/battle-events');
	for (const log of logs) for (const event of log.events) console.log(log.turn, formatProtocolLine(event));
} else {
	console.log('plan, random, run or report and a folder, or show: see the top of this file');
}
