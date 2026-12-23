# Lathe

A game engine and editor written from scratch in C++. 2D and 3D share one scene, game code is native C++ that reloads while the game runs, and every editor action is also an MCP tool.

There is no C runtime, no standard header and no third-party code: memory, containers, text, math, the renderer, the shader compiler, physics, sound, networking and the tools are written here, against Win32 on Windows and raw system calls on Linux.

![The editor playing a 3D scene: a heavy ball breaks a brick wall while cylinders and cones fall, the ball's components updating in the inspector](docs/media/clip-wall.png)

Early. Windows has the whole engine and editor. Linux builds, passes the same self-tests, runs the editor in Wayland and X11 windows drawn with Vulkan, plays sound and ships games.

## What is in it

**Runtime**
- A world of entities stored in 16 KB chunks, queried by systems that the scheduler spreads over a work-stealing job pool. Any system, the engine's included, can run once every few ticks or be turned off per project.
- A fixed tick at the project's rate (60 a second by default, anything from 1 to 1000) that gives the same bits on Windows and Linux, in Debug and Release, so snapshots, replays and rewind are exact; frames draw between the last two ticks, so motion stays smooth at any rate.
- Scenes with stable ids, several open at once. Entities have parents, can be turned off with everything below them, and carry tags the project names.
- Input actions with bindings, chords, holds, taps, dead zones, contexts and rebinding; keyboard, mouse and gamepads. Presses carry the fraction of the tick they happened at.
- A sound mixer on WASAPI and on the PulseAudio protocol.
- Films with sound and clear parts, played on sprites, cards in 3D and interface pictures.

**Networking**
- A UDP transport with a challenged handshake, reliable, sequenced and unreliable channels, fragments and congestion control, and a seeded network simulator.
- Server-authoritative replication of marked components as deltas against what each client acknowledged, with relevance, priority and network events. What is attached to a networked entity goes along with it.
- Client prediction with replay, interpolation of others, and lag compensation that rewinds to the tick and fraction the shooter saw.
- `lathe serve` for dedicated servers, and a server with clients played inside the editor, with network stats on the profiler.

**Drawing**
- Vulkan, with a reference renderer on the processor that draws the same pictures for tests.
- A frame graph and Lathe's own shader language, compiled to SPIR-V.
- Physically based solids, models from glTF, GLB, OBJ and FBX, cascaded sun shadows, shadows from point and spot lights, filmic tone mapping, bloom and vignette, and particles with color gradients.
- Materials in text files, made from others or from pictures of a surface, painted by code or by a graph, with glass, wind, liquids and layers.
- A 2D canvas: shapes, gradients, text, sprites, flipbooks, tile maps, and 2D lights that cast shadows.
- Flats: sprites and tile maps standing in a 3D scene as lit paper, with thickness, relief from a height map and shadows both ways.

**Simulation**
- One deterministic solver for 2D and 3D rigid bodies, colliders, collision events, sleeping and queries, with joints, ropes, cloth, soft bodies, liquids, things that break, force zones, vehicles and walkers.
- Flatten: a 3D scene played as 2D along the camera, its collision made from the scene's outline and made again when the view turns; 3D bodies held to a plane, and 2D bodies that leave their plane for 3D and come back.
- Navigation meshes baked in tiles, paths over them with areas and links, and agents that walk them.
- 2D bones with skinned sprites, rigs made from layered Photoshop art, two-bone and CCD reaching, and clips played by an animator.
- 3D characters posed on the tick by animators with state machines, clips spread over parameters, masked and additive layers and root motion; two-bone, aim and look goals, feet placed on the ground, hit capsules that follow the pose, and ragdolls whose muscles keep to the animation.

**Game code**
- C++ written against `sdk/lathe/lathe.h`, built by clang and lld into modules that Lathe loads with its own loader. Lathe's own compiler, `lathe cc`, is under way: it compiles C from C99 to C23 and much of C++, and links for Windows and Linux ([compiler.md](docs/manual/compiler.md)).
- Saving a file, or pressing Build (Ctrl+Shift+B), rebuilds the module in the background and swaps it in at a tick boundary with the world kept; a tick that goes wrong rolls back.
- A Visual Studio solution with each build; F5 debugs the game inside the editor.
- Menus and heads-up displays built every frame from the editor's own widgets, their clicks pressing input actions for the tick.

**Editor**
- Docked tab views and saved workspaces, 2D and 3D scene views with handles, a game view, and a timeline that rewinds play.
- Entities hidden or locked in the scene views one by one or by layer, and saved states of a scene to compare with line by line or restore in one step.
- An inspector that edits many entities at once, a Table view, an HDR color picker and a gradient editor.
- A content browser with labels and saved searches, files dragged into the scene, and importers for Aseprite, Photoshop, Tiled, LDtk, MaterialX, Unity projects and OpenVDB level sets.
- One scene edited by several people at once, shared from one editor to the others.
- A code editor with an Error List, Find All References and Git Changes; a profiler; and clips of the editor recorded as animated PNG.
- Every button, menu entry and shortcut runs an action from one registry, which `lathe do` and the MCP server run too, and every change is an undo step.

**Shipping**
- `lathe ship` writes a folder that runs the game on its own, on Windows or Linux.

## Clips

Each clip is the editor playing a scene, recorded with `lathe --editor ... --record` ([editor.md](docs/manual/editor.md#recording-a-clip)).

2D physics and lights: balls fall through pegs, lit by three lamps whose shadows fan out from the pegs and walls.

![2D balls falling through pegs into bins at night, lit by warm, teal and pink lamps that cast shadows](docs/media/clip-plinko.png)

Particles: flames, sparks and smoke from three emitters, the flames colored by a gradient over their life, with a point light and bloom.

![A campfire at night: flames, sparks and smoke rising from logs inside a ring of stones, lighting a tent and a crate](docs/media/clip-campfire.png)

Navigation: six agents cross a courtyard on the baked navigation mesh, one of them heading for a platform up a ramp; the scene view shows the mesh and their paths.

![The 3D scene view during play: a courtyard of walls with a tinted navigation mesh, six colored agents walking their yellow paths](docs/media/clip-courtyard.png)

## The editor

<p>
<img src="docs/media/errors.png" width="49%" alt="The code editor with a warning underlined, the Error List below and Git Changes at the side">
<img src="docs/media/table.png" width="49%" alt="Three entities selected and edited together in the inspector, with the Table view below">
</p>
<p>
<img src="docs/media/scene-campfire.png" width="49%" alt="The 3D scene view on a campfire scene: move handles on the selected tent, the camera's frustum, and the tent's components in the inspector">
<img src="docs/media/profiler.png" width="49%" alt="The Profiler view: a frame chart, a timeline of thread, graphics card, loading, memory and network lanes, and a marker table">
</p>

## Build

Windows, with Visual Studio 2022 and the ClangCL toolset:

```
msbuild lathe.vcxproj /p:Configuration=Release /p:Platform=x64
```

This makes `build\release\windows\lathe.exe`, the editor, and `lathe.com` beside it for terminals. Release builds carry no debug information.

Linux on x86-64, with clang, ld.lld and make:

```
make CONFIG=release -j16
```

This makes `build/release/linux/lathe`. It calls no C library function; the system loader starts it only so that Vulkan can be loaded. `make static CONFIG=release` makes a static program without Vulkan for headless runs. [build.md](docs/manual/build.md) has the details and the tools game code needs.

## Run

- `lathe --editor` opens the editor on the start page.
- `lathe new games Kite` makes a project from the 2D starter; `lathe --editor --project games/Kite/project/Kite.project` opens it.
- `lathe ship --project games/Kite/project/Kite.project` writes a folder that plays the game on its own; `lathe --run build/ship/Kite/Kite.game --check 60` plays it without a window and prints its world hash.
- `lathe --mcp --project games/Kite/project/Kite.project` serves every editor action as an MCP tool; `lathe tools` lists them and `lathe do level.scene entity_create` runs one on a scene file.
- `lathe --self-test` runs every test, `--only dds_,zstd` the ones whose names hold any of those words; each test is also checked for memory it left behind.
- `lathe doctor` checks the tools that build game code.

## Docs

- [editor.md](docs/manual/editor.md): the editor, its views, actions, undo, shortcuts, recording clips and testing the window.
- [scripting.md](docs/manual/scripting.md): game code against `sdk/lathe/lathe.h`: components, resources, systems and drawing.
- [world.md](docs/manual/world.md): entities, components, parents and children, turning entities off, and tags.
- [live.md](docs/manual/live.md): changing game code while the game runs.
- [build.md](docs/manual/build.md): building game code, Visual Studio, and the tools it needs.
- [compiler.md](docs/manual/compiler.md): Lathe's own C++ compiler.
- [simulation.md](docs/manual/simulation.md): the tick rate, catching up, play speed, drawing between ticks, and running each system at its own rate or turning it off.
- [play.md](docs/manual/play.md): what the engine draws: shapes, sprites, tile maps, lights, solids, cameras and particles.
- [materials.md](docs/manual/materials.md): what surfaces are made of: material files, materials made from others and the Material view.
- [physics.md](docs/manual/physics.md): rigid bodies, colliders, collision events and layers in 3D and 2D.
- [mixing.md](docs/manual/mixing.md): 2D and 3D together: playing a 3D scene as 2D with Flatten, flats, and plane physics.
- [navigation.md](docs/manual/navigation.md): navigation meshes, agents, areas and links.
- [animation.md](docs/manual/animation.md): 2D bones, skinned sprites, rigs, reaching, clips and the Animation view.
- [input.md](docs/manual/input.md): input actions, bindings and the action file.
- [interface.md](docs/manual/interface.md): menus and heads-up displays built from the editor's widgets.
- [sound.md](docs/manual/sound.md): the mixer and the file that says how sounds are mixed.
- [importing.md](docs/manual/importing.md): import settings, pictures, Aseprite, Photoshop, Tiled, LDtk, MaterialX and Unity projects.
- [film.md](docs/manual/film.md): playing films on sprites, cards and interfaces, and making them.
- [networking.md](docs/manual/networking.md): connections, replication, prediction, servers, and hosting and joining from a game.
- [sharing.md](docs/manual/sharing.md): working on one scene from several editors.
- [frame-graph.md](docs/manual/frame-graph.md): drawing passes that declare what they read and write, for code built with the engine.
- [profiler.md](docs/manual/profiler.md): markers, graphics card timings, captures and stats overlays.
- [mcp.md](docs/manual/mcp.md): every editor action as a tool for AI assistants.
- [ship.md](docs/manual/ship.md): shipping a game as a folder that runs on its own.