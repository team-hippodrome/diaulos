# Select screens for cups

> **Make sure you have the rights to use all assets in mods you intend to distribute.**

Status: a first draft, on the `modding-development` branch. The keys can still change.

A select screen holds several [custom cups](CUP_MODS.md): a picture with a place for each, as the map of the Gym Leader Castle has
its Gyms. The picture is your own or one of Stadium 2's, and you say which place each direction leads to.
[`mods/world-tour`](../mods/world-tour/README.md) is a complete example: nine cups on a map of the world.

## The folder

```
my-tour/
  cup-select.json
  world.png
  cups/
    kanto/cup.json
    johto/cup.json
```

It goes in `mods` inside Diaulos's data folder, or is named in `PORT_MODS`, like a cup. The cups it brings are in its own `cups`
folder, so a player installs one folder. It can also show cups from other folders in `mods`.

In the Custom Cups menu the select screen is one entry, above the cups. The cups on it are not in the list a second time. One that cannot be
shown is gray there, with the reason below it, and its cups are in the list.

## cup-select.json

```json
{
  "format": 1, "type": "cup-select", "id": "my-tour", "name": "MY TOUR", "version": "1.0.0",
  "description": "Two lines at most.",
  "screens": [
    {
      "id": "world", "title": "CHOOSE A REGION", "picture": "world.png", "shape": "16:9",
      "places": [
        { "id": "kanto", "x": 1223, "y": 388, "cup": "kanto-cup", "next": { "left": "johto", "right": "castle/violet" } },
        { "id": "johto", "x": 1143, "y": 409, "cup": "johto-cup", "next": { "right": "kanto" } }
      ]
    },
    {
      "id": "castle", "gamePicture": "johto-castle",
      "places": [ { "id": "violet", "x": 300, "y": 200, "cup": "violet-cup" } ]
    }
  ]
}
```

### A screen

The first screen in the list is the one that opens. Each needs an `id`, `places`, and one of the two pictures.

| Key | Meaning |
|---|---|
| `title` | shown at the top. Left out, the `name` of the whole |
| `picture` | a .png or .jpg in the folder, of at most 8192 x 8192. It is scaled to fill `shape` |
| `shape` | `"16:9"` or `"4:3"`. Left out, the one nearer to the picture's own. A picture of another shape is stretched |
| `gamePicture` | instead of `picture`, one of the game's: `johto-castle`, `kanto-castle`, `elite-four` or `stadium` |
| `places` | at least one. The cursor starts on the first |

A 16:9 picture fills a widescreen window, and has bars above and below it in a 4:3 one. A 4:3 picture, as all of the game's are, has bars at
the sides in widescreen. 1920 x 1080 or 1440 x 1080 is enough: a larger picture is scaled down to 1440 lines. Keep what matters away from the
top edge, where the title is, and the bottom quarter, where the cup at the cursor is described. (That moves up when the cursor is there.)

### A place

| Key | Meaning |
|---|---|
| `id` | its name in `next` |
| `x`, `y` | its middle, in pixels of your picture's file, as an image editor shows them. On one of the game's, in 640 x 480 |
| `cup` | the `id` of the cup that A opens |
| `screen` | instead of `cup`, the `id` of the screen that A opens. B goes back |
| `name` | shown at the cursor. Left out, the cup's name |
| `text` | shown below it, two lines at most. Left out, the cup's description |
| `next` | where the directions lead |

A place is red, gold once its cup is won, and gray when the cup cannot be played. One that opens a screen is blue.

### The navigation graph

`next` has any of `up`, `down`, `left` and `right`. Each is the `id` of a place on the same screen, or `"screen/place"` for one on another
screen, which the game then fades to. A direction that is left out does nothing. Links go one way: if Kanto leads left to Johto, Johto
has to lead right to Kanto by itself.

A place without `next` goes to the nearest place in each direction, which is enough for a simple map. `"next": {}` leads nowhere.

The log (`[cups]`) names places that nothing leads to.

## Not there yet

- Cups that open only once others are won. Every cup on a screen can be played from the start.
- Markers, a cursor or music of your own.
