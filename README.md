# Lathe

A game engine and editor written from scratch in C++. 2D and 3D share one scene, game code is native C++ that reloads while the game runs, and every editor action is also an MCP tool.

No runtime library, no standard headers and no third-party code: memory, containers, text, math, the renderer, physics, sound, networking and the tools are all written here.

![Shapes, gradients and sprites drawn by Lathe's canvas, captured with lathe --capture](docs/media/canvas.png)

## State

Early. The build is Windows only for now; other systems come after the engine works on Windows. What exists today is listed in [docs/coverage.md](docs/coverage.md), and the order of work is in [docs/roadmap.md](docs/roadmap.md).

| Part | State |
| --- | --- |
| Stock, Lathe's own standard library (memory, lists, text, UTF-8, writer, checksums, hashes, math, compression) | Working, tested |
| OS layer for Windows (console, clock, files, process, threads, windows, keyboard, mouse, gamepads, sound device) | Working, tested |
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
| Shortcuts recorded by pressing keys, kept for the next start | Working, tested |
| Interface zoom from 50 to 200 percent with Ctrl and the wheel or Ctrl and = and - | Working, tested |
| The editor's own title bar and window icon; dark and light themes following Windows; hover colors that ease in and out | Working, tested |
| 3D scenes in games: cube, sphere, plane, cylinder and cone, a 3D camera and a sun | Working, tested |
| A 3D scene view: fly, look, orbit, pan and dolly, a ground grid, picking, move, turn and size handles, supersampled edges | Working, tested |
| Game code in Visual Studio: a solution with each build, F5 debugs the game in the editor, problems open at their line | Working, tested |

## Build

Visual Studio 2022 with the ClangCL toolset.

```
msbuild lathe.vcxproj /p:Configuration=Debug /p:Platform=x64
msbuild lathe.vcxproj /p:Configuration=Release /p:Platform=x64
```

The result is `build\debug\windows\lathe.exe` or `build\release\windows\lathe.exe`, a windowed program that opens the editor with no console beside it, and `lathe.com` next to it, the same program for terminals; typing `lathe` in a terminal runs `lathe.com`. Release builds have no debug information.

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

## Editor

![The editor playing Ember's module code in its game view, beside the hierarchy and inspector](docs/media/editor.png)

`lathe --editor` opens on the start page, which lists the projects opened before and the samples, and makes a new project from a 2D starter that plays and ships as it is. `lathe --editor --scene level.scene` opens the editor, drawn by Lathe's own interface system, with a 2D scene view where entities are picked and dragged into place beside the game view, and `lathe --editor --project samples/ember/project/ember.project` opens Ember's project: its scene, game code and action file, with a Ship button. With `--module samples/ember/module --actions samples/ember/live/ember.actions` its game view runs Ember's own drawing code, and Play runs a copy of the scene with the module's systems; click the game view and Ember plays with the keyboard or a gamepad, Esc gives the keys back. Each view is a tab that can be dragged into another group or beside it, and arrangements are kept as workspaces. Every button runs an action from the same registry that `lathe do`, `lathe tools` and the MCP server use, and every change is a step in the journal that undo walks back. Play is a set of actions too, so an MCP client can start the game, hold its actions, step it, take pictures of it, read its entities and stop it. Saving a change to the game code while the editor runs builds it in the background and swaps it into the scene and the playing game with everything kept. Details are in [docs/manual/workshop.md](docs/manual/workshop.md).

## Shipping

![Ember shipped with lathe ship, drawn by the bundle's own program](docs/media/shipped.png)

`lathe ship --project samples/ember/project/ember.project`, or the Ship button in the editor, builds the game code optimized and writes a folder holding `Ember.exe`, the module, the scene, the action file and `Ember.game`. That folder runs on its own: `Ember.exe` plays the game in a window through the same play code as the editor, and `Ember.exe --check 60` runs it without a window and prints its world hash. Details are in [docs/manual/ship.md](docs/manual/ship.md).

## Docs

- [docs/roadmap.md](docs/roadmap.md): the stages and where the work is.
- [docs/coverage.md](docs/coverage.md): every planned feature, its state and the test that proves it.
- [docs/parity.md](docs/parity.md): every feature area of Unity 6 and Unreal Engine 5 with Lathe's answer and state.
- [docs/manual/stock.md](docs/manual/stock.md): stock, the standard library.
- [docs/manual/os.md](docs/manual/os.md): the OS layer.
- [docs/manual/math.md](docs/manual/math.md): the math library and the engine's axis, matrix and unit conventions.
- [docs/manual/tests.md](docs/manual/tests.md): how tests are written and run.
- [docs/manual/codecs.md](docs/manual/codecs.md): checksums, hashes, base64, hex and compression.
- [docs/manual/formats.md](docs/manual/formats.md): data formats, starting with JSON.
- [docs/manual/threads.md](docs/manual/threads.md): threads, locks, events and per-thread storage.
- [docs/manual/jobs.md](docs/manual/jobs.md): the job pool, parallel loops and the task graph.
- [docs/manual/files.md](docs/manual/files.md): files, folders and reads in the background.
- [docs/manual/window.md](docs/manual/window.md): windows, keyboard, text input, mouse and cursors.
- [docs/manual/pads.md](docs/manual/pads.md): gamepads.
- [docs/manual/input.md](docs/manual/input.md): input actions, bindings and the action file.
- [docs/manual/sound.md](docs/manual/sound.md): the sound device and the mixer.
- [docs/manual/fonts.md](docs/manual/fonts.md): reading fonts.
- [docs/manual/images.md](docs/manual/images.md): pictures and image formats.
- [docs/manual/gpu.md](docs/manual/gpu.md): the GPU layer, the Vulkan backend and the reference backend.
- [docs/manual/shade.md](docs/manual/shade.md): the shader compiler, SPIR-V and the processor reference.
- [docs/manual/graphics.md](docs/manual/graphics.md): the renderer, starting with the frame graph.
- [docs/manual/samples.md](docs/manual/samples.md): the sample games, Ember and Glean.
- [docs/manual/world.md](docs/manual/world.md): the world that holds all game state.
- [docs/manual/build.md](docs/manual/build.md): the tools and building game code into modules.
- [docs/manual/reflect.md](docs/manual/reflect.md): reading game code, checking it and generating its registration.
- [docs/manual/sdk.md](docs/manual/sdk.md): the header game code includes, and how modules register.
- [docs/manual/live.md](docs/manual/live.md): changing game code while it runs.
- [docs/manual/workshop.md](docs/manual/workshop.md): the editor: the journal behind undo, actions and their doors, the MCP server.
- [docs/manual/gui.md](docs/manual/gui.md): the interface system the editor and games are built from.
- [docs/manual/play.md](docs/manual/play.md): the play world, and the shapes and cameras the engine draws.
- [docs/manual/ship.md](docs/manual/ship.md): shipping a game as a folder that runs on its own.
