# Playing

`src/play` runs a game: the editor's Play, the play tools over MCP and every shipped game use the same code, so a game behaves the same in all three.

## The play world

`play_start ( state, authored, modules )` writes the authored world to its binary form, reads it into a new play world, registers the modules and the engine's own systems, and builds the schedule. Each `play_tick ( state, devices )`:

1. Samples the game's action file from the devices, if there is one, and applies held actions ([workshop.md](workshop.md#play-tools)).
2. Writes the result to the `input` resource, runs the input phase, then the tick phases.
3. Records the tick's input, and a snapshot of the world every 30 ticks, so the game can be rewound ([workshop.md](workshop.md#rewind)). A shipped game sets `remembering` off and keeps none.

`play_draw` sets the `view` resource to the box it draws into and runs the frame and draw phases, with module drawing and the engine's shapes going to the canvas.

## Shapes and cameras

![The editor's game view drawing a scene of three shapes with no game code](../media/shapes.png)

The engine draws scene entities itself, so a scene made in the editor shows in the game with no game code. Two built-in components, saved in scenes and editable in the inspector, drive it:

| Component | Fields |
| --- | --- |
| `shape_2d` | `kind`: 0 a box, 1 a circle; `color`: red, green, blue and alpha. The default is a white box |
| `camera_2d` | `height`: how many units of the world the view shows top to bottom, 10 by default |

The engine system `lathe_draw_shapes` runs first in the draw phase, so game code draws over it. It places every entity with a `shape_2d` by its world transform: its position, `rotation_2d` and `scale` combined with its parents', so a child turns and grows with its parent. The size is the scale in units, one by default. Shapes are drawn from the deepest `position` z to the nearest, and by stable id where the depth is the same.

The view is centered on the `camera_2d` entity with the smallest stable id, and fits its `height` to the view's height; with no camera, the origin is the middle and ten units fill the height. Game code sees both as `lathe::shape_2d` and `lathe::camera_2d` ([sdk.md](sdk.md)).

The editor's scene view fills each shape in its color under the entity's outline ([workshop.md](workshop.md#the-scene-view)). The picture above is `lathe --editor --shot docs/media/shapes.png --size 1920x1080 --reference --view game`.

## Tests

`drawing_places_shapes_in_the_view`, `drawing_types_match_the_sdk`, `playing_runs_through_actions`, `playing_holds_actions_like_a_player`, `playing_rewinds_and_plays_on`, `ship_bundles_run_on_their_own`.