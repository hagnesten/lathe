<p align="center"><img src="docs/media/banner.png" width="100%" alt="Lathe"></p>

Lathe is a game engine and editor for 2D and 3D games, written from scratch in C++ for Windows and Linux.

![A hall lit by lamps with patterned shades, open in the Lathe editor](docs/media/lampshades.png)

Games are written in C++ and reload while they run. The same scene can hold 2D and 3D, and the simulation gives identical results on every machine, which makes replays, rewinding and online play dependable. The engine uses no third-party code and no C runtime.

Lathe is still in development. It is usable today on both systems, but features and file formats can change before 1.0.

<p>
<img src="docs/media/play-campfire.png" width="49%" alt="A campfire burning at night">
<img src="docs/media/play-wall.png" width="49%" alt="A ball breaking through a brick wall">
</p>
<p>
<img src="docs/media/show-meadow.png" width="49%" alt="Trees and grass in the wind">
<img src="docs/media/show-crates.png" width="49%" alt="A stack of painted wooden crates">
</p>
<p>
<img src="docs/media/show-stage.png" width="49%" alt="A 2D room with a spotlight and soft shadows">
<img src="docs/media/show-town.png" width="49%" alt="A town at night lit by hundreds of colored lamps">
</p>

## Features

### Graphics

- Vulkan renderer with physically based materials, bloom and filmic tone mapping
- Sun, point, spot and area lights with soft shadows
- Material graphs, glass, liquids, wind and layered surfaces
- Sprites, tile maps, 2D lights and particles

### Physics and animation

- Rigid bodies, joints, ropes, cloth, soft bodies and vehicles
- Walls and objects that break into pieces
- State machines, blending, inverse kinematics and ragdolls
- Navigation meshes and agents

### Online play

- Dedicated servers, or hosting from inside the game
- Client prediction and lag compensation
- Input timed within the tick, so shots land where the player aimed
- Tick rates from 1 to 1000

### Languages and accessibility

- Menus and text in many languages, with Arabic, Hebrew and Indian scripts shaped correctly
- Subtitles and captions, larger text and color vision filters
- Screen reader support on Windows, and a built-in voice that reads text aloud

### Editor

- Scene, game, code, animation, material and profiler views in one window
- Several scenes open side by side, with undo for every change
- Rewinding while the game plays
- Import from Photoshop, Aseprite, Tiled, LDtk, glTF, FBX, USD, Alembic and Unity projects
- Every command is available from the command line and to other programs over MCP

<p>
<img src="docs/media/scene-stall.png" width="49%" alt="Editing a tea stall lit by candles">
<img src="docs/media/errors.png" width="49%" alt="Writing game code">
</p>
<p>
<img src="docs/media/physics-view.png" width="49%" alt="Inspecting physics while the game runs">
<img src="docs/media/profiler.png" width="49%" alt="Profiling a frame">
</p>

## Getting started

### Build on Windows

You need Visual Studio 2022 with the ClangCL toolset.

```
msbuild lathe.vcxproj /p:Configuration=Release /p:Platform=x64
```

The editor is built to `build\release\windows\lathe.exe`.

Objects are kept in `build\reuse` and used again when nothing they were made from has changed, also after a Rebuild or a pull. Add `/p:lathe_reuse=false` to compile everything.

| Configuration | Engine | Self-tests | Use it for |
| --- | --- | --- | --- |
| Release | the code whose speed is felt most is optimized, such as physics, sound and software drawing | no | everyday work, the fastest to build |
| Quick | as Release | yes | running the tests on that engine |
| Full | fully optimized | yes, speed tests too | shipping games, programs you give out, measuring speed |
| Debug | fully optimized, with checks on indexes and assumptions | yes | finding mistakes |

Each is built to a folder of its own under `build`. When you ship a game from Release or Quick, it gets the engine of the Full build if that is there and up to date.

### Build on Linux

You need clang, lld and make on a 64-bit x86 system.

```
make CONFIG=release -j16
```

The editor is built to `build/release/linux/lathe`. `CONFIG` is `release`, `quick`, `full` or `debug`, the same four as on Windows.

### Make a game

Create a project and open it in the editor:

```
lathe new games Kite first_person
lathe --editor --project games/Kite/project/Kite.lathe
```

The starters are `first_person`, `third_person`, `driving`, `platformer` and `top_down`. Each one is a small playable game whose code is yours to change.

When it is ready, export it as a folder that runs on its own:

```
lathe ship --project games/Kite/project/Kite.lathe
```

`lathe doctor` checks that the tools for building game code are installed.

## Documentation

| Topic | Pages |
| --- | --- |
| Basics | [Editor](docs/manual/editor.md), [Scenes and entities](docs/manual/world.md), [Playing](docs/manual/play.md), [Exporting](docs/manual/ship.md) |
| Code | [Scripting](docs/manual/scripting.md), [Reference](docs/manual/reference.md), [Live reload](docs/manual/live.md), [Building](docs/manual/build.md), [Input](docs/manual/input.md), [Interface](docs/manual/interface.md) |
| Graphics | [Materials](docs/manual/materials.md), [Trees](docs/manual/trees.md), [2D and 3D together](docs/manual/mixing.md), [Films](docs/manual/film.md), [Frame graph](docs/manual/frame-graph.md) |
| Simulation | [Tick rate](docs/manual/simulation.md), [Physics](docs/manual/physics.md), [Grains](docs/manual/grains.md), [Animation](docs/manual/animation.md), [Navigation](docs/manual/navigation.md) |
| Sound and online | [Sound](docs/manual/sound.md), [Networking](docs/manual/networking.md), [Sharing a scene](docs/manual/sharing.md) |
| Tools | [Importing](docs/manual/importing.md), [Profiler](docs/manual/profiler.md), [Compiler](docs/manual/compiler.md), [MCP](docs/manual/mcp.md) |
