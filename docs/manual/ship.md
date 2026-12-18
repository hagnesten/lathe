# Shipping

`lathe ship` turns a scene, its game code and its action file into a folder that runs on its own: no Lathe checkout, no clang, no SDK. The code is in `src/ship`, `src/program/shipping` and `src/program/running`. The game runs through `src/play`, the same play code the editor's Play uses, so a shipped game behaves exactly as it did in the editor.

![Ember shipped with lathe ship, drawn by the bundle's own program at tick 400](../media/shipped.png)

```
lathe ship --project samples/ember/project/ember.project [--out folder]
lathe ship Ember --scene ember.scene --module samples/ember/module --actions samples/ember/live/ember.actions [--out folder] [--window 1920x1080]
```

With a project ([workshop.md](workshop.md#projects)) the name, scene, module, action file and window come from the project file, and any option given replaces its part. In the editor, the Ship button and the `game_ship` action (also an MCP tool) do the same for the open project, shipping the scene as it is in the editor, saved or not; `out=folder` picks the folder. Shipping is not a step of the scene, so undo does not see it.

## What it does

1. Checks the name (a plain file name), the scene file, the module folder and the action file.
2. Builds the module with optimization and without debug information. Its objects go to `build/modules/<name>-ship`.
3. Copies into the bundle folder (`build/ship/<name>` unless `--out` says otherwise): the module as `game.dll`, the scene, the action file and this program as `<name>.exe`.
4. Writes `<name>.game`, the game file below.
5. Opens the bundle as a player would and runs it for 60 ticks. If that fails, the ship fails. The world hash at the end is printed.

## The game file

```
lathe game 1
name "Ember"
scene "ember.scene"
module "game.dll"
actions "ember.actions"
window 1920 1080
```

Every file it names sits beside it. A name with a folder in it is refused, so a game can never reach outside its own folder. `scene` and `module` are required. `actions` is optional. `window` is the starting size, 64 to 16384 on each side, 1280 by 720 when left out.

## Running a shipped game

A Lathe program that finds a `.game` file with its own name beside it is that game. `Ember.exe` with no arguments opens a window of the game's size and runs it at 60 ticks a second. The keyboard and gamepads go through the action file, F11 switches full screen, and closing the window quits.

| Command | Does |
| --- | --- |
| `Ember.exe` | Plays the game in a window |
| `Ember.exe --check 60` | Runs 60 ticks without a window and prints the tick and the world hash |
| `Ember.exe --check 400 --shot ember.png [--reference]` | Runs 400 ticks, then draws one frame at the game's window size into a PNG; the picture above was taken this way |
| `lathe --run Ember.game [--check N]` | The same from any Lathe program |

The player loads the module in place, without the copy the editor makes for live code. It registers the module's types, reads the scene, and starts the play world from it as the editor's Play does.

## Tests

`ship_manifests_read_back`, `ship_manifests_refuse_mistakes`, `ship_bundles_run_on_their_own` (builds a small module, ships it, plays the bundle in the test and through the bundle's own program, and checks the entity moved and the hash matches), `ship_refuses_what_it_cannot_ship`, `project_ships_from_the_editor` (the Ship button and `game_ship` with and without a project, an out folder, and the shipped scene matching the editor's).