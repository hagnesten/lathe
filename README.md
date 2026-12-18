# Lathe

A game engine and editor written from scratch in C++. 2D and 3D share one scene, game code is native C++ that reloads while the game runs, and every editor action is also an MCP tool.

No runtime library, no standard headers and no third-party code: memory, containers, text, math, the renderer, physics, sound, networking and the tools are all written here.

![Shapes, gradients and sprites drawn by Lathe's canvas, captured with lathe --capture](docs/media/canvas.png)

## State

Early. Windows has the whole engine and the editor; Linux builds, passes the self-tests, opens windows and draws into them with Vulkan, without sound so far.

| Part | State |
| --- | --- |
| Stock, Lathe's own standard library (memory, lists, text, UTF-8, writer, checksums, hashes, math, compression) | Working, tested |
| OS layer for Windows (console, clock, files, process, threads, windows, keyboard, mouse, gamepads, sound device) | Working, tested |
| OS layer for Linux by raw system calls (start, console, clock, memory, threads, locks, files, folders, mapping, watching, reads, spawning processes) | Working, tested |
| Windows on Linux through the X11 wire protocol: open, move, resize, title, full screen, keyboard, mouse, focus, close, cursors, pictures put into the window | Working, tested |
| Vulkan on Linux: the system loader starts Lathe with libvulkan.so.1 loaded, and Lathe reads the loader's list of libraries to find it; Lathe itself still calls no C library function | Working, tested |
| Game code on Linux: clang and ld.lld found on PATH, modules built as ELF shared objects and mapped by Lathe's own loader, live reload, and `lathe ship` making a Linux folder | Working, tested |
| Vulkan frames in X11 windows: each frame is copied out of the GPU and put into the window, because a Vulkan surface for X11 needs libxcb | Working, tested |
| Sound devices and gamepads on Linux | Not yet |
| Jobs (work-stealing pool, parallel loops, task graph) | Working, tested |
| Fonts, images (BMP, TGA, PNG), sound mixer | Working, tested |
| Input actions: bindings, chords, holds, taps, dead zones, contexts, an action file, rebinding | Working, tested |
| GPU layer on Vulkan, and a reference backend that draws on the processor | Working, tested |
| Shader language: compiler to SPIR-V, and a processor reference that runs any shader | Working, tested |
| Frame graph, sprites, shapes, text drawing with an exact-coverage glyph rasterizer, the canvas | Working, tested |
| Ember, the first sample game, written directly against the engine | Playable, tested |
| The world: entities in chunks, queries, the schedule on jobs, snapshots, replays | Working, tested |
| Scenes with stable ids, several loaded at once; patterns with overrides, nesting and variants | Working, tested |
| Reflection: reading game code, checking it, writing its registration | Working, tested |
| Game code built by clang and lld into modules that load and run in the world | Working, tested |
| Swapping game code at a tick boundary with state kept, converted, and rolled back on a bad tick | Working, tested |
| The editor: the journal behind undo and redo, the action registry, `lathe do`, `lathe tools` and the MCP server | Working, tested |
| The interface system: nodes kept by id, rows and columns, themes, labels and buttons | Working, tested |
| The editor window: hierarchy, inspector with editing, action bar, status bar, play in the editor | Working, tested |
| Shipping a game for Windows as a folder that runs on its own, from `lathe ship` or the editor's Ship view | Working, tested |
| Rewinding the game in the editor on a timeline | Working, tested |
| Recording a game played in the editor or over MCP, and checking the replay against changed code | Working, tested |
| A 2D scene view: picking, moving by dragging, pan and zoom | Working, tested |
| Shapes and a 2D camera in scenes, drawn by the engine in the editor and in shipped games | Working, tested |
| The start page: recent and sample projects, new projects from a 2D starter | Working, tested |
| Docked tab views in the editor, dragged to rearrange, with saved workspaces | Working, tested |
| The editor's menu bar, made from the actions | Working, tested |
| The finder on Ctrl+K over actions, entities and files | Working, tested |
| The Content view: the game's folder as tiles in the editor | Working, tested |
| Importing files dragged from Explorer or picked in the file dialog; asset files with permanent ids kept right by a scan | Working, tested |
| Pictures and models changed on disk reload in the editor and in a game playing in it | Working, tested |
| Shortcuts recorded by pressing keys, kept for the next start | Working, tested |
| Interface zoom from 50 to 200 percent with Ctrl and the wheel or Ctrl and = and - | Working, tested |
| The editor's own title bar and window icon; dark and light themes following Windows; hover colors that ease in and out | Working, tested |
| 3D scenes in games: cube, sphere, plane, cylinder and cone, a 3D camera and a sun | Working, tested |
| Models from glTF, GLB and OBJ files with their materials and textures | Working, tested |
| A 3D scene view: fly, look, orbit, pan and dolly, a ground grid, picking, move, turn and size handles, supersampled edges | Working, tested |
| Physics: rigid bodies and colliders in 3D and 2D on one deterministic solver, collision events, sleeping, joints and queries | Working, tested |
| Navigation: meshes baked in tiles from the scene's static solids, paths over them with areas and links, agents that walk them, grid paths and flow fields | Working, tested |
| Game code in Visual Studio: a solution with each build, F5 debugs the game in the editor, problems open at their line | Working, tested |

## Build

Visual Studio 2022 with the ClangCL toolset.

```
msbuild lathe.vcxproj /p:Configuration=Debug /p:Platform=x64
msbuild lathe.vcxproj /p:Configuration=Release /p:Platform=x64
```

The result is `build\debug\windows\lathe.exe` or `build\release\windows\lathe.exe`, a windowed program that opens the editor with no console beside it, and `lathe.com` next to it, the same program for terminals; typing `lathe` in a terminal runs `lathe.com`. Release builds have no debug information.

On Linux for x86-64, with clang, ld.lld and make:

```
make CONFIG=debug -j16
make CONFIG=release -j16
```

The result is `build/debug/linux/lathe` or `build/release/linux/lathe`. It talks to the kernel directly and calls no C library function; the system loader starts it only so that Vulkan can be loaded, and Lathe reads the loader's list of libraries itself. Vulkan calls are made from the main thread, whose thread block the loader set up. `make static CONFIG=release` makes `build/release/linux/static/lathe`, a static program without Vulkan for headless runs. `make headers CONFIG=debug` checks that every header compiles on its own, and `SYMBOLS=1` keeps debug information.

## Run

```
lathe --self-test
lathe --self-test --only list
lathe --measure jobs
lathe --triangle
lathe --capture shot.png
lathe --play ember
lathe --play ember --modules
lathe shade sprite.shade --entry sprite_pixel --out sprite_pixel.spv
lathe reflect game game.h game.cpp --out game.generated.cpp
lathe build game game.h game.cpp
lathe do level.scene entity_create
lathe tools
lathe --mcp --scene level.scene
lathe --editor
lathe --editor --project samples/ember/project/ember.project
lathe ship --project samples/ember/project/ember.project
lathe --run build/ship/Ember/Ember.game --check 60
lathe doctor
lathe --version
```

`--self-test` runs every test and prints one line per test, then a count. `--only` runs the tests whose name contains the given text. Each test is also checked for memory it left behind. `--measure jobs` times the job system with 1 to 16 workers. `--triangle` draws a turning triangle in a window. `--capture` draws the picture above without a window and writes it as a PNG, on the GPU or with `--reference` on the processor. `--play ember` starts Ember, the stage 1 sample game (below). `shade` compiles a shader and prints its errors or its inputs, outputs and resources. `reflect` checks a module's game code and writes the code that registers its types and systems. `build` compiles a module into a library, rebuilding only what changed. `do` runs any editor action on a scene file, `tools` lists every action as an MCP tool, and `--mcp` serves them to an MCP client such as Claude Code. `ship` makes a folder that runs a game on its own, and `--run` plays a shipped game. `doctor` checks the tools that build game code.

## Ember

![Ember mid-run: the ember, sparks, cold drifters and the heat bar](docs/media/ember.png)

The first sample game, written directly against the engine: gather sparks to keep the ember warm and stay clear of the cold drifters. Shapes and text through the canvas, sounds made by code, a fixed 60 Hz tick and replays that end in the same state on every build. Controls and options are in [docs/manual/samples.md](docs/manual/samples.md).

`lathe --play ember --modules` runs the same game written as game code in `samples/ember/module`: components, resources and systems built by clang into a module. Save a file while it runs and the change is built in the background and swapped in at the next tick with every entity kept; recordings replay with the world's hash the same on every tick.

## Glean

![Glean shipped: walls and coins drawn by the engine, the tally by its game code](docs/media/glean.png)

The stage 3 game, made in the editor and shipped: gather every coin while the walls stand in the way. Its level was built with the editor's own actions over MCP, every wall, coin and the player a named shape that the engine draws; its game code in `samples/glean/module` is only the rules and the tally. `lathe ship --project samples/glean/project/glean.project` makes the folder that runs it. Details are in [docs/manual/samples.md](docs/manual/samples.md#glean).

## Ledge

![Ledge: a hero on a level painted from tiles, coins over the pits](docs/media/ledge.png)

The start of the stage 4 platformer. Its level is painted from a tile sheet into tile maps whose solid tiles the 2D physics world stands the hero on; the hero runs and jumps with buffering and coyote time, checking the ground with ray casts from its game code. Details are in [docs/manual/samples.md](docs/manual/samples.md#ledge).

## Editor

![The editor playing Ember's module code in its game view, beside the hierarchy and inspector](docs/media/editor.png)

`lathe --editor` opens on the start page, which lists the projects opened before and the samples, and makes a new project from a 2D starter that plays and ships as it is. `lathe --editor --scene level.scene` opens the editor, drawn by Lathe's own interface system, with a 2D scene view where entities are picked and dragged into place beside the game view, and `lathe --editor --project samples/ember/project/ember.project` opens Ember's project: its scene, game code and action file, with a Ship button. With `--module samples/ember/module --actions samples/ember/live/ember.actions` its game view runs Ember's own drawing code, and Play runs a copy of the scene with the module's systems; click the game view and Ember plays with the keyboard or a gamepad, Esc gives the keys back. Each view is a tab that can be dragged into another group or beside it, and arrangements are kept as workspaces. Every button runs an action from the same registry that `lathe do`, `lathe tools` and the MCP server use, and every change is a step in the journal that undo walks back. Play is a set of actions too, so an MCP client can start the game, hold its actions, step it, take pictures of it, read its entities and stop it. Saving a change to the game code while the editor runs builds it in the background and swaps it into the scene and the playing game with everything kept. Details are in [docs/manual/editor.md](docs/manual/editor.md).

## Shipping

![Ember shipped with lathe ship, drawn by the bundle's own program](docs/media/shipped.png)

`lathe ship --project samples/ember/project/ember.project`, or the Ship button in the editor, builds the game code optimized and writes a folder holding `Ember.exe`, the module, the scene, the action file and `Ember.game`. That folder runs on its own: `Ember.exe` plays the game in a window through the same play code as the editor, and `Ember.exe --check 60` runs it without a window and prints its world hash. Details are in [docs/manual/ship.md](docs/manual/ship.md).

## Docs

- [docs/manual/editor.md](docs/manual/editor.md): the editor, its views, actions, undo, shortcuts, and testing the window with a feed.
- [docs/manual/scripting.md](docs/manual/scripting.md): writing game code against `sdk/lathe/lathe.h`: components, resources, systems and drawing.
- [docs/manual/live.md](docs/manual/live.md): changing game code while the game runs.
- [docs/manual/build.md](docs/manual/build.md): building game code, Visual Studio, and the tools it needs.
- [docs/manual/compiler.md](docs/manual/compiler.md): Lathe's own C++ compiler.
- [docs/manual/mcp.md](docs/manual/mcp.md): every editor action as a tool for AI assistants.
- [docs/manual/input.md](docs/manual/input.md): input actions, bindings and the action file.
- [docs/manual/play.md](docs/manual/play.md): what the engine draws: shapes, solids, cameras and lights.
- [docs/manual/physics.md](docs/manual/physics.md): rigid bodies, colliders, collision events and layers in 3D and 2D.
- [docs/manual/navigation.md](docs/manual/navigation.md): navigation meshes, agents that walk them, areas and links.
- [docs/manual/ship.md](docs/manual/ship.md): shipping a game as a folder that runs on its own.
- [docs/manual/samples.md](docs/manual/samples.md): the sample games.