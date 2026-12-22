# Shipping

`lathe ship` turns a scene, its game code and its action file into a folder that runs on its own: no Lathe checkout, no clang, no SDK. The code is in `src/ship`, `src/program/shipping` and `src/program/running`. The game runs through `src/play`, the same play code the editor's Play uses, so a shipped game behaves exactly as it did in the editor.

```
lathe ship --project games/Kite/project/Kite.project [--out folder]
lathe ship Kite --scene Kite.scene --module games/Kite/module --actions Kite.actions [--out folder] [--window 1920x1080]
```

With a project ([workshop.md](editor.md#projects)) the name, scene, module, action file and window come from the project file, and any option given replaces its part. In the editor, the Ship button and the `game_ship` action (also an MCP tool) do the same for the open project, shipping the scene as it is in the editor, saved or not; `out=folder` picks the folder. Shipping is not a step of the scene, so undo does not see it.

The folder gets every file the scene names that Lathe reads as an asset, at the same path under the game's folder: models with the files they need (a `.gltf`'s buffers, an `.obj`'s `.mtl` files and maps, the pictures an `.fbx` does not embed), and the pictures, sounds and fonts any field names, like a sprite's or tile map's picture. A model the scene names that is missing stops the ship; any other missing file is left out, as the editor shows nothing for it. Files only game code names are not found this way.

## The Ship view

![The Ship view after a ship: the game's parts, the folder, the check and every file with its size](../media/ship-view.png)

The Ship view (`src/workshop/views/ship`), a tab beside the scene in the 2D workspace, shows what a ship takes from the project: the game's name, the target (Windows x64), the window size, and the scene, code and action file, with long paths cut at the front so their ends show. The Folder field picks where it goes; left empty it is `build/ship/<name>` beside Lathe. Its Ship button, and the bar's, run `game_ship` and show the view.

After a ship it reports how long it took, the world hash after the 60 checking ticks, the folder, and every file written with its size and the total. A ship that fails shows why, with the build's problems by file, line and column. The picture above is `lathe --editor --project <samples>/glean/project/glean.project --view ship --ship --shot docs/media/ship-view.png --size 1920x1080 --reference`; `--ship` ships before a shot.

## What it does

1. Checks the name (a plain file name), the scene file, the module folder and the action file.
2. Builds the module with optimization and without debug information. Its objects go to `build/modules/<name>-ship`.
3. Copies into the bundle folder (`build/ship/<name>` unless `--out` says otherwise): the module as `game.dll`, the scene, the action file and this program as `<name>.exe`, marked as a windowed program so no console opens beside the game (`os::subsystem_set`); run from a terminal it still prints there. On Linux the module is `game.so` and the player is this program as `<name>`, with no suffix and its run permission kept.
4. Writes `<name>.game`, the game file below.
5. Opens the bundle as a player would and runs it for 60 ticks. If that fails, the ship fails. The world hash at the end is printed.

## The game file

```
lathe game 1
name "Kite"
scene "Kite.scene"
module "game.dll"
actions "Kite.actions"
window 1920 1080
```

Every file it names sits beside it. A name with a folder in it is refused, so a game can never reach outside its own folder. `scene` and `module` are required. `actions` is optional, and so is `style`, the interface's style sheet ([interface.md](interface.md#styles)); shipping copies the sheet beside the game and the fonts it names at their places in the game's folder, and refuses a sheet that does not read or a font outside the folder. `strings` and `language` are the string tables, copied to a `strings` folder beside the game (a table that does not read stops the ship), and the language the game starts in ([interface.md](interface.md#languages)). `window` is the starting size, 64 to 16384 on each side, 1280 by 720 when left out. `simulation`, `system` and `network` lines hold the project's [tick settings](simulation.md#tick-rate) and [network settings](networking.md#network-settings) when they are not the ones a new project starts with.

## A server on its own

`lathe ship --project <file> --server`, `game_ship server=true` and the Ship view's Ship Server button make a folder for the machine that runs the game's server, `build/ship/<name>-server` unless told otherwise. It holds the same code and scene, but not the pictures, sounds, fonts, style sheet, string tables or mixer file, apart from the [levels](networking.md#levels-a-player-does-not-have), which it has to send whole, and its program is one for a terminal. Its `.game` file has a line with the word `server`, which makes the program serve without being asked with `--serve`; the [other options](#running-a-shipped-game) are the same.

## Running a shipped game

A Lathe program that finds a `.game` file with its own name beside it is that game. `Kite.exe` with no arguments opens a window of the game's size and runs it at the project's tick rate ([simulation.md](simulation.md#tick-rate)). The keyboard and gamepads go through the action file, F11 switches full screen, and closing the window quits.

| Command | Does |
| --- | --- |
| `Kite.exe` | Plays the game in a window |
| `Kite.exe --check 60` | Runs 60 ticks without a window and prints the tick and the world hash |
| `Kite.exe --check 400 --shot kite.png [--reference]` | Runs 400 ticks, then draws one frame at the game's window size into a PNG |
| `Kite.exe --host [--port n] [--public] [--password word] [--level name]` | Opens the window and hosts at once, on `127.0.0.1` unless `--public` is given |
| `Kite.exe --join <address> [--password word]` | Opens the window and joins that server; `--watch` in place of `--join` only watches. `--meter` with this or `--host` shows the [connection meter](networking.md#the-connection-meter) |
| `Kite.exe --serve [--port n] [--public] [--clients n] [--password word] [--host-password word] [--level name] [--feed port] [--record file] [--ticks n]` | Runs a dedicated server with no window, as [`lathe serve`](networking.md#servers) does |
| `lathe --run Kite.game [--check N]` | The same from any Lathe program |

The player loads the module in place, without the copy the editor makes for live code. It registers the module's types, reads the scene, and starts the play world from it as the editor's Play does.