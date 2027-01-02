# Battles decided by Pokémon Showdown

In this mode Showdown's simulator decides everything in a battle and Stadium 2 only shows it. It is the first step
toward battles whose rules do not come from the game. For now it is desktop only and covers the battles of the debug
menu's Battle Debug screen.

## Setting it up

When the simulator or Node is missing, the game offers to download both: in Custom Cups, in Battle Debug when Showdown decides,
and on the launcher's Gameplay page while "Custom cup Pokémon as rentals" is on. It asks first. No git, Node or npm is needed,
only `curl` and `tar`, which Windows 10 and later, macOS and most Linux systems have. `diaulos --setup-simulator` does the same
without the game.

The download (about 50 to 70 MB) is a fixed version of Node.js from nodejs.org, the simulator's source from GitHub at the submodule's
commit, and the packages in its `package-lock.json` from npm. It is built in `showdown-simulator` in the data folder, about 300 MB,
which can be deleted at any time. After an update of Diaulos that needs a newer simulator, the game offers it again. What went
wrong is in `showdown-setup.log`. A simulator of your own, set up as below, comes first and is never changed.

To set it up yourself:

1. Install Node 22 or newer.
2. Build the simulator, the submodule
   [pokemon-showdown-stateful](https://github.com/bike-noonwood/pokemon-showdown-stateful). In the diaulos checkout:

   ```sh
   git submodule update --init pokemon-showdown-stateful
   cd pokemon-showdown-stateful
   npm ci
   node build
   ```

   Run `npm ci` and `node build` again whenever the submodule moves to a newer commit. A game built in the checkout
   (`build/`, `build-win-llvm/`) finds it there. A game elsewhere looks for a `pokemon-showdown-stateful` folder beside
   it or in its data folder. `PORT_SHOWDOWN_DIR` names another folder, `PORT_SHOWDOWN_NODE` another Node.

In Battle Debug, press Z until the bottom line says "Showdown decides", then start a battle. `PORT_SHOWDOWN_BATTLES=1`
starts with it on.

## How it works

The engine asks both sides for commands in one place (`BattleThread_RequestTurnChoices`), and the simulator stops for commands at the same
moments. Each stop gives one Log: the state before, the events, and the state after (`sim/STATEFUL-LOG.md` there).

| Moment | What happens | Where |
| --- | --- | --- |
| The battle starts | Both teams go to the simulator as `gen2stadiumou` without Team Preview | `Port_ShowdownBattle_Start` |
| Both sides have picked | The picks go to the simulator, whose next Log steers the engine's rolls and damage | `Port_ShowdownBattle_Chosen`, `replay_steer.c` |
| The end of the turn | Played from the events, not by the game's own rules | `showdown_residual.c` |
| Before the next pick | The game's state is compared with the Log's | `Port_ShowdownBattle_Settle` |

The comparison covers what the player can see: the active Pokémon, HP, status, stats, items, PP, stat stages, types,
weather, screens and Spikes, and conditions such as confusion or a Substitute. Counters the player cannot see (turns of
sleep or confusion left, a Substitute's HP) are taken over from the simulator and only noted.

## When the game cannot show what Showdown did

Any visible difference, event the game has nothing for, or command only one of the two allows is a gap. How much a gap
matters cannot be judged by the program, so the game crashes on purpose, with a message that names it. The battle is
saved as turns begin, so it can be resumed: open Battle Debug and press Start. The simulator plays the recorded commands
again from the same seed, and the battle goes on from the start of that turn. There is one record: finishing or leaving
a Showdown battle removes it, and starting a new one replaces it.

A turn is not saved while an active Pokémon is in the middle of a move that takes several turns, is transformed or has
a Substitute, or while Future Sight is on its way: the game could not be put back into those states. The record then
stays at the last turn without them.

If the turn is resumed with the same commands, the same gap comes again. Choose something else.

The data folder's `showdown/` holds:

- `suspend.json`: the battle that can be resumed, with the gap's reason and Log.
- `mismatches.log`: every gap, and every hidden counter taken over, by step and turn.
- `last.log`: everything sent to the simulator in the last battle, and every Log.

## Known differences and limits

- Rage raises Attack a stage in Showdown. Stadium 2 counts it apart; in this mode it raises Attack too.
- Lock-On lasts until the next move in Stadium 2, and only through the next turn in Showdown. Disable ends before a move
  in Stadium 2, and at the end of a turn in Showdown. A charged move waits when a faint ends the turn early in Stadium 2,
  and is lost in Showdown. Conversion 2 works after moves in Showdown that it fails on in Stadium 2. Healing and recoil
  can round the other way, and Showdown has recoil after the last knock-out. All of these go Showdown's way here.
- After a faint, the game asks for the replacement in the middle of the end of the turn, Showdown after all of it. This
  mode does it Showdown's way.
- Sleep Clause counts Pokémon asleep from Rest, as in the original game and in Showdown's Stadium Sleep Clause. The
  "Sleep Clause ignores Rest" enhancement is off in these battles.
- Of the gags, Metronome Mode is off in these battles, and a team with the rental Missingno. stops the battle when it
  starts: the simulator does not have it.
- The launcher's Battle rules do not count in these battles, nor in a custom cup: the simulator has its own. With a mod's
  Pokémon as a rental they count until a battle that has one on a team begins.
- The cheats that change stats or status are not known to the simulator and end in a gap.

## Other rules

Pokémon and moves from outside the game: [MODS.md](MODS.md). Cups made of them, whose battles are always decided by
Showdown: [CUP_MODS.md](CUP_MODS.md).

`PORT_SHOWDOWN_RULES=<file>` fights the battle with the rules in a rules file instead of Stadium 2's. This is a test of
what a mod could define, so it is not in the launcher. Custom cups name one of the files. They are in `tools/showdown_rules/`:

- `gen1.json` to `gen9.json`: each generation's Pokémon and moves, those that Stadium 2 lacks too, the items of Stadium 2
  that exist there, and its type chart. From Gen 3 on they have abilities and leave out Metronome, which could call moves
  the game cannot show. Gen 2's berries then go by their later names in the simulator (Gold Berry is Sitrus Berry) and keep
  their Stadium 2 names on screen. Gen 8 and 9 have only what is in Sword and Shield or Scarlet and Violet. They
  have no clauses. Gen 6 to 9 have their [gimmicks](#mega-evolution-z-moves-dynamax-and-terastallization).
- `stadium2.json`: Stadium 2's own rules, with its Sleep and Freeze Clauses. Without a file the game's engine plays them;
  with this one they are shown the way the other files' are.

`node tools/showdown_rules/make_rules.mjs` writes them again from the built simulator (with names, such as `gen7 gen1`, only
those). `kRules` in it is the list: rules for another of the simulator's mods need a line there. A file holds the
simulator's format, the type chart and, for everything Stadium 2 has that exists there, its types, abilities and all
that is not as in Stadium 2. What Stadium 2 does not have is there in full, with a `name` for the screen. At the start
of a battle, moves and items that do not exist are taken away, a Pokémon that does not exist stops the battle, and each
Pokémon gets its first ability.

A battle with a rules file does not run the game's engine and steer it, because the engine follows Gen 2's rules even
when every roll is given to it: of 20 random battles steered that way, all 20 had gaps. Instead
`src/port/showdown_player.cpp` shows each event of the Log with the game's own animations, texts and HP bars.
The comparison above still runs after every step. The type chart, the types of moves and Pokémon, the most PP a move can
have, and the stats that the menus and the COM read all come from the rules. The Fairy label and its color are the port's
(`src/port/fairy_type.c`).

### Pokémon and moves that Stadium 2 does not have

They are played with stand-ins, and the simulator still decides everything about them:

- A Pokémon without a model is shown as the Substitute doll: on the field, in the portraits, on the cards and in the
<<<<<<< HEAD
  results. Its name is cut to the ten letters the game has room for.
- A move without an animation plays Pound's, unless a mod has [effects for it](MODS.md#a-moves-own-effects). A Pokémon with a model does its own Pound; the doll stands still while the
=======
  results. Its name is cut to the ten letters the game has room for. The doll has no animations: when it is sent out or
  faints, it stands still for ten seconds (`STAND_IN_HOLD` in `fragment79_381170.c`).
- A move without an animation plays Pound's. A Pokémon with a model does its own Pound; the doll stands still while the
>>>>>>> origin/modding-development
  effects play.
- The move panels describe such a move with the simulator's own short description, in English, or
  with the `description` in a [`mod.json`](MODS.md#moves).

The game keeps a Pokémon and a move in one byte, so in a battle such a Pokémon or move borrows a number of the game's that
neither team uses (`Rules::FindSpecies` and `FindMove` in `src/port/showdown_rules.cpp`). `suspend.json` keeps who has
which number. The game has them back when the results screen closes. `tools/showdown_rules/teams/fallbacks.json` has two
teams to see all this with.

### Mega Evolution, Z-Moves, Dynamax and Terastallization

In a battle with the rules of the generation that has it, the move menu shows a panel for the Z button when the Pokémon can use
one (after a design of the Hippodrome community's for Stadion). Z chooses it for the next move, and the panel turns pink; Z
again takes it back. The simulator's request says what a Pokémon can use (`src/port/showdown_gimmicks.cpp`); of a rules file
with more than one, the menu offers the first. The COM uses Mega Evolution and Ultra Burst at once. The others it uses with a
move that does damage, in about one of four such turns and always with its last Pokémon.

- Mega Evolution, Primal Reversion, Ultra Burst: the types, stats and ability change, the model stays. The Mega Stones,
  Z-Crystals and orbs are in the file's `gimmickItems`. Like a Pokémon that Stadium 2 lacks, one borrows the number of an item,
  one that does not exist under the rules.
- Z-Moves and Max Moves are in `gimmickMoves`. Their `looks` is the game's move that plays for them, by their type. With one
  chosen, the R button's list shows their names.
- Dynamax: the Pokémon grows to 2.2 times its size and has its new HP for three turns. The camera moves back less than
  that, so it fills more of the screen. There is no Gigantamax.
- Terastallization: the type changes. The Tera Type is the Pokémon's first type, or `teraType` in a teams file
  (`PORT_SHOWDOWN_TEAMS`).

A battle cannot be resumed from a turn in which a Pokémon is Dynamaxed, but from the last one before.

### What Stadium 2 has no text for

Terrains, rooms, hail, Stealth Rock, Taunt, most abilities and the like are told with the simulator's own lines
(`src/port/showdown_lines.inc`, written by `node tools/showdown_rules/make_lines.mjs`), with the game's nearest animation:

- What a move does to its user goes with the move's animation, what it does to the other Pokémon with the hit.
- An ability is announced by name, then by its line if it has one.
- Hail and snow have no picture. Heavy rain and extremely harsh sunlight look like the game's rain and sunlight.
- A Pokémon that changes its form (Castform, Aegislash, Zygarde) gets the form's types and HP, and keeps its model.

An event without a line there is still a gap.

### Moves

A move in a rules file says only what is not as in Stadium 2, besides its type:

| Key | What it is |
| --- | --- |
| `name` | For a move Stadium 2 does not have: what the screen calls it |
| `description` | What the move panels say about a move that Stadium 2 does not have, or a mod's move based on this one |
| `category` | `Physical` or `Special`. Without it the move's type decides, as before Gen 4 |
| `power`, `accuracy` (in %), `pp` | As in Showdown, `pp` without PP Ups |
| `effects` | Up to two of the game's effect numbers (pokecrystal's `move_effect_constants.asm`); 0 is none |
| `chance` | The effects' chance, in % |
| `powerByWeight` | Low Kick: the power follows the target's `weight`, in kg, in the species' entry |
| `weights` | What else the COM weighs about it, for what Stadium 2 has nothing like, by [the weight's name](CUP_MODS.md#how-a-trainer-thinks) (`src/port/com_weights.cpp` says when it is worth something) |
| `failsOn` | Types that a status or a powder does nothing to, other than by the type chart |

A species whose base stats changed has `baseStats` (HP, Attack, Defense, Speed, Special Attack, Special Defense).

These are for the COM and the menus only: the simulator decides what a move does. The COM scores its moves with the
game's own code, in the same way as in Stadium 2, and only what it reads about them changes. `make_rules.mjs` stops with
an error at a move whose change these keys cannot tell.

### What still is Stadium 2's

- What the COM thinks of items (10% for the items that raise a type's power, 20% since Gen 4), abilities (it uses Ground
  moves on a Pokémon with Levitate), critical hits, priority, and the Speed lost to paralysis.
- The COM's choice of its team and lead, made before the rules apply.
- The start of the battle, and the level, DVs and Stat Exp that the stats are worked out from.
- The game has room for 63 PP, so a move with 64 (40 and three PP Ups, since Gen 3) shows 63.
- Special Attack and Special Defense are both on screen in Gen 1, with the same value.
- The Fairy label is only in English. So are the lines that come from the simulator.
- Only items that Stadium 2 has can be used, and Mega Stones, Z-Crystals and the like.

## Testing

`PORT_SHOWDOWN_AUTO=1` lets the COM play both sides, `PORT_SHOWDOWN_FUZZ=<seed>` gives every Pokémon random moves and items,
`PORT_SHOWDOWN_SEED=a,b,c,d` fixes the simulator's seed, `PORT_SHOWDOWN_ON_GAP=continue` notes gaps and goes on, and
`PORT_SHOWDOWN_GAP_AT=<turn>` makes one. `PORT_COM_SCORES=1` logs how the COM scored everything it could do. Under a rules file, the random battles also have random Pokémon and abilities;
`PORT_SHOWDOWN_FUZZ_TYPES=Steel,Fairy` keeps to Pokémon of those types. `PORT_SHOWDOWN_TEAMS=<file>` sets both teams
instead (`tools/showdown_rules/teams/`). The lines a battle showed are then in `showdown/shown.log`. A battle without pictures takes well under a minute:

```
SCREEN_DIFF_PORT_WINDOW=320x240 SCREEN_DIFF_PORT_RESOLUTION=1x python3 -I tools/screen_diff/run.py \
  tools/screen_diff/routes/showdown_battle.route out --port-only \
  --port-env PORT_BOOT_SCENE=debug:17 --port-env PORT_BOOT_SCENE_CHECK=0 \
  --port-env PORT_NO_RENDER=1 --port-env PORT_NO_RTT=1 --port-env PORT_NO_AUDIO=1 \
  --port-env PORT_SHOWDOWN_BATTLES=1 --port-env PORT_SHOWDOWN_AUTO=1 --port-env PORT_SHOWDOWN_FUZZ=1 \
  --port-env PORT_SHOWDOWN_SEED=1,1,1,1 --port-env PORT_SHOWDOWN_ON_GAP=continue
cat out/port_home/showdown/mismatches.log
```

### Every move and ability

`tools/showdown_rules/sweep.mjs` uses each move and ability that the rules files have in battles of the game's own and lists what
was a gap. It fights each battle with the simulator first, to choose commands that bring out what it tests. The game then
plays that script (`PORT_SHOWDOWN_SCRIPT=<file>`, which also ends the program with the battle).

```
export ROM=<the US ROM> DISPLAY=:99
node tools/showdown_rules/sweep.mjs plan out            # --only taunt,moxie for some of them
node tools/showdown_rules/sweep.mjs run out             # or name battles; SWEEP_JOBS=8 at once
node tools/showdown_rules/sweep.mjs report out          # out/report.tsv
node tools/showdown_rules/sweep.mjs show gen9 taunt     # the events of its own battle
```

Not reached: abilities that need a partner or Terastallization.

`sweep.mjs random out 140` writes battles of two random teams instead, with random commands and the gimmicks among them, for what only
goes wrong in combination; `run` and `report` are the same. `random out 10 141` goes on with ten others. In both kinds the script
gives the commands. For the menu's and the COM's own, play such a file as `PORT_SHOWDOWN_TEAMS` with `PORT_SHOWDOWN_AUTO=1`.
