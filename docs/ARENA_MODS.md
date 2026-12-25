# Arena mods

An arena mod is a battle stage from outside the game: a folder with an `arena.json` and a model in one `.glb` file. It is
data only and holds no code. The format is a first version and may still change.

**Make sure you have the rights to use all assets in mods you intend to distribute.**

## Trying one

Copy the folder (for example `mods/reflective-water`) into the `mods` folder of Diaulos's data folder.
`PORT_MODS=<folder>` loads one from elsewhere, several with `;` between them.

An arena is used by the [custom cups](CUP_MODS.md) that name it: `"arena": "reflective-water"` in the `cup.json`. An installed
arena changes nothing else, so the game's own modes keep their stages. While making one, `PORT_ARENA=<id>` puts it in every
battle, and `PORT_ARENA=0` turns all arenas off. The file is read again when a battle starts, so a change
shows in the next battle. When a file cannot be used, the log says why (`[arena] ...`) and the game's own stage is shown.

## arena.json

Only `format`, `id` and `model` are required.

| Key | Meaning |
| --- | --- |
| `format` | `1` |
| `id`, `name`, `version` | the mod's own; `id` is what `PORT_ARENA` takes |
| `model.file`, `model.scale` | the `.glb`, inside the mod's folder, and the game's units per unit of the model |
| `sky.node` | the model's node that holds the sky (below) |
| `water` | a water surface without an end (below) |
| `lights.key`, `.fill`, `.ambient` | the colours that light the Pokémon, each `[red, green, blue]` from 0 to 255. The light's direction follows the camera, as in the game's own stages |
| `backdrop` | the colour behind everything; black if left out |
| `positions.singles.near`, `.far` | where 1P's Pokémon and its opponent stand, `[[x, y, z]]`. The game's own places are -150 and 150 on x. The largest Pokémon stand farther apart, by as much as in the game |
| `cameras.fixed` | the arena's fixed camera: `eye`, `at` and `fov` (degrees). The other cameras are shared by all arenas |
| `cameras.skipIntros` | which of the six camera flights (0 to 5) at the start of a battle do not suit the arena |

Double and triple battles and music are not read yet.

The Pokémon stand on y = 0. Seen from the fixed camera, x goes to the right and y up. A Pokémon is some 50 to 150
units tall, and nothing farther than 6400 units from the camera is drawn.

### The model

The arena's meshes are drawn in their own colours, texture times vertex colour, without the battle's lights: bake light and
shadow into them. Textures are up to 1024 x 1024, with sides that are powers of two. Animation is not played.

### The sky

The meshes under `sky.node` are drawn first and stay around the camera, however far it moves. Only their direction counts,
not their distance. Split a large sky into pieces with a texture of 512 x 512 each: only the pieces in view are drawn,
and textures of that size are read the fastest.

### Water

| Key | Meaning |
| --- | --- |
| `height` | the surface's y. A little above 0, and the Pokémon wade in it |
| `color` | the water's own colour |
| `reflection` | 0 to 1: how much of the mirror image shows looking straight down. Toward the horizon it is always all of it |
| `ripples` | 0 to 1: how strong the ripples are |

The water mirrors the sky, the arena, the Pokémon and the effects of their moves. It does so by drawing the scene twice,
so such an arena costs more to draw. The arena's own meshes should not reach below the surface, because the part below it
would show above the water in the mirror image.
