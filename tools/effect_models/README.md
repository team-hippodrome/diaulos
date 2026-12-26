# Move effects in Blender

Saves the models and particles of Pokémon Stadium 2's move effects as `.glb` files, so that a mod's own effect can start
from them in Blender. They come from your own ROM (US version); this repository holds none of them.

> **Make sure you have the rights to use all assets in mods you intend to distribute.**
> What this tool saves is the game's. Use it to learn, for size and timing, and for mods you keep to yourself.

## Saving a move's effect

You need [Node.js](https://nodejs.org) 18 or later.

```
node tools/effect_models/effect_export.js stadium2.z64 ancientpower pieces
node tools/effect_models/effect_export.js stadium2.z64 all effects
node tools/effect_models/effect_export.js stadium2.z64
```

The first saves one move, the second every move in a folder of its own, and the third lists what each move has. A file is
named after the move, the phase and the layer: `ancientpower-startup-2.glb` is the second layer of Ancient Power's startup.
The phases are `startup` on the user, `impact` on the target, and `charge`, the first turn of Solar Beam, Dig, Fly, Razor
Wind and Sky Attack. Flashes, tints and changes of light hold no model and are left out.

In Blender: File > Import > glTF 2.0. Set the scene to 30 frames a second first.

- **Sizes** are the game's own units: a Pokémon is 40 to 100 tall. Blender shows them as meters, so zoom out.
- **Movement** is one action. Each part that moves is an object with keyframes. The parts of the game's skeleton are named
  `part 4` and so on.
- **Colors** are worked into the textures the way the game mixes them, at the particle's most visible moment.

What a file does not hold: scrolling or changing textures (the first picture is saved), shine that moves with the camera
(saved from one side), parts that turn to the camera (saved from the front, and named so), where and how often the game
places a flat particle, and effects that the game's own code draws, such as Psybeam's beam.

## An example: Draco Meteor

`draco_meteor.py` builds a new effect from two of Ancient Power's pieces, the rocks and the fire: six burning meteors that
fall on the target, 2,352 triangles.

```
node tools/effect_models/effect_export.js stadium2.z64 ancientpower pieces
blender -b -P tools/effect_models/draco_meteor.py -- pieces/ancientpower-startup-2.glb draco-meteor.glb
```

Diaulos does not play a mod's own effect model yet. The script shows how such a file can be made: the middle is the ground
under the Pokémon, the front (-Y) faces the opponent, a part is hidden by shrinking it to nothing, and all of it is one
action of 68 frames.

## The files

- `effect_export.js`: the command
- `engine.js`: reads the ROM's effect scripts, models, curves and particles, and plays them
- `export.js`: writes a layer as `.glb`
- `moves.txt`: the moves' names, in the game's order
