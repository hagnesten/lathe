# Shipping

`lathe ship` turns a scene, its game code and its action file into a folder that runs on its own: no Lathe checkout, no clang, no SDK. The code is in `src/ship`, `src/program/shipping` and `src/program/running`. The game runs through `src/play`, the same play code the editor's Play uses, so a shipped game behaves exactly as it did in the editor.

```
lathe ship --project games/Kite/project/Kite.lathe [--out folder] [--since folder]
lathe ship Kite --scene Kite.scene --module games/Kite/module --actions Kite.actions [--out folder] [--since folder] [--window 1920x1080]
```

With a project ([workshop.md](editor.md#projects)) the name, scene, module, action file and window come from the project file, and any option given replaces its part. In the editor, the Ship button and the `game_ship` action (also an MCP tool) do the same for the open project, shipping the scene as it is in the editor, saved or not; `out=folder` picks the folder. Shipping is not a step of the scene, so undo does not see it.

The shipped program is a copy of Lathe itself, so ship with the Full build, whose engine is fully optimized: `msbuild lathe.vcxproj /p:Configuration=Full /p:Platform=x64`, or `make CONFIG=full` on Linux. The Release and Quick builds of Lathe optimize only part of the engine. A game shipped from one of them gets the engine in `build/full` when that build is there and no source file changed between it and the running one. Otherwise it gets the lighter engine at hand, and `lathe ship`, the action's message and the Ship view say so.

Every file of the project's folder that the game uses goes into its [pack](#packs), at its path in the project. That is every file the scene names, every file the code in the module folder names between quotes, "coin" standing for `sounds/coin.wav` ([play.md](play.md#sound-files)), and whatever those files use in turn: models, materials with the ones they are made from, their layers, their code and their pictures ([packed](materials.md#packed-pictures) as well, unless the project keeps them plain), and the pictures, sounds and fonts any field names, like a sprite's or tile map's picture. A model is packed ready to use, under its own name: its [import settings](importing.md#import-settings) applied, and its buffers, materials and pictures inside it, so the `.bin`, `.mtl` and picture files beside it stay behind unless something else uses them. State machines, ragdolls, and the `.body` file beside a model with the models it borrows clips from go too. Every sound, sound set, score and sound bank in the folder goes in, named or not. What uses what is the list the `content_uses` action gives ([editor.md](editor.md)). A character brings all that animates it: its state machine and the machines that one is made from, its ragdoll, rig, rove and stances files, and beside its model the `.body`, `.motions` and `.flesh` files and the models it borrows clips from. The `.baked` file of a scene's [baked light](play.md#baked-light) goes too. A model the scene needs that is missing stops the ship; any other missing file is left out, as the editor shows nothing for it. A name that code puts together while it runs is not found this way; naming the file whole somewhere in the module takes it along.

## The Ship view

![The Ship view after a ship: what the project starts with, the folder, the check and every file with its size, the game's code inside Harbor.exe](../media/ship-view.png)

The Ship view (`src/workshop/views/ship`), a tab beside the scene in the 2D workspace, shows what a ship takes from the project: the game's name, the target (Windows x64), the window size, and the scene, code and action file, named from the game's folder, with the whole path as a tip. The Folder field picks where it goes; left empty it is `build/ship/<name>` beside Lathe. Patch for takes the folder of an earlier ship, for a [patch](#patches) on top of it. [Parts](#parts) lists the folders that ship in packs of their own. All have a Browse button; Linux has no folder dialog, so there the path is typed. Its Ship button, and the bar's, run `game_ship` and show the view.

After a ship it reports how long it took, the world hash after the 60 checking ticks, the folder, and every file written with its size and the total. A ship that fails shows why, with the build's problems by file, line and column.
### What a ship holds, and what changed

Every ship made for a project leaves a record of its sizes in the game's folder, in `.lathe/ships`, which stays out of version control; the newest 64 are kept. The groups under the report, which a click on their bars folds away, show how long each step took and what every file takes, largest first, with a bar for each to compare them by: the files of the folder, and the files in the packs as they are packed, blocks they share with others counted for each. Pick another ship to compare with, and it shows only what changed, largest change first; the one before of the same kind, game or server, is picked at first. Search narrows it, and a double click on a packed file shows it in the Content view.

![The Ship view comparing two ships: how long each step took and the files that changed](../media/ship-changes.png)

| Command | Does |
| --- | --- |
| `ship_history` | Lists the ships, newest first, with their dates, times and sizes |
| `ship_history ship=1` | The steps and files of the newest |
| `ship_history ship=1 against=2` | What changed from the one before |

## What it does

1. Checks the name (a plain file name), the scene file, the module folder and the action file.
2. Builds the module with optimization across all its files and without debug information. Functions and tables that nothing uses are left out. Its objects go to `build/modules/<name>-ship`. The module's [importers](scripting.md#importers) then read their files for the pack, and the project's checks run if one of them stops a ship.
3. Copies into the bundle folder (`build/ship/<name>` unless `--out` says otherwise): the scene, the action file and this program as `<name>.exe`, marked as a windowed program so no console opens beside the game (`os::subsystem_set`); run from a terminal it still prints there. On Linux the program is `<name>`, with no suffix and its run permission kept. The module goes [into the program](#code-inside-the-program).
4. Writes the pack, `<name>.billet`, and one for each [part](#parts).
5. Writes `<name>.game`, the game file below.
6. Opens the bundle as a player would and runs it for 60 ticks. If that fails, the ship fails. The world hash at the end is printed.

### Code inside the program

A shipped game's code is part of its program, so there is no library beside it to lose or mix up with another version. The code is in `src/ship/inlaying`.

- On Windows the module's sections are added to the program's own, with their addresses moved to where they now lie, and the program exports the module's entry.
- On Linux the module follows the program in the same file, and the loader reads it from there (`src/os/process/inside`).

Some code cannot be joined on Windows: a module that uses [other libraries](scripting.md), has `thread_local` variables, or has an unwind table. It then ships as `game.dll` beside the program and runs the same, and `lathe ship` prints the reason. Shipping again to the same folder removes the `game.dll` of an older ship once the code is in the program.

## Packs

A billet is one file that holds many. Loaders ask it by the path the file has in the project, and a file that is not in it is read from the disk. Music is read from it a block at a time (`content::ranging_open`), never whole. The code is in `src/content/packs`.

- Files are cut into blocks of 64 to 512 KB where their own bytes say, so an insertion moves no cuts but those around it. The same block is stored once, whatever files hold it.
- Blocks are packed on all cores with the engine's own codec (`src/stock/codecs/pressing`): repeats of earlier bytes, with the last three distances remembered, then rANS entropy coding. A block that does not shrink is stored as it is.
- Every block is checked against its 128-bit hash when it is read. A damaged block fails to load; it never gives wrong bytes. The hash finds damage, not tampering: billets are not signed.
- The same files give the same bytes, in whatever order they were found.
- Upper and lower case letters in a path are the same.

### Small pictures

Pictures up to 256 pixels wide and high are also stored already decoded, side by side on pages of 1285 by 1285, in the `packed` folder of the pack. The game takes them from there and does not open their files. A page is found by the hash of the picture's file, so a picture that a patch or extra content replaces is never shown from an old page.

The files themselves stay in the pack. Pictures that only materials and models use are left off, since those have [packed copies](materials.md#packed-pictures) of their own. Drawings (`.svg`), pictures named with a part such as `hero.png#frames=hero.json`, and the pictures of [parts](#parts) are read from their own files. A project with `picture_pages` off ships no pages, and neither does a server.

### Patches

`--since` names the folder of an earlier ship (in the editor, the Patch for field or `game_ship since=folder`). The new folder gets that ship's packs and one more, `<name>.1.billet`, `<name>.2.billet` and so on, holding the blocks the earlier packs lack and the names of files that are gone. Players who have the earlier version need only the new pack, the scene, the `.game` file and the program. A patch opens only on the version it was made for. A ship without `--since` starts over with one pack and removes older patches from its folder.

### Parts

A game can ship in pieces: the levels of a second chapter, a language's voices, or 4K pictures, each in a pack of its own that players get later or not at all. A part is a name and a folder of the game. Add one in the Ship view under Parts, with Browse or by typing the folder; the project file keeps it as `part "forest" "levels/forest"`. Parts cannot lie inside one another.

![The Ship view of a game with two parts, and the packs of its last ship with their sizes](../media/ship-parts.png)

- Everything in a part's folder that the engine can read ships, whether or not something uses it, except code. It goes to `parts/<name>.billet` beside the game.
- The game runs without a part. While its pack is missing, its files are missing: `assets.load` answers `asset_state::MISSING` ([scripting.md](scripting.md)).
- A game that is running looks for its parts once a second. When a pack arrives, its files are there from the next frame, and pictures, models and sounds that were missing show up. A pack that is not whole yet is tried again each second.
- With `--since`, a part whose files changed gets a patch of its own, `parts/<name>.1.billet`. One that did not change gets none.
- A part opens only on the version of the game it was made with, or on one patched from it, and uses blocks the game's own pack already has. A file that is the same in two or more parts is stored once, in the game's own pack, so each part works without the others. Until one of those parts is there, the game does not have the file.
- A server's folder has no parts. What it needs from them is in its own pack.

A game can also get its parts from the web by itself. Put the files of the parts folder on any web server, take the folder out of what players download, and set **Parts from** in the Ship view to the address of the folder they are in (host "http://files.example.com/kite" in the project file). The shipped game then knows each pack's size and SHA-256 sum, and its code asks for a part when it is time ([scripting.md](scripting.md)). The pack comes in the background to the parts folder beside the game, or to the game's folder in the player's own settings when that one cannot be written to. A download that breaks off goes on from where it was, also after the game was closed; one that does not match its sum is thrown away. Over `https` nobody on the way can read a pack; over plain `http` they can, but a changed one is never used either way. Redirects are followed, never from `https` to `http`.

![The Ship view with one part and the web folder players get it from](../media/parts-web.png)

The Checks list warns when a file outside a part uses one inside it ([importing.md](importing.md#checks)).

| Command | Does |
| --- | --- |
| `part_list` | Lists the parts with their folders |
| `part_set folder=levels/forest [name=forest] [was=wood]` | Adds a part, or changes the one named by `was` |
| `project_set field=host value="http://files.example.com/kite"` | Says which web folder a shipped game gets its parts from; without a value, none |
| `part_drop name=forest` | Ships its files with the rest of the game again |

### Extra content

Billets in a folder named `extra` beside the game are read after the game's own, in the order of their names. They add files or stand in for the game's.

### Mods

Players can change a shipped game with mods. A mod is one `.billet` file with files laid out like the game's own folder: a file with the path of one of the game's stands in for it, and the others are added. It can hold scenes, patterns, pictures, models, sounds, tables, deeds and minds, but no code, so a mod cannot run a program on the player's PC.

`lathe mod <folder> --title "Snow"` makes one, with `--author`, `--version`, `--about` and `--game "Kite"`, which keeps it out of other games. `--out` names the file; without it the mod lies beside the folder. Whoever makes the mod needs Lathe but not the game's project. In the editor, `mod_make folder=C:/snow title=Snow` does the same for the open project. Instead of the options the folder can hold a file `mod.about`:

```
lathe mod 1
title "Snow"
author "Robin"
version "1.2"
about "Covers every level in snow"
game "Kite"
```

A mod goes into the `mods` folder beside the game or in the player's settings folder (`%APPDATA%\Kite\mods`), and is on from the next start. Mods are read after the game's own packs and extra content, by name; when two change the same file, the later one counts. The order and what is off are kept in `mods.list` in the settings folder.

| Command | Does |
| --- | --- |
| `Kite.exe --mods` | Lists the mods, in their order, and why one is left out |
| `Kite.exe --mod-off snow` or `--mod-on snow` | Turns one off or on, by the name of its file |
| `Kite.exe --mod-last snow` | Moves one to the end, so it counts over the others |
| `Kite.exe --no-mods` | Plays without any this time |

A mod that is damaged or made for another game is left out, and the game's log says so. A mod can still break a game, with a scene that cannot be read for example; the message then names the mods that were on. In an online game every player and the server need the same mods. A ship is always checked without mods.

## The game file

```
lathe game 1
name "Kite"
scene "Kite.scene"
module "Kite.exe"
actions "Kite.actions"
window 1920 1080
```

Every file it names sits beside it. A name with a folder in it is refused, so a game can never reach outside its own folder. `scene` and `module` are required; `module` is the file that holds the game's code, which is the program itself or the library beside it. `actions` is optional, and so is `style`, the interface's style sheet ([interface.md](interface.md#styles)); shipping copies the sheet beside the game, puts the fonts it names into the pack, and refuses a sheet that does not read or a font outside the folder. `strings` and `language` are the string tables, copied to a `strings` folder beside the game (a table that does not read stops the ship), and the language the game starts in ([interface.md](interface.md#languages)). `part "forest" "levels/forest"` names a [part](#parts) that may come later; `host "http://files.example.com/kite"` says where from, and `pack "forest" 0 1234567 "<64 hex digits>"` names a pack of it by number, size and SHA-256 sum. `intro "art/logo.film" hold` is a film shown [before the first scene](film.md#before-the-first-scene). `window` is the starting size, 64 to 16384 on each side, 1280 by 720 when left out. `console "F1"` names the key that opens [the console](#the-console-in-a-shipped-game). `simulation`, `system` and `network` lines hold the project's [tick settings](simulation.md#tick-rate) and [network settings](networking.md#network-settings) when they are not the ones a new project starts with.

## A server on its own

`lathe ship --project <file> --server`, `game_ship server=true` and the Ship view's Ship Server button make a folder for the machine that runs the game's server, `build/ship/<name>-server` unless told otherwise. It holds the same code and scene, but not the pictures, sounds, fonts, style sheet, string tables or mixer file, apart from the [levels](networking.md#levels-a-player-does-not-have), which it has to send whole, and its program is one for a terminal. Its `.game` file has a line with the word `server`, which makes the program serve without being asked with `--serve`; the [other options](#running-a-shipped-game) are the same.

## Running a shipped game

A Lathe program that finds a `.game` file with its own name beside it is that game. `Kite.exe` with no arguments fills the screen and runs at the project's tick rate ([simulation.md](simulation.md#tick-rate)). F11 or Alt+Enter switches between full screen and a window of the game's size, and the game starts the way the player left it. A project that should start in a window says so with Starts in on the Project page of the Settings view, or with `window 1280 720 windowed` in its file. The keyboard and gamepads go through the action file, and closing the window quits.

| Command | Does |
| --- | --- |
| `Kite.exe` | Plays the game |
| `Kite.exe --windowed` or `--full-screen` | Starts it in a window or on the full screen this time |
| `Kite.exe --saves <folder>` | Keeps the player's [saved games](scripting.md#saving-the-game) in that folder instead of the user's own |
| `Kite.exe --photos <folder>` | Keeps the player's [photos](scripting.md#taking-photos) in that folder instead of the user's own |
| `Kite.exe --check 60` | Runs 60 ticks without a window and prints the tick and the world hash |
| `Kite.exe --check 400 --shot kite.png [--reference]` | Runs 400 ticks, then draws one frame at the game's window size into a PNG |
| `Kite.exe --check 400 --shot kite_####.png --shots 180` | The same, then goes on for 180 pictures, one for every tick, so a trailer can be cut from them. The `#` marks become the number of the picture |
| `Kite.exe --say "weather.wind 9"` | Types a line into the game's [console](#the-console-in-a-shipped-game) before the first tick, and prints the answer; it can be given several times, and with `--check` and `--serve` too |
| `Kite.exe --presses run.presses` | Plays the game from a [file of presses](input.md#playing-from-a-file) in place of the keyboard, mouse and pads; with `--check` too, without a window |
| `Kite.exe --host [--port n] [--public] [--password word] [--level name]` | Opens the window and hosts at once, on `127.0.0.1` unless `--public` is given. `--share` asks the project's relay, or the one `--relay <address>` names, for a [code](networking.md#sharing-a-game-by-a-code) and prints it; `--list <name> [--details <text>]` also puts the game in that relay's list |
| `Kite.exe --join <address or code> [--password word]` | Opens the window and joins that server; `--watch` in place of `--join` only watches. `--meter` with this or `--host` shows the [connection meter](networking.md#the-connection-meter) |
| `Kite.exe --page [port] [--rate n] [--public]` | Opens no window and serves the game as a page to [play in a web browser](networking.md#playing-in-a-web-browser) |
| `Kite.exe --serve [--port n] [--public] [--clients n] [--password word] [--host-password word] [--identity file] [--level name] [--feed port] [--record file] [--repeat file] [--share] [--list name] [--details text] [--matches kind] [--relay address] [--ticks n]` | Runs a dedicated server with no window, as [`lathe serve`](networking.md#servers) does |
| `Kite.exe --follow C:/games/kite/project/Kite.lathe` | Plays the shipped game and takes in files as they change in the game's folder ([below](#changing-files-while-a-shipped-game-runs)) |
| `lathe --run Kite.game [--check N]` | The same from any Lathe program |

The player loads the module in place, without the copy the editor makes for live code. It registers the module's types, reads the scene, and starts the play world from it as the editor's Play does.

What the graphics driver compiled of the game's shaders is kept in `pipelines.kept`, in a folder with the program's name in the player's settings folder (`%APPDATA%` on Windows, `~/.config` on Linux), and read at the next start, so only the first one compiles them. A file from another graphics card or driver, or a damaged one, is ignored and written anew. Beside it, `shaders.kept` holds what Lathe itself compiled of its own shaders and of the code of materials. Each is found by all of its source with everything it imports, so a changed file is compiled again and the others are not. A shader that went unused 20 times the file was written is left out. A new build of the program starts the file anew. The profiler says how many shaders were compiled since the start and how many were kept from before. The editor keeps its own the same way; checks, shots and servers neither read nor write one.

Before its first frame a game readies what it may draw: the code of every material in its folder or packs, on all cores, and the pipelines each one needs at the anti-aliasing of the scene's cameras, with those of liquids, sprites in depth, 2D lights and 2D skins when any of its scenes holds one, and that of thin parts when a glTF model in its folder lets light through. Nothing is compiled when a material is first seen in play. When game code gives a camera another `anti_aliasing` than the scene's cameras have, the view keeps the old one for the moment it takes to make the new pipelines on another thread, then changes over, so the game does not stop. Play in the editor does the same. A material's blend is kept in its file, so it changes only when that file is saved during play in the editor, and its pipelines are then made when it is next drawn.

## The console in a shipped game

A game whose project names a console key opens a console over its picture with that key. Set it with Console key on the Project page of the Settings view, `project_set field=console value=F1`, or `console "F1"` in the project's file. Without one the shipped game has no console and the key does nothing.

It takes the [commands and settings the game's code offers](scripting.md#commands-and-settings-to-type) and shows the newest lines of the game's log. While a line is typed, what fits it is listed with its value and tip. Tab completes the first, Up and Down go through earlier lines, and Escape or the same key closes the console. The game keeps running behind it but gets no keys. In a game with several players the server keeps the world, so a line typed there is refused with the reason.

![The console over a shipped game: lines of its log, the letters typed so far, and the two settings they fit with their values](../media/console-shipped.png)

`--say` types a line at the start instead, without a key being set. A line that is not taken stops the start and says why. A server takes it too, but not together with `--record`, whose recording starts from the scene. `--console "wea"` starts the game with its console open and those letters typed, which is also how a `--shot` shows it.

## Sketches in a shipped game

What systems [sketch in the world](simulation.md#sketching-in-the-world) is left out of a shipped game: the calls do nothing. Sketches in the shipped game on the Project page of the Settings view, `project_set field=sketches value=hidden`, or `sketches hidden` in the project's file changes that. `hidden` ships them turned off and `shown` turned on, and both add these lines to the game's console, which also work for a player on a server:

| Line | Does |
| --- | --- |
| `sketches on`, `sketches off` | Turns all of them on or off |
| `sketches.sight on`, `sketches.sight off` | Turns one name on or off |
| `sketches` | Says whether they are on |

They need a console key, or `--say "sketches on"` at the start. A server on its own never draws them.

## Changing files while a shipped game runs

`--follow` names the project a shipped game was made from. Files in the game's folder then stand in for the packed ones, with their import settings, and a file saved while the game runs is read again on the next frame: pictures, models, sounds, state machines, the style sheet and its fonts, the mixer and the string tables. A changed `.mtl`, `.bin` or picture brings along the models that use it. The game's own scene is taken in value by value, at the start and whenever it is saved: what the file changed since the last time is set in the running game, entities and components it gained or lost come and go, and everything else keeps what the game made of it. That needs the game to be played alone. A changed pattern counts for the copies made from then on, and changed controls at once. The console names each file. A folder shared by another PC works too, so a game on a test machine can follow the PC the art is made on. New files are found, a removed file is read from the pack again the next time it is loaded, and a file caught half written keeps what was there.

The module is the shipped one. A change to its code needs a new ship, or the editor, where code swaps while the game plays ([live.md](live.md)).

## When a game crashes

A game that uses memory it does not have, calls itself too deeply or fails a check of its own ends at once. Before it does, it writes a report into the `crashes` folder in the player's settings folder, `%APPDATA%\Kite\crashes` on Windows and `~/.config/Kite/crashes` on Linux. A server and the editor do the same; the editor's are in `Lathe\crashes`. The report is plain text:

- the game, the version of Lathe, when it was started, the system, and how many cores and how much memory the PC has;
- what went wrong and where in the program;
- the tick the game was on;
- the calls that led there, each as a place in the program such as `program+0x1a2b30`. On Linux some of them can be left over from earlier calls;
- the newest 64 lines of the game's log.

It names no player and nothing is sent anywhere. The next time the game starts it says in its log where the report is, and puts the text into the resource `lathe::last_crash`. A game can show it and ask whether to send it:

```
void game::ask_about_crash ( const lathe::last_crash& crash, lathe::kept kept ) {

	const char* report = kept.words ( crash.report );

	if ( report [ 0 ] )
		show_crash_window ( report );

}
```

The resource is empty when the game ended well. The newest 20 reports are kept. A game run with `--check` or `--frames` writes none.

Lathe does not turn a place into a line of code itself. Two reports with the same places have the same cause, and a debugger that has the shipped program open goes to a place by its address.