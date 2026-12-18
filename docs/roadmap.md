# Roadmap

Lathe is built in stages. Each stage ends with a working engine and a sample game made with it. The build is Windows only until the engine works there; other systems are stage 11.

| Stage | Builds | Ends with | State |
| --- | --- | --- | --- |
| 0 | Stock (the standard library), the OS layer, jobs, self-test runner, ledgers, project files | A window cleared at 240 fps | In progress |
| 1 | Vulkan layer, shader language with SPIR-V and a processor reference, frame graph, sprites, shapes, text, sound mixer | A small 2D game written directly against the engine | In progress |
| 2 | World, reflection generator, build driver, live code, scenes, patterns, input actions, snapshots, replays | The same game as modules, changed while it runs | Done on Windows |
| 3 | Editor shell, viewport, hierarchy, inspector, content, undo, play in editor, actions, MCP, project hub, ship | A 2D game made in the editor and shipped | In progress |
| 4 | All of 2D: tiles, sprite and bone animation, 2D physics, 2D light and global light, pixel pipeline, makers, 2D importers, grain | A platformer with its level editor inside, and a falling-sand roguelite | Not started |
| 5 | 3D core: import, materials, lights, shadows, animation, 3D physics, navigation, AI, spatial sound, post; the 2D and 3D mix | A pixel action RPG lit by 3D lights | In progress: solids, a 3D camera and a sun drawn in games and the game view |
| 5b | Lathe's own C++ compiler and linker, replacing clang and lld for game code and then for the engine | Every sample built without clang or lld, ticks identical | In progress: the preprocessor |
| 6 | Big renderer: virtual geometry, virtual shadows, global light, ray tracing, upscaler, path tracer and baker, effects graph, water, sky, terrain, stylized | An open-world vista inside budget | Not started |
| 7 | Worlds: streaming, large worlds, placement, voxels, sculpt volumes, living terrain, cloth, fluids, vehicles, crowds, portals, nested scenes, motion matching, sequencer | An adventure, a racer, a destruction sandbox and a portal puzzle | Not started |
| 8 | Online: transport, replication, prediction, rollback, lockstep, servers, voice, join codes; live collaboration and the MCP activity feed | A fighting game, a strategy skirmish and an arena shooter | Not started |
| 9 | Interface designer, languages, access, kits, saves, profiler, frame debugger, rewind debugger, crash reports, fuzzing, patches, mods | A rhythm game and a visual novel | Not started |
| 10 | Real-use review: finish all twelve games, write every tutorial, fix every gap | Twelve shipped games | Not started |
| 11 | Every other target: Linux, Direct3D 12, ARM64, the web, Android and Chrome OS, macOS and iOS; a packager and a one-button export for each | The samples built for each target | Not started |
| 12 | Version 1.0 release builds, docs complete | 1.0 | Not started |

## Stage 0

| Piece | State |
| --- | --- |
| Project files, build settings, startup without a runtime library | Done |
| Memory: page source, general allocator, tags and counts | Done |
| Memory: per-thread caches and counts | Done |
| Lists, text, UTF-8 and UTF-16, writer | Done |
| Console, clock, process, arguments | Done |
| Child processes: arguments, pipes, time limits, kill on close | Done |
| Self-test runner with a leak check per test | Done |
| Arenas, pools, maps, sets, rings, sorting, hashing, random | Done |
| Number parsing and shortest round-trip number writing | Done |
| Math: scalar functions (rounding, exact remainders, blending, safe conversions) | Done |
| Math: own sin, cos, exp, log, pow and the other elementary functions | Done |
| Math: vectors, matrices, quaternions, transforms | Done |
| Math: 64-bit positions, fixed point, geometry, color, curves, SIMD | In progress: 64-bit positions, fixed point |
| Files, folders, known places, path helpers, memory maps, file watching, async reads | Done |
| Async reads, mount table | Not started |
| Threads, locks, signals, semaphores, events, address wait, per-thread storage | Done |
| Jobs: work-stealing pool, parallel loops with a fixed merge order, task graph | Done |
| Jobs: fibers for waits | Not started |
| Window, keyboard, mouse, and the 240 fps clear | In progress: windows, events, monitors, DPI, full screen, keyboard, text, mouse, cursors |
| Checksums (CRC-32, CRC-32C, Adler-32), SHA-1, SHA-256, SHA-512, base64, hex | Done |
| Compression: DEFLATE decode and encode with zlib and gzip framing | Done |
| Compression: own fast and strong codecs | Not started |
| Data formats: JSON, CSV, INI, XML, the line format for scenes | Done |
| Unicode tables | Not started |
| Sound device: device lists, output and input streams, latency, device-change notices | Done |
| Mixer: voices, real and virtual voices, buses, sends, limiter, resampling, command queue | Done |
| Mixer: WAV, effects, streaming voices, synthesis, `lathe tone` | In progress: WAV read and written |
| Gamepads: the pad model, DualShock 4, DualSense, Switch Pro and generic HID report readers | Done |
| Gamepads: XInput and HID devices, hot-plug, rumble and lights; sockets | In progress: XInput pads with hot-plug, seats, presses, battery and timed rumble |
| Pictures: layouts, sRGB, alpha, flips, turns, crops, resize filters, mip chains | Done |
| Image formats: BMP, TGA and PNG, read and written | Done |
| Image formats: JPEG, GIF, HDR, DDS, KTX2, EXR, PSD, WebP | Not started |

## Stage 1: shader language

| Piece | State |
| --- | --- |
| Lexer and parser | Done |
| Checker: names, types, overloads, conversions, stage rules, constant folding, options, imports | Done |
| Layout and reflection: sets, bindings, locations, std140 and std430 offsets | Done |
| SPIR-V 1.5 for vertex, pixel and compute | Done |
| Processor reference | Done |
| `lathe shade` developer command | Done |

## Stage 1: GPU layer

| Piece | State |
| --- | --- |
| Vulkan declarations, loading the library, opening a device, limits and features | Done |
| Handles, backend table, formats, device memory allocator | Done |
| Buffers, textures, views, samplers, uploads, copies, readback, deferred destruction, frames in flight | Done |
| Shaders, bind layouts and sets, graphics pipelines, passes, draws | Done |
| Compute, storage buffers and images, timestamps, names and labels | In progress: compute pipelines, dispatch with uniforms and storage buffers (tested against the processor), names and labels |
| Processor reference backend: the backend table drawn on the processor | In progress: copies, triangles with clipping, culling and the top-left rule, lines, points, depth, blending, compute; multisampling, stencil and compressed formats to come |
| Surfaces: swap chains, present modes, resize, HDR; `lathe --triangle` | Done |
| Interface checks and Lathe's own Vulkan call checker | Not started |
| Background pipelines, pipeline cache, recording on several threads | Not started |

## Stage 1: renderer

| Piece | State |
| --- | --- |
| Frame graph: declared passes, culling, order, texture pool, load and store choices | Done |
| Frame graph: buffers, recording on several jobs, frame-debugger picture | Not started |
| Sprites: instanced quads, sorting, batching | Done |
| Sprites: atlas pages, 9-slice and tiled sprites, custom materials | Not started |
| Shapes: signed-distance boxes, ellipses, lines, outlines, gradients | Done |
| Shapes: filled and stroked paths, texture fills | Not started |
| Glyphs: atlas upload and coverage text | Done |
| Glyphs: distance-field text for scaled and 3D text | Not started |
| Canvas: immediate drawing over the drawers, box clips, transforms | Done |
| Canvas: clips of any shape through the stencil | Not started |
| Drawing a canvas frame offscreen into pixels | Done |
| `lathe --capture` | Done |

## Stage 1: sample game

| Piece | State |
| --- | --- |
| Ember: rules with a fixed tick, autopilot, screens, shapes and text, sounds made by code, keyboard | Done |
| Ember: replays with a final state hash that matches in debug and release, fuzzing with random input | Done |
| Ember: gamepads with a round dead zone, menu buttons and rumble | Done |

## Stage 1: text

| Piece | State |
| --- | --- |
| Font reader: TrueType, CFF, collections, `cmap`, names, `kern` | Done |
| Rasterizer: exact coverage, sub-pixel positions | Done |
| Rasterizer: distance fields | Not started |
| Glyph atlas with changed rectangles | Done |
| Shaping step one: `GSUB`, `GPOS`, marks, fallback | Not started |
| Layout: advances, kerning, new lines, word wrapping | Done |
| Layout: alignment, carets, selection | Not started |
| `lathe text` developer command | Not started |

## Stage 2

| Piece | State |
| --- | --- |
| World: type records, entity ids, tables of 16 KB chunks, adding and removing components | Done |
| World: queries, deferred commands, resources, events, the schedule on jobs | Done |
| World: snapshots, hashing, diffs, the ring; links and transforms; binary and line forms | Done |
| World: replays with a hash every tick | Done |
| Build driver: tool finding and `lathe doctor` | Done |
| Build driver: compile and link a module, incremental builds, diagnostics, `lathe build` | Done |
| Build driver: compile commands and IDE project files | Done |
| Module loader: load, register, run | Done |
| Module loader: stop, swap while running, roll back | Done |
| Live code: watching files and building in the background | Done |
| SDK: drawing, sound cues, the view resource, engine math | Done |
| Ember as modules, changed while it runs, replay identical | Done |
| Input actions: bindings, chords, holds, taps, dead zones, curves, contexts, the action file, rebinding | Done |
| Scenes on disk with stable ids, several loaded at once | Done |
| Patterns: nesting, overrides, variants, apply and revert | Done |
| Reflection: tokens, preprocessor lines, constant expressions | Done |
| Reflection: declaration reader | Done |
| Reflection: model and checks, generated registration and glue, `lathe reflect` | Done |

## Stage 3

| Piece | State |
| --- | --- |
| Journal: operations with their inverse, transactions, undo and redo, the saved point | Done |
| Actions: the registry and its doors (menu, shortcut, finder, MCP tool, command, undo step), `lathe do`, `lathe tools` | Done |
| Interface system: nodes and ids, rows and columns, themes, pointer input, painting, labels and buttons | Done |
| Interface system: focus, keyboard, text fields, sliders, scrolling | Done |
| Interface system: grids, menus, the rest of the widgets, the audit | Partial: menus, tabs, grips, overlays that hold the pointer, wrapping grids, icons from an icon font, tree rows with folds, tiles, pictures, check boxes, draggable numbers, swatches, double clicks, text cut to fit, right-click menus, choices, tips and the audit; the remaining widgets come with the interface modules of stage 9 |
| Views: the inspector's controls by field type, numbers dragged as one step | Done |
| Views: hierarchy search, rename in place, drag to reparent, right-click menu, `entity_rename` | Done |
| Shell: the finder on Ctrl+K; `scene_open` from the Content view, the finder and MCP | Done |
| Shell: docking, menus, finder, shortcuts, workspaces, project hub | Partial: docked tab views with saved workspaces, the menu bar, shortcuts, the finder over actions, entities and files, and the start page with the 2D starter, the Shortcuts view that records, clears and resets keys, the tool row, system fonts and icons, interface zoom, the editor's own title bar and icon, themes that follow Windows, and hover fades |
| Views: the editor window with hierarchy, inspector, action bar and status bar, `lathe --editor` | Done |
| Views: editing values in the inspector, text fields with keyboard editing | Done |
| Views: adding and removing components, destroying entities in the inspector | Done |
| Views: a game view running the world's draw systems, viewports in the interface | Done |
| Views: the 2D scene view with a grid, picking, moving by dragging, pan and zoom; Scene and Game tabs | Done |
| Views: turn and size handles and snapping in the 2D scene view | Done |
| Views: the Code tab with build problems and the source around them | Done |
| Code in Visual Studio: a solution with each build, F5 under the debugger, `code_open` from the menu, the Code tab and the Content view | Done |
| Views: docked tab views with workspaces | Done |
| Views: the Content view with the game's folder as tiles, `content_list`, `content_show` | Done |
| Views: 3D scene views | Partial: a 3D scene view with orbit, pan and dolly, a ground grid, camera and light outlines, picking and moving along the ground, supersampled edges, the 3D object menu, move, turn and size handles on W, E and R, fly navigation, Alt-drag orbit and Frame selected; camera bookmarks and local or world handle space are next |
| Play: shapes and a 2D camera drawn by the engine, so scenes made in the editor show in the game | Done |
| Entity names: the built-in `name` component, shown in the hierarchy, the inspector and the scene view | Done |
| The game view keeps the game's window shape | Done |
| Milestone: Glean, a 2D game made in the editor and shipped (`glean_ships_and_gathers`) | Done |
| Play in the editor: game code changed while it plays, swapped into the scene and the game | Done |
| Shell: shortcuts from the actions; the console tab | Done |
| Shell: finding and running actions from the console's command line | Done |
| MCP server: tools over standard input and output, client names, the activity feed | Done |
| Play in the editor: a play world copied from the scene, pause, step, stop | Done |
| Play in the editor: the game view takes keys and gamepads through the game's action file | Done |
| Ship: `lathe ship` bundles a game that runs on its own, `--run`, the play code shared with the editor | Done |
| Projects: a project file, `--project`, the Ship button and `game_ship` | Done |
| Play tools: start, stop, pause, step, hold actions, read entities and status, as actions and MCP tools | Done |
| Rewind in the editor: marks and inputs, `play_rewind`, the timeline | Done |
| Pictures over MCP: `play_picture` | Done |
| Replays over MCP: `play_record`, `play_record_save`, `play_replay` | Done |
| The Ship view: the parts, the folder, the report of each ship | Done |

## Stage 5b: own compiler

| Piece | State |
| --- | --- |
| Interned names and the preprocessor: includes, macros, conditions, limits | Done |
| Parser for the C++20 the SDK and the samples use | Not started |
| Checker: names, types, overloads, templates, constants | Not started |
| IR in SSA form and its optimizer | Not started |
| x86-64 code generation for the Windows x64 calling convention | Not started |
| Linker writing hardened PE modules | Not started |
| Every sample built and run with identical ticks; the build driver's compiler choice | Not started |
| Debug information for Visual Studio | Not started |
| The engine built by its own compiler | Not started |