# Mods: new Pokémon and moves

> **Make sure you have the rights to use all assets in mods you intend to distribute.**

Status: a first loader, on the `modding-development` branch. The keys can still change. Mods work in the battles that
[Showdown decides](SHOWDOWN_BATTLES.md), under a rules file.

A mod is a folder with a `mod.json` and the models it names. Mods are data: they cannot run code.
`mods/realistic-*` in this repository are complete examples.

The way to play with a mod is a [custom cup](CUP_MODS.md), which names its rentals and trainers. What follows is for trying
one in Battle Debug.

## Trying one

Put the mod's folder in `mods` inside Diaulos's data folder, or name it in `PORT_MODS` (several are separated by `;`).
A teams file can then use its Pokémon and moves by their ids:

```sh
PORT_MODS="mods/realistic-hawk;mods/realistic-octopus" PORT_BOOT_SCENE=debug:17 PORT_SHOWDOWN_BATTLES=1 \
PORT_SHOWDOWN_RULES=tools/showdown_rules/gen7.json PORT_SHOWDOWN_TEAMS=my_teams.json ./diaulos
```

`tools/showdown_rules/teams/animals.json` has all six animals, three on each side. It needs all six folders. In Battle
Debug, choose a trainer and press A. `[mods]` lines in the log name each mod found; a mistake in a mod is reported there too.

To look at a model without a ROM or a battle, put the mod's folder beside [the tech demo](USAGE.md#the-tech-demo): it shows the
idle, physical and hit clips on the reflective water. It does not read `basis`, `moves` or `moveAnimations`, so it says nothing
about how those behave in battle.

## mod.json

`format` (1), `id`, `name`, `version`, `rules` (the rules it is made for, `gen1` to `gen9`), `species` and `moves`.

### species

Required are `name`, `basis`, `types`, `abilities`, `baseStats`, `weight`, `model.file`, `animations` and `attachPoints`.

The key is the name in lower case with only letters and digits (`KING COBRA` is `kingcobra`).

| Key | Meaning |
|---|---|
| `name` | at most 10 letters |
| `basis` | a Stadium 2 Pokémon that lends its shadow, its cry (without a `cry` of its own), cameras and effect timing |
| `types`, `abilities`, `baseStats`, `weight`, `learnset` | as in Showdown; the simulator uses them |
| `model` | `file` (.glb), `scale` (game units for one unit of the model, 1 if left out; the animals are 60 to 85), `hover` (game units) |
| `animations` | `idle`, `hit`, `faint`, `physical` are required. Left out, `sleep` and `sendOut` are `idle`, `special` is `physical`, and `status` is `special` |
| `moveAnimations` | a clip for one move, by Showdown's id for it: `"skyuppercut": { "clip": "SkyUppercut", "impactFrame": 24 }`. Also for moves Stadium 2 lacks and for the mod's own, with or without an entry in `effects.json` |
| `attachPoints` | the bones where effects start and land: `center` and `head` are required; `mouth`, `rightHand`, `leftHand`, `feet` (a list), `tail`, `body`, `headTop` |
| `cry`, `sounds` | see [Cry and sounds](#cry-and-sounds) |
| `modelEffects` | `showDuring` / `hideDuring`: a `mesh`, a `clip` and optional `frames` |
| `cameraDistance` | 1 is as far away as for the basis (0.2 to 2.5). The cameras aim at the middle of the model by themselves |
| `portrait` | the small picture: `zoom`, `shift` (x, y, z, in the model's units), `turn` (degrees) |
| `stances`, `stance` | other ways to hold itself, by name, and the one to use. A stance can replace `animations`, `moveAnimations`, `hover`, `cameraDistance` and `portrait` |

An animation is `{ "clip": "Swing", "impactFrame": 27 }`. On `impactFrame` the attack lands. `faint` has a `thudFrame`
instead, when the body meets the ground. `sendOut` and `faint` can have a `cryFrame`, when the cry starts; left out, it comes
after as long as the basis's. Frames are counted 30 to a second.

A move without a clip of its own plays `physical`, `special` or `status`, whichever it is; one of the mod's own moves first
looks for the clip of its `base`. An id in `moveAnimations` that the mod's generation has no move for does nothing, and is
named in the log.

`PORT_MOD_STANCE=<name>` picks a stance for every mod that has it. The octopus and the king cobra have `float`, the hawk
has `perch`.

### Cry and sounds

```json
"cry": { "file": "sounds/cry.wav", "faint": "sounds/cry_faint.wav", "volume": 1 },
"sounds": [
  { "clip": "Gallop", "frame": 4, "file": "sounds/hooves.wav", "volume": 0.8 }
]
```

`cry` is heard when the Pokémon is sent out, when it uses Growl or Roar, and, a little quieter, when it faints. `faint` is
another recording for that last one. Without a `cry`, the Pokémon has its basis's.

Each entry of `sounds` belongs to a clip: whenever a battle plays that clip, the sound starts at `frame` (0 if left out) and plays
to its end, also when the clip is over by then. A clip can have several. In a clip that repeats, such as `idle`, it comes again each
time around.

The files are `.wav`, in the mod's folder, at most 20 seconds long. Stereo is mixed to mono. `volume` is from 0 to 4; at 1 the file
is played as loud as it is. The Voices slider on the launcher's Sound page changes them, as it does the game's cries. A file that
is missing or cannot be read is left out, with a line in the log; the Pokémon still works.

### moves

A move is always another move with changes, and can take the effects of others. It has no code of its own.

```json
"fairypound": {
  "base": "pound", "name": "FAIRY POUND", "type": "Fairy",
  "description": "20% chance to flinch. Power doubles if the foe is switching out.",
  "effectsFrom": ["pursuit"],
  "secondary": [{ "effect": "flinch", "chance": 20 }]
}
```

`description` is what the move panels say about the move, in battle and on the rental screens: at most three lines of 27
letters, which the game breaks at the spaces itself. Without one it is
Showdown's short description of the base move. To give a move of Showdown's that Stadium 2 lacks a text of your own, write an
entry for it with itself as the base: `"bugbite": { "base": "bugbite", "name": "BUG BITE", "description": "..." }`.

Other keys: `category`, `power`, `accuracy`, `pp`. If two moves in `effectsFrom` change the same thing, the simulator
stops with an error that names it.

### announcer

What the announcer says, in a species' `sendOut` or in a move:

```json
"announcer": { "sendOut": { "text": { "en": "Oh, it's Armadillo!" }, "say": { "en": "Oh, it's Arma-dill-oh!" } } }
"announcer": { "text": { "en": "Fairy Pound!" }, "sound": { "en": "sounds/fairy_pound.wav" } }
```

| Key | Meaning |
|---|---|
| `text` | what is said, also the subtitle. `en` is required and stands in for languages that are missing |
| `say` | the same, spelled so that a speech engine says it right |
| `sound` | a recording (.wav) in the mod's folder |

Languages are `en`, `es`, `jp`, `pt`, `de`, `ko`, `fr` and `it`. Without a `sound`, the player's **Announcer voice** (the
launcher's Sound page) says the text, and makes it when the battle starts. Players who replace the original announcer hear
that voice for every line, so a mod's announcer recording is used there only if they chose a folder of recordings.
A move's line is said in place of the comments on ordinary damage; critical hits and other special moments keep theirs. A Pokémon or move without an entry is not named.

## The model

A binary glTF (.glb), Y up, looking along +Z, standing on Y = 0. Read are: triangle meshes, one skin (four weights a
vertex), clips that move and turn bones, one base color texture for each material. Normal and roughness maps are ignored.
Textures have sides that are powers of two; larger ones are halved to 1024. Clips
blend into each other over 6 frames.

**Aim for fewer than 6,000 triangles.** This is advice, not a limit: the loader takes denser models and the engine can draw
them. A low poly look suits the game, and it costs less on slower computers. Put fine detail
such as fur, scales and scutes in the texture. Triangles count all meshes in the .glb, hidden ones too.

## A move's own effects

`effects.json`, beside `mod.json`, says what a move looks like. Parts of the game's own effects can be mixed, recolored, resized,
turned and delayed, and joined by your own models. Hippikon-stable's Effects page writes this file. A mod that borrows effects
holds only their names: they come from the player's ROM. Make sure you have the rights to use all assets in mods you intend to
distribute.

```json
{ "format": 1, "moves": {
  "dazzlinggleam": { "animation": {
    "from": "leer",
    "startup": { "sound": "psybeam", "effects": [
      { "id": "eyes", "from": "leer", "color": "#FF78D2", "rotate": { "4": 45, "6": 45 } },
      { "from": "psybeam", "layers": [1], "color": "#FF46BE", "delay": 45, "at": { "effect": "eyes", "part": 4 } }
    ] },
    "impact": { "sound": "psybeam", "camera": "psybeam", "effects": [
      { "from": "psybeam", "layers": [1, 2, 3, 5], "color": "#FF78D2" },
      { "model": "effects/sparks.glb", "scale": 2 }
    ] }
  } }
} }
```

The key is the move's id: one of the mod's `moves`, any move of Showdown, or a move of Stadium 2. A move that Stadium 2 doesn't
have gets its effects whoever uses it. One that it has changes only for the mod's own Pokémon. When two mods have effects for the
same move, those of the user's own mod are played.

| Key | Meaning |
|---|---|
| `from` | required: the Stadium 2 move that everything left out below is taken from |
| `motion` | the move whose movement the user does (a dash, a spin), and how the target shines |
| `startup`, `impact`, `charge` | what is seen at the user, at the target, and in the first turn of a move like Solar Beam |
| `sound`, `camera` | inside a phase: the move whose sound and camera are used |
| `effects` | inside a phase: a list, all played together. An empty list plays nothing |

An entry of `effects` has `from` (a move of Stadium 2) or `model` (a .glb in the mod's folder), and:

| Key | Meaning |
|---|---|
| `layers` | only these parts of the borrowed effect, counted from 1 |
| `phase` | the phase to borrow from, if it isn't the one the entry is in |
| `delay` | starts so many frames later (0 to 1000, 30 to a second) |
| `color` | `#RRGGBB`. Black stays black, white stays white, what is between takes the color. Colors inside a texture stay |
| `scale` | 0.01 to 1000. A borrowed effect is drawn larger, where it is |
| `rotate` | turns parts of a borrowed effect's models, in degrees |
| `place` | with `model`: one of the names of `attachPoints`, such as `mouth`. The effect begins there and stays. Without it: where the Pokémon stands |
| `id`, `at` | a beam can start at a part of another effect, named by its `id` |

`model` can also be an effect of another game that Hippikon-stable recorded, such as one from your own Pokémon Colosseum. `scale` is
then how many of the game's units a meter has (45 fits Stadium 2), and the recording is played so that its attack strikes when the
phase begins. Keep mods with such recordings to yourself.

Your own model is turned as the Pokémon is and plays its first clip once; without a clip it stays for 30 frames. Materials can
be see-through (`BLEND`), cut out (`MASK`) and unlit. Glowing (additive) blending is not possible.

A mistake never stops a battle. An entry that can't be used is left out, with a `[mods]` line in the log, and the rest plays. A move
whose `from` is wrong, or a file that can't be read, leaves the move as it was: a move without effects plays Pound's. One move can
borrow from at most 15 different effect files of the game; each of the game's moves has up to 3.
`PORT_TRACE_MOVE_EFFECTS=1` logs each phase as it plays.

## Looking at the game's move effects

`tools/effect_models` saves the models and particles of a move's effect from your own ROM as `.glb` files for Blender, to
learn from their size and timing. They are the game's: keep mods made from them to yourself.

## Not there yet

- Of the effects on a model, only showing and hiding a mesh is drawn; particles, scrolling and flipbook textures are not.
- A stance is chosen for the whole game, not for each Pokémon, and there is no menu for mods.

## The test animals

`mods/realistic-*` were modeled by the scripts in `tools/animal_models`, with nothing taken from other models, photos or
the game. They are under the repository's license.

| Animal | Triangles | What it tests |
|---|---|---|
| Southern three-banded armadillo | 5,558 | rigid plates, rolling up (a mesh swapped for another) |
| Chimpanzee | 5,678 | knuckle walking to standing upright, hands |
| Hercules beetle | 5,554 | six legs in tripods, shells that never bend, taking off |
| Common octopus | 5,740 | eight chains of eight bones, floating, jet swimming |
| King cobra | 5,548 | one long spine, floating |
| Red-tailed hawk | 5,790 | a joint for every flight feather, folding wings |

To build one again: `python3 tools/animal_models/hawk.py mods/realistic-hawk/hawk.glb` (needs numpy, scipy, scikit-image,
Pillow and Blender's `bpy`). `preview.py` draws frames of a clip.
