<p align="center"><img src="docs/media/banner.svg" width="100%" alt="Lathe"></p>

<p align="center">
<img src="docs/media/label-systems.svg" alt="Runs on Windows and Linux">
<img src="docs/media/label-language.svg" alt="Written in C++">
<img src="docs/media/label-graphics.svg" alt="Graphics: Vulkan">
<img src="docs/media/label-status.svg" alt="Status: in development">
</p>

<p align="center"><b>A game engine and editor for 2D and 3D games, written from scratch.</b></p>

<p align="center">
<a href="#gallery">Gallery</a> &nbsp;·&nbsp;
<a href="#the-editor">The editor</a> &nbsp;·&nbsp;
<a href="#features">Features</a> &nbsp;·&nbsp;
<a href="#getting-started">Getting started</a> &nbsp;·&nbsp;
<a href="#documentation">Documentation</a>
</p>

![A hall lit by lamps with patterned shades, open in the Lathe editor](docs/media/lampshades.png)

Lathe is one program that holds everything a game needs: a scene editor, a code editor, a renderer, physics, animation, sound and networking. Games are written in C++ and reload while they run.

- **One scene for 2D and 3D.** Sprites, tile maps and models live in the same world and can be mixed freely.
- **The same result every time.** A game plays out identically on every machine, so replays, rewinding and online play can be relied on.
- **Built from scratch.** The engine uses no third-party code and no C runtime. The editor is a single file that runs without an installer.

> [!NOTE]
> Lathe is still in development. It is usable today on Windows and Linux, but features and file formats can change before 1.0.

## Gallery

These scenes were made and rendered in Lathe.

<table>
<tr>
<td width="50%" valign="top"><img src="docs/media/show-pier.png" width="100%" alt="A wooden pier at sunset"><br><b>Pier</b><br>Low sun, haze and still water</td>
<td width="50%" valign="top"><img src="docs/media/show-stall.png" width="100%" alt="Tea, oranges and candles on a stall at night"><br><b>Tea stall</b><br>Candlelight with a soft background</td>
</tr>
<tr>
<td width="50%" valign="top"><img src="docs/media/show-pond.png" width="100%" alt="Rain on a pond ringed with stones"><br><b>Pond</b><br>Rain, ripples and wet stone</td>
<td width="50%" valign="top"><img src="docs/media/show-valley.png" width="100%" alt="A chapel in a foggy valley"><br><b>Valley</b><br>Fog settling between the hills</td>
</tr>
<tr>
<td width="50%" valign="top"><img src="docs/media/show-harbor.png" width="100%" alt="A harbor with a lighthouse and a fishing boat"><br><b>Harbor</b><br>Simple shapes in bright daylight</td>
<td width="50%" valign="top"><img src="docs/media/show-platform.png" width="100%" alt="A train passing a platform at night"><br><b>Platform</b><br>A passing train at night</td>
</tr>
</table>

## The editor

Every tool is a view in the same window. Views can be moved, resized and closed, and the layout is kept.

<table>
<tr>
<td width="50%" valign="top"><img src="docs/media/scene-stall.png" width="100%" alt="Editing a tea stall lit by candles"><br><b>Scene</b><br>Place and light objects, and undo any change.</td>
<td width="50%" valign="top"><img src="docs/media/show-code.png" width="100%" alt="Writing game code with a list of references below"><br><b>Code</b><br>Write code and find every use of a name.</td>
</tr>
<tr>
<td width="50%" valign="top"><img src="docs/media/show-physics.png" width="100%" alt="Inspecting a wall as a ball breaks through it"><br><b>Physics</b><br>Pause a game to see each shape and force.</td>
<td width="50%" valign="top"><img src="docs/media/show-material.png" width="100%" alt="Editing a stone wall material shown on a ball"><br><b>Materials</b><br>Set up a surface and see it as it changes.</td>
</tr>
<tr>
<td width="50%" valign="top"><img src="docs/media/baked-light.png" width="100%" alt="A sunlit room with light bouncing off red and blue walls"><br><b>Lighting</b><br>Bake sunlight that bounces from wall to wall.</td>
<td width="50%" valign="top"><img src="docs/media/profiler.png" width="100%" alt="Profiling a frame of the harbor scene"><br><b>Profiler</b><br>See where the time in each frame goes.</td>
</tr>
</table>

## Features

| Area | What is included |
| --- | --- |
| **Graphics** | Physically based materials, bloom and filmic tone mapping<br>Sun, point, spot and area lights with soft shadows<br>Material graphs, glass, liquids, wind and layered surfaces<br>Sprites, tile maps, 2D lights and particles |
| **Physics** | Rigid bodies, joints, ropes, cloth, soft bodies and vehicles<br>Walls and objects that break into pieces |
| **Animation** | State machines, blending, inverse kinematics and ragdolls |
| **Navigation** | Navigation meshes, and agents that find their way |
| **Online play** | Dedicated servers, or hosting from inside the game<br>Client prediction and lag compensation<br>Input timed within the tick, so shots land where the player aimed<br>Tick rates from 1 to 1000 |
| **Importing** | Photoshop, Aseprite, Tiled and LDtk<br>glTF, FBX, USD, Alembic and Blender files<br>Gaussian splats and point clouds<br>Unity projects |
| **Accessibility** | Text in many languages, with Arabic, Hebrew and Indian scripts shaped correctly<br>Subtitles, captions, larger text and color vision filters<br>Screen readers on Windows, and a built-in voice that reads text aloud |
| **Automation** | Every command works from the command line and from other programs over MCP |

## Getting started

### 1. Build Lathe

**Windows** needs Visual Studio 2022 with the ClangCL toolset. The editor is built to `build\release\windows\lathe.exe`.

```
msbuild lathe.vcxproj /p:Configuration=Release /p:Platform=x64
```

**Linux** needs clang, lld and make on a 64-bit x86 system. The editor is built to `build/release/linux/lathe`.

```
make CONFIG=release -j16
```

<details>
<summary>Build configurations</summary>

| Configuration | Engine | Use it for |
| --- | --- | --- |
| Release | The code whose speed is felt most is optimized, such as physics, sound and software drawing | Everyday work, the fastest to build |
| Full | Fully optimized | Shipping games, programs you give out, measuring speed |
| Debug | Fully optimized, with checks on indexes and assumptions | Finding mistakes |

Each is built to a folder of its own under `build`. On Linux, `CONFIG` is `release`, `full` or `debug`. When you ship a game from Release, it gets the engine of the Full build if that is there and up to date.

On Windows, objects are kept in `build\reuse` and used again when nothing they were made from has changed, also after a Rebuild or a pull. Add `/p:lathe_reuse=false` to compile everything.

</details>

### 2. Make a game

Create a project and open it in the editor:

```
lathe new games Kite first_person
lathe --editor --project games/Kite/project/Kite.lathe
```

Each starter is a small playable game whose code is yours to change.

| Starter | What you get |
| --- | --- |
| `first_person` | Look, walk, sprint, jump and crouch |
| `third_person` | A character with a camera that follows |
| `driving` | A car to drive |
| `platformer` | Running and jumping in 2D |
| `top_down` | Moving through a room seen from above, with crates to push |

`lathe doctor` checks that the tools for building game code are installed.

### 3. Ship it

Export the game as a folder that runs on its own:

```
lathe ship --project games/Kite/project/Kite.lathe
```

## Documentation

| Topic | Pages |
| --- | --- |
| **Basics** | [Editor](docs/manual/editor.md), [Scenes and entities](docs/manual/world.md), [Playing](docs/manual/play.md), [Exporting](docs/manual/ship.md) |
| **Code** | [Scripting](docs/manual/scripting.md), [Reference](docs/manual/reference.md), [Live reload](docs/manual/live.md), [Building](docs/manual/build.md), [Input](docs/manual/input.md), [Interface](docs/manual/interface.md) |
| **Graphics** | [Materials](docs/manual/materials.md), [Trees](docs/manual/trees.md), [2D and 3D together](docs/manual/mixing.md), [Films](docs/manual/film.md), [Frame graph](docs/manual/frame-graph.md) |
| **Simulation** | [Tick rate](docs/manual/simulation.md), [Physics](docs/manual/physics.md), [Grains](docs/manual/grains.md), [Animation](docs/manual/animation.md), [Navigation](docs/manual/navigation.md), [Minds](docs/manual/minds.md), [Deeds](docs/manual/deeds.md), [Game parts](docs/manual/parts.md), [Cutscenes](docs/manual/cutscenes.md), [Trials](docs/manual/trials.md) |
| **Sound and online** | [Sound](docs/manual/sound.md), [Networking](docs/manual/networking.md), [Sharing a scene](docs/manual/sharing.md) |
| **Tools** | [Importing](docs/manual/importing.md), [Profiler](docs/manual/profiler.md), [Compiler](docs/manual/compiler.md), [MCP](docs/manual/mcp.md) |
