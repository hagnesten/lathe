# Parity

Every feature area of Unity 6 and Unreal Engine 5, row by row, with Lathe's answer to each. The rows follow the table of contents of the Unity 6 Manual, the Unity package list, the High Definition Render Pipeline manual and the table of contents of the Unreal Engine 5 documentation. Lathe is finished only when no row here is Partial or Missing.

## States

| State | Meaning |
| --- | --- |
| Done | Built, with its editor view, action, self-test, docs and pictures. Rows below the editor (base and host) need the test and docs only. |
| Partial | Part of it is built and tested. The Lathe column says which part. |
| Missing | Not built yet. |
| Later | Not before 1.0. Allowed only for console platforms (licensed SDKs and dev kits), VR and AR (needs a headset to prove), stores, ads, analytics, cloud builds and other paid outside services (not engine code), Unreal's own binary asset formats (closed), and features that need hardware this PC does not have. The Lathe column gives the reason. |

How to read a row: `Unity 6` and `Unreal 5` give the feature's name in that engine, or a dash when it has nothing built in. `Lathe` gives the planned answer in the plan's own names, followed by the plan section that covers it; `new` after the section means the plan does not list the feature yet. `Proof` names the self-tests once there are any.

## Summary

| Section | Rows | Done | Partial | Missing | Later |
| --- | --- | --- | --- | --- | --- |
| Editor: shell and views | 51 | 0 | 1 | 50 | 0 |
| Editor: extension and automation | 13 | 0 | 0 | 13 | 0 |
| Programming model | 52 | 0 | 1 | 51 | 0 |
| Core runtime | 21 | 3 | 9 | 9 | 0 |
| Scenes, objects and patterns | 24 | 0 | 0 | 24 | 0 |
| Asset pipeline | 28 | 0 | 0 | 25 | 3 |
| Import and export formats | 32 | 0 | 0 | 31 | 1 |
| 2D | 32 | 0 | 0 | 32 | 0 |
| Cameras | 17 | 0 | 0 | 17 | 0 |
| Total | 270 | 3 | 11 | 252 | 4 |

The remaining sections (rendering, lighting, materials, effects, animation, physics, sound, video, interface, AI, input, networking, world building, cinematics, platforms, tools, testing, languages, access, XR and services) are being added.

## Editor: shell and views

| Feature | Unity 6 | Unreal 5 | Lathe | State | Proof |
| --- | --- | --- | --- | --- | --- |
| Docked window layout | Editor layouts, dockable windows | Dockable tabs, saved layouts | Docked tab views with saved workspaces (6.18) | Missing | |
| Project launcher | Unity Hub | Project Browser, Epic Games Launcher | Project hub with recent projects and templates (6.18) | Missing | |
| Project templates | Project templates, Feature sets | Templates, custom templates | Templates in the project hub; any project can be saved as one (6.18) | Missing | |
| Scene tree | Hierarchy window | Outliner | Hierarchy view (6.18) | Missing | |
| Property editing | Inspector window | Details panel | Inspector built from reflection (6.18) | Missing | |
| Editing many objects as a table | Multi-object editing in the Inspector | Property Matrix | The inspector edits a whole selection; a table mode with one row per object (6.18, new) | Missing | |
| Asset browser | Project window | Content Browser, Content Drawer | Content browser with live thumbnails (6.18) | Missing | |
| Asset filters and saved searches | Labels, saved search queries | Filters, Collections, Advanced Search Syntax | Content browser filters, labels, collections and a query syntax (6.18, new) | Missing | |
| Search everything | Unity Search, search providers | Global Asset Picker, Semantic Search | Finder over actions, assets, entities and settings (6.18) | Missing | |
| Reference picking | Object picker, Advanced Object Selector | Asset picker | Asset and entity fields open the finder filtered by kind (6.18) | Missing | |
| Log view | Console window | Output Log, Message Log | Console view (6.18) | Missing | |
| Tool bar and status bar | Toolbar, Status bar, Background Tasks window | Level Editor Toolbar, status bar | Menu bar, tool bar and a status bar that shows background work (6.18) | Missing | |
| Shortcut editing | Shortcuts Manager | Keyboard Shortcuts editor | Shortcuts are data on each action and editable (3.4, 6.18) | Missing | |
| Undo history | Undo History window | Undo History panel | Undo and redo from the journal, with a list of transactions (3.1, 6.18) | Missing | |
| Editor preferences | Preferences window | Editor Preferences | Settings view; user settings kept apart from project settings (6.18) | Missing | |
| Project settings | Project Settings window | Project Settings | Project settings are documents edited in the settings view (6.18) | Missing | |
| Themes | Editor theme, Colors preferences | Editor appearance settings | Dark and light themes from one token table (6.12, 6.18) | Missing | |
| Color picking | Color picker, HDR color picker, gradient editor | Color Picker | Color field with a picker, HDR values and gradients (6.12) | Missing | |
| Curve editing | Curve editor | Curve Editor, curve assets | Curve fields in the inspector and the animation editor's curve view (6.18) | Missing | |
| Math in number fields | Numeric field expressions | Math expressions in numeric fields | Number fields accept expressions (6.12, new) | Missing | |
| Play in the editor | Play mode | Play In Editor, Simulate In Editor | Play copies the authoring world into a play world; pause, step and rewind (6.18) | Missing | |
| Fast entry to play | Enter Play Mode options | Play In Editor settings | No reload step: play starts from a snapshot of the authoring world (6.2, 6.18) | Missing | |
| Keeping changes made in play | - | Keep Simulation Changes | Values changed while playing can be kept on request (6.18) | Missing | |
| Game preview | Game view | Play In Editor viewport and window | Game view with resolution and aspect presets (6.18) | Missing | |
| Device preview | Device Simulator | Mobile Preview, Preview Platform | Device frames in the game view: screen size, safe areas, touch and quality tier (6.18, new) | Missing | |
| Preview on a real device | Unity Remote | Unreal Remote (Remote Session) | Remote attach to a game on another machine: inspect, tweak, profile, reload (6.18) | Missing | |
| Several players in the editor | Multiplayer Play Mode | Play In Editor multiplayer options | Several play worlds as a server and clients with a simulated network (6.18) | Missing | |
| Command-line interface | Command-line arguments, batch mode | Command-line arguments, commandlets | `lathe do <action>` for every action, with or without a window. Argument splitting, `--self-test`, `--only` and `--version` exist today (3.4) | Partial | `arguments_split_like_windows` |
| Version control | Version Control settings, Perforce integration, Unity Version Control | Source Control: Perforce, Subversion, Git and others | Version control view that drives the installed git; other clients through the same provider interface (6.18, new for other clients) | Missing | |
| Diff and merge of scenes | Smart Merge, diff tool support | Unreal Diff Tool | Scenes and patterns are text with stable ids and merge in git; a side-by-side diff view for scenes, patterns and graphs (6.2, 6.18, new for the diff view) | Missing | |
| Crash recovery and autosave | Scene backup after a crash | Recovery Hub, autosave | The journal since the last save is on disk and replayed on restart (6.18) | Missing | |
| In-editor tutorials | Tutorial Framework, Tutorial Authoring Tools | Interactive tutorials | Guided walkthroughs: steps that point at a view and wait for an action to run (3.4, new) | Missing | |
| Editor language | Editor language packs | Editor language setting | Editor text comes from the same string tables games use (6.12, new) | Missing | |
| Scene view | Scene view | Level Editor viewports | 2D and 3D scene views (6.18) | Missing | |
| View navigation and bookmarks | Scene view navigation, Scene Camera | Viewport controls, camera bookmarks, World Bookmarks | Fly, orbit and pan controls; camera bookmarks (6.18) | Missing | |
| Transform gizmos | Move, Rotate, Scale, Rect and Transform tools | Transform gizmos | Gizmos for move, rotate, scale and box edit (6.18) | Missing | |
| Snapping | Grid snapping, increment snap, vertex snap | Actor Snapping: grid, vertex, surface | Snapping to grid, increments, vertices and surfaces (6.18) | Missing | |
| Grids and measuring | Scene view grid | Viewport grid, measure tool | Grids and measuring in game units (6.18) | Missing | |
| Picking and visibility | Scene picking controls, Scene visibility | Selecting Actors, hide and show | Selection with pick filters and per-view visibility (6.18) | Missing | |
| View tool strips | Overlays | Viewport Toolbar | Tool strips in the scene view, built as interface modules (6.18) | Missing | |
| Debug view modes | Scene view Draw Modes | View Modes, Show Flags | Every debug view of the renderer in the scene view (6.18) | Missing | |
| Handles drawn from code | Gizmos and Handles | Component visualizers | Debug drawing from game code; edit-phase systems draw handles (6.20) | Missing | |
| Editor tool modes | EditorTool, tool contexts | Level Editor Modes | Tools are views and scene-view tools registered by name (6.18) | Missing | |
| Placing objects | GameObject menu, drag from the Project window | Place Actors panel | Drag patterns and assets from the content browser; create actions in the finder (6.18) | Missing | |
| Grouping and merging objects | - | Grouping Actors, Merging Actors | Group a selection under a parent; merge meshes into one asset (6.18, new) | Missing | |
| Saved states of a scene | - | Level Snapshots | Named snapshots of the authoring world with filtered restore (6.2, new) | Missing | |
| Scene variants | - | Variant Manager, Switch Actor | Pattern variants; named variant sets switched by an action or at run time (6.2, new for sets) | Missing | |
| Editor layers | Layers, Tags and Layers settings | Layers panel | Layers as tag components, with a view to show, hide and lock them (6.18, new) | Missing | |
| Presets | Presets, Preset Manager | - | Presets for import settings and components, with defaults by folder (6.17, new) | Missing | |
| Scene templates | Scene Templates | Level templates | New-scene templates in the hub and in the create action (6.18, new) | Missing | |
| Statistics overlay | Rendering Statistics window | Stat commands in the viewport | Frame time and draw count overlay fed by the profiler (6.20) | Missing | |

## Editor: extension and automation

| Feature | Unity 6 | Unreal 5 | Lathe | State | Proof |
| --- | --- | --- | --- | --- | --- |
| Custom editor windows | EditorWindow with UI Toolkit or IMGUI | Slate editor windows, Editor Utility Widgets | Views are interface modules; game modules register their own (3.5, 6.18) | Missing | |
| Custom inspectors | Custom Editors, Property Drawers | Details Panel Customizations | Field attributes shape the inspector; a type may register a custom drawer (5, 6.18) | Missing | |
| Custom scene tools | EditorTool, custom overlays | Scriptable Tools, custom editor modes | Scene-view tools registered by modules (3.5, 6.18) | Missing | |
| Menu and action extension | MenuItem, shortcut attributes | Tool Menus, Scripted Actions | Modules add actions to the registry; menus, shortcuts and tools follow from the definition (3.4) | Missing | |
| Editor scripting | Editor scripts in C# | Editor Utility Blueprints | Any action as one line in a script file (3.4) | Missing | |
| Python editor scripting | Python Scripting | Python Editor Script Plugin | Every action is a command and an MCP tool, so any language can drive the editor; no Python runtime is linked (3.4, 6.19) | Missing | |
| Remote control of the editor | - | Remote Control API over HTTP and WebSocket, presets, web application | The MCP server, on standard input and output or a socket; remote attach (6.19, 6.18) | Missing | |
| Code run when the editor starts | InitializeOnLoad | Running Blueprints at Editor Startup | Edit-phase systems in modules run when a project opens (5, new) | Missing | |
| Package manager | Package Manager, scoped registries, Git dependencies | Plugins, Plugin Browser | Modules as packages: a manifest with versions, fetched from a folder or a git address (5, new) | Missing | |
| Package authoring | Package development, asset packages | Plugin authoring, content packs | A module and its content exported as one pack (5, 6.17, new) | Missing | |
| Editor coroutines | Editor Coroutines | - | Coroutines for frame-side sequences also run in the editor (5) | Missing | |
| Finder extension | Custom search providers | - | Modules register finder sources (6.18, new) | Missing | |
| Editor without a window | Batch mode, no-graphics mode | Unattended mode, commandlets | The editor runs with no window for agents and scripts; watch mode shows what they do (6.19) | Missing | |

## Programming model

| Feature | Unity 6 | Unreal 5 | Lathe | State | Proof |
| --- | --- | --- | --- | --- | --- |
| Native gameplay code | Native plug-ins | C++ gameplay classes | Game code is C++ against `sdk/lathe.h`, run directly over the engine's arrays (5) | Missing | |
| Managed scripting | C# scripts on Mono or IL2CPP | - | No script layer by design: native C++ with live code gives the same edit-and-run loop (5) | Missing | |
| Visual scripting | Visual Scripting: Script Graphs, State Graphs | Blueprints Visual Scripting | Wiring: graphs that generate the same C++ a developer would write (5) | Missing | |
| Graph libraries and macros | Subgraphs | Blueprint Function Libraries, Macro Libraries, Blueprint Interfaces | Wiring subgraphs shared between modules (5) | Missing | |
| Graph debugging | Live graph values in Play mode | Blueprint Debugger | Wiring graphs show live values; breakpoints map to the generated C++ (5) | Missing | |
| Components on objects | MonoBehaviour, components | Actor Components | Components are plain structs; behaviors give the per-object style (3.1, 5) | Missing | |
| Data-only assets | ScriptableObject | Data Assets, Primary Data Assets | Reflected structs saved as assets and read as resources (5, 6.17) | Missing | |
| Entity component system | Entities | MassEntity | The world itself: entities in chunks, systems over arrays (3.1, 6.2) | Missing | |
| Queries over entities | EntityQuery | Mass entity queries | Queries compiled from system signatures with change filters (6.2) | Missing | |
| Job system | C# Job System | Tasks System | Work-stealing jobs, parallel loops, fixed merge order (6.1) | Missing | |
| Automatic threading of game code | Entities system scheduling | Mass processors | Systems are scheduled across cores from what their signatures read and write (5) | Missing | |
| High-performance compiled code | Burst | - | Game code is native clang code, whole-program optimized when shipped (5) | Missing | |
| Reflection | C# reflection, Unity Properties | Reflection System: UCLASS, UPROPERTY, UFUNCTION, Unreal Header Tool | Reflection generator over attributes; no macros in user code (5) | Missing | |
| Field attributes | SerializeField, Range, Tooltip and others | Property and metadata specifiers | Field attributes for ranges, units, tips, replication, save and rename history (5) | Missing | |
| Object serialization | Script serialization | UObject serialization | World chunks written and read with field-by-field migration (3.1) | Missing | |
| Memory management for game objects | Garbage collector, incremental collection | Garbage collection, smart pointer library | No collector: the engine owns all state in chunks; ids carry a generation (3.1, 6.2) | Missing | |
| Object references | Object references, instance ids | Object pointers, weak and soft references | Entity links and asset handles that survive a copy; a link to a dead entity reads as none (3.1) | Missing | |
| Events and delegates | UnityEvent, C# events, SendMessage | Delegates, Event Dispatchers | Typed event queues read in a fixed order (6.2) | Missing | |
| Update order | Event function execution order, Script Execution Order | Tick groups, Actor Ticking | Schedule: phases, declared before and after, order by data use (6.2) | Missing | |
| Custom main loop | PlayerLoop | - | Phases and the system graph are data a module can extend (6.2) | Missing | |
| Fixed time step | FixedUpdate, Time settings | Fixed tick, Physics Sub-Stepping | Two clocks: a fixed tick and a per-frame clock that interpolates (3.2) | Missing | |
| Time scale and pause | Time.timeScale | Time dilation, pause | Tick rate, pause and time scale are per world (3.2, new for time scale) | Missing | |
| Coroutines | Coroutines | Latent actions | Coroutines on the frame side; timers and state machines on the tick side (5, 6.2) | Missing | |
| Asynchronous code | Awaitable | Tasks, async loading | Jobs with fibers for waits (6.1) | Missing | |
| Timers | Invoke, InvokeRepeating | Gameplay Timers | Timers that save and rewind with the world (6.2) | Missing | |
| Value-over-time graphs | - | Blueprint Timelines | Property clips played by the animation system (6.8) | Missing | |
| One-per-world services | - | Programming Subsystems, Game Instance | Resources: one instance per world, kept across scene loads (5) | Missing | |
| Code modules | Assembly definitions | Modules | A game is a set of modules: DLLs in development, one executable when shipped (5) | Missing | |
| Build tool for game code | Script compilation pipeline | UnrealBuildTool | `lathe build`: generator, clang and lld, changed files only (5) | Missing | |
| IDE support | Visual Studio, Rider and VS Code integration | Visual Studio, Rider, VS Code and Xcode setup, UnrealVS | `compile_commands.json`, a Visual Studio project and debugger settings (5) | Missing | |
| New code from templates | Script templates | C++ Class Wizard | `lathe new component`, `system`, `behavior`, `module` (5) | Missing | |
| Code reload while running | Domain reload, Hot Reload of scripts in Play mode | Live Coding, Hot Reload | Live code: a one-file change runs in under a second with state kept (5) | Missing | |
| Compile errors in the editor | Console errors, Safe Mode | Compiler Results, Live Coding log | Code errors view with jump to the developer's editor; old code keeps running (5, 6.18) | Missing | |
| Debugging game code | C# debugging | C++ debugging, Blueprint Debugger | The developer's native debugger; rewind as a debugger (5, 6.2) | Missing | |
| Build flags and symbols | Scripting symbols, conditional compilation | Build configurations, target rules | Flags per module and per target in the project file (5, new) | Missing | |
| Unused code removal | Managed code stripping | Linker dead stripping | Whole-program link drops unused code (5) | Missing | |
| Code analysis | Roslyn analyzers, source generators | Static Code Analysis, Include What You Use, Clang Sanitizers | The generator's checks on components and systems; clang analyzers and sanitizers on development builds (5, new) | Missing | |
| Standard library use | .NET class libraries | C++ standard library, limited | Off by default; a module can opt in and gives up the fast build and identical tick for its own code (5) | Missing | |
| Settings files | ProjectSettings assets | Configuration Files | Settings as text files per project and per user (6.1, 6.20) | Missing | |
| Console variables | - | Console Variables and Commands | Console commands and settings, in editor and game (6.20) | Missing | |
| Logging | Debug.Log, Unity Logging, log files | UE_LOG, log categories | Log with categories and levels, to the console view and a file (6.20, new) | Missing | |
| Assertions | Debug.Assert, Assertions | Asserts: check, verify, ensure | Errors are values; a failing system is reported with its entity and field and the tick continues or pauses (5) | Missing | |
| Asset references in code | Direct references, AssetReference | Hard and soft object references, TSubclassOf | Asset handles by id; a handle is valid at once and the data arrives when read (6.17) | Missing | |
| Asynchronous asset loading | Addressables async loading, Resources.LoadAsync | Asynchronous Asset Loading | Async reads on jobs; handles are counted and unloaded after a grace time (6.1, 6.17) | Missing | |
| Asynchronous scene loading | SceneManager.LoadSceneAsync | Asynchronous Level Loading | Several scenes loaded at once; scene streaming (6.2, 6.15) | Missing | |
| Renames that keep data | FormerlySerializedAs | Core Redirects | Rename history attribute on fields and types (5) | Missing | |
| Data validation | OnValidate | Data Validation | Validation rules in the asset database (6.17) | Missing | |
| Web requests | UnityWebRequest | HTTP module | HTTP client on Lathe's own sockets and encryption (6.1, 6.14, new) | Missing | |
| Random numbers | Random | Random streams | Seeded random streams per system (3.2) | Missing | |
| Native plug-ins and outside libraries | Native plug-ins, managed plug-ins | Third-Party Libraries | A module may link outside libraries by opting in. Run-time library loading exists today; the module loader does not (5) | Partial | `library_opens_and_finds_symbols` |
| Code per scene | Scene scripts | Level Blueprint | Systems limited to one scene by a scene tag (6.2, new) | Missing | |
| Code that builds objects at edit time | ExecuteAlways, OnValidate | Construction Script | Edit-phase systems rebuild a pattern from its fields (5, new) | Missing | |

## Core runtime

| Feature | Unity 6 | Unreal 5 | Lathe | State | Proof |
| --- | --- | --- | --- | --- | --- |
| Memory allocators | Native memory allocators | Memory allocators | Page source and a general allocator are built; arenas and pools are not (6.1) | Partial | `memory_slots_cover_every_size`, `memory_blocks_keep_their_bytes` |
| Memory tracking by tag | Memory Profiler counters | Low-Level Memory Tracker | Tags with counts are built; budgets per tag are not (6.1) | Partial | `memory_counts_follow_use` |
| Leak detection | Native leak detection | Memory leak tracking | Every self-test is checked for memory it left behind; the leak report at exit is not built (6.1) | Partial | The runner, on every run |
| Containers | Collections | TArray, TMap, TSet | Lists are built; maps, sets, rings and sparse sets are not (6.1) | Partial | `list_grows_and_keeps_order`, `list_inserts_and_removes`, `list_runs_constructors_and_destructors` |
| Strings and encodings | string, FixedString | FString, FName, FText, Character Encoding | UTF-8 text, UTF-16 conversion and a formatting writer are built; string ids, paths and number parsing are not (6.1) | Partial | `text_compares_and_searches`, `utf8_reads_and_writes_every_length`, `utf8_rejects_bad_bytes`, `wide_text_round_trips`, `writer_formats_numbers` |
| Math library | Mathematics | Core math types | Scalar functions are built (rounding, min and max, lerp, exact fmod and remainder, stepping, saturating conversions); vectors, matrices, quaternions, fixed point, SIMD and own sin, cos, exp, log and pow are not (6.1) | Partial | `scalar_rounding_matches_whole_number_arithmetic`, `scalar_fmod_is_exact`, `scalar_remainder_rounds_the_quotient_to_even`, `scalar_integer_conversions_saturate` |
| Checksums and hashes | Hash128 | CRC, SHA-1, fast hashes | CRC-32, CRC-32C, Adler-32, SHA-1, SHA-256 and SHA-512 are built; a fast content hash is not (6.1) | Partial | `crc32_matches_the_published_check_values`, `crc32c_matches_the_rfc_3720_vectors`, `sha1_matches_the_fips_vectors`, `sha256_matches_the_fips_vectors`, `sha512_matches_the_fips_vectors` |
| Base64 and hex text | .NET Convert | FBase64, hex helpers | Base64 in standard, URL and bare forms; hex (6.1) | Done | `base64_matches_the_rfc_4648_vectors`, `base64_url_and_bare_forms`, `base64_rejects_malformed_text`, `hex_round_trips_and_rejects_bad_digits` |
| Compression | LZ4 and LZMA | Oodle Data, zlib | Lathe's own codecs: a fast one for loading and a strong one for packs (6.1) | Missing | |
| File access | File APIs, async read manager | Platform file layer, pak mounting | Async reads, a mount table of loose files and packs, file watching, memory mapping (6.1) | Missing | |
| JSON | JsonUtility, JSON serialization | Json module | JSON reader and writer; reflected structs to and from JSON (6.1) | Missing | |
| CSV, XML and INI | TextAsset parsing | CSV and XML parsers, config files | CSV, XML and INI readers and writers (6.1) | Missing | |
| Unicode data | .NET globalization | ICU | Categories, case, normalization, line breaking, bidirectional text (6.1) | Missing | |
| Windows and display modes | Screen, full-screen modes | Game User Settings, window modes | Fullscreen, borderless, several monitors, DPI (6.1) | Missing | |
| Cursor, clipboard and drag and drop | Cursor, clipboard access | Platform cursor and clipboard | Cursor, clipboard, drag and drop from the system (6.1) | Missing | |
| Text input from the system | IME | IME | IME support in the window layer and the text field (6.1) | Missing | |
| Sockets | Unity Transport, .NET sockets | Sockets module | UDP and TCP, IPv4 and IPv6 (6.1) | Missing | |
| Sound device access | Audio output and input devices | Audio device layer | Output and input streams on WASAPI with device lists and change notices are built; other systems come with their host layers (6.1) | Partial | `sound_devices_list_with_names_and_formats`, `sound_output_asks_for_frames_while_running`, `sound_open_refuses_unknown_devices` |
| Threads and locks | Thread APIs, job worker threads | Threading: FRunnable, critical sections, events | Threads with names, priorities and core pinning; locks, reader-writer locks, semaphores, events, address waits and per-thread storage (6.1) | Done | `threads_start_run_and_join`, `locks_keep_a_count_exact_under_contention`, `shared_locks_let_readers_in_together_and_writers_alone`, `address_waits_sleep_until_the_value_changes` |
| Player command-line arguments | Player command line arguments | Command-Line Arguments | Arguments are split and read today; each switch arrives with its feature (6.1) | Partial | `arguments_split_like_windows` |
| Clock | Time, real time since startup | Platform time | Monotonic clock in the host layer (6.1) | Done | `clock_moves_forward` |

## Scenes, objects and patterns

| Feature | Unity 6 | Unreal 5 | Lathe | State | Proof |
| --- | --- | --- | --- | --- | --- |
| Objects in a scene | GameObjects | Actors | Entities: generation-checked ids with components in chunks (6.2) | Missing | |
| Transforms and hierarchy | Transform, parenting | Scene Components, attachment | Parent and child links, 2D and 3D transforms, 64-bit positions (6.2) | Missing | |
| Static and movable objects | Static GameObjects | Actor Mobility: Static, Stationary, Movable | Mobility tags read by baking, batching and navigation (6.2, 6.5, new) | Missing | |
| Turning objects off | Deactivate GameObjects | Hidden and disabled Actors | A disabled tag that queries skip by default (6.2, new) | Missing | |
| Tags | Tags | Actor Tags | Tag components; named tags in the abilities kit (6.2, 6.16) | Missing | |
| Layers and masks | Layers, LayerMask | Collision channels, Lighting Channels | Layers with a filter matrix for physics, drawing and lights (6.9, 6.5) | Missing | |
| Built-in shapes | Primitive and placeholder objects | Basic shapes | Shape meshes and placeholder sprites made by code (6.5, 6.4) | Missing | |
| Constraint components | Aim, Look At, Parent, Position, Rotation and Scale Constraints | Attachment rules, constraints in Sequencer | Constraint components solved with the hierarchy (6.2, 6.8, new) | Missing | |
| Reusable object trees | Prefabs | Blueprint Classes, Level Instances | Patterns (6.2) | Missing | |
| Nesting | Nested prefabs | Child Actor Component, nested Level Instances | Patterns nested in patterns (6.2) | Missing | |
| Variants | Prefab variants | Blueprint child classes | Pattern variants (6.2) | Missing | |
| Per-instance overrides | Prefab overrides, apply and revert | Instance-editable properties | Per-instance overrides with apply and revert (6.2) | Missing | |
| Creating objects at run time | Instantiate | Spawning Actors | Patterns spawned through deferred commands in a fixed order (6.2) | Missing | |
| Reuse of object memory | ObjectPool | - | Rows stay packed in chunks and ids are reused in a fixed order; add and remove without stalls (6.2) | Missing | |
| Scenes | Scenes | Levels | Scenes as text files with stable ids and stable ordering (6.2) | Missing | |
| Several scenes at once | Multi-scene editing, additive loading | Sublevels, Managing Multiple Levels | Several scenes loaded at once (6.2) | Missing | |
| Text scene files | Text-based scene files (UnityYAML) | - | The lines format: one fact per line, shortest exact numbers (6.2) | Missing | |
| One file per object | - | One File Per Actor | A scene can be stored as one file per entity tree so two people rarely touch the same file (6.2, new) | Missing | |
| Per-scene settings | Lighting and scene settings | World Settings | Per-scene resources (5, 6.2) | Missing | |
| Start scene | Scene list in Build Profiles | Default maps | Start scene in the project settings (6.17) | Missing | |
| Scene inside a scene | Additive scenes, prefabs of scenes | Level Instances, Packed Level Actors | Nested scenes, drawn and simulated at any scale (6.15) | Missing | |
| Changing scene and keeping objects | DontDestroyOnLoad | Seamless travel | Scene changes that keep chosen entities and all resources (6.2, new) | Missing | |
| Saved games | - | SaveGame objects | World chunks saved and loaded with migration; save slots in the items and saves kit (3.1, 6.16) | Missing | |
| Player preferences | PlayerPrefs | Game User Settings | Settings saved per user (6.20) | Missing | |

## Asset pipeline

| Feature | Unity 6 | Unreal 5 | Lathe | State | Proof |
| --- | --- | --- | --- | --- | --- |
| Asset database | Asset Database | Asset Registry | Database of ids, kinds and dependencies, kept current by the file watcher (6.17) | Missing | |
| Asset identity files | .meta files | Asset metadata, registry tags | A sidecar per source file with a permanent id and import settings (6.17) | Missing | |
| Import framework | Asset importers | Interchange Framework | One importer per format and one cooker per kind, all written here (6.17) | Missing | |
| Custom importers | ScriptedImporter, AssetPostprocessor | Interchange pipelines | Modules register importers and asset kinds (6.17) | Missing | |
| Automatic reimport | Asset Database refresh | Reimporting Assets Automatically | File watching re-imports and hot reloads on change (6.1, 6.17) | Missing | |
| Repeatable imports | Asset import determinism | - | Cooking the same inputs twice gives the same bytes (6.17) | Missing | |
| Import activity | Import Activity window | - | Cook log view: time, cache hits and dependencies per asset (6.17, new) | Missing | |
| Local import cache | Library folder, Asset Pipeline cache | Derived Data Cache | Cache of cooked blobs addressed by hash (6.17) | Missing | |
| Shared cache server | Unity Accelerator | Shared and Cloud Derived Data Cache, Zen Storage Server | A shared cache folder; a cache server in `servers` (6.17, new for the server) | Missing | |
| Dependency viewer | Dependency search | Reference Viewer | Reference viewer (6.17) | Missing | |
| Size audit | Build report | Size Map, Asset Audit | Size report per asset and per pack with each ship (6.17) | Missing | |
| Moving and replacing assets | GUID-based moves | Redirectors, Consolidating Assets | Assets are referred to by id, so moves and renames are free; a replace-references action (6.17, new for replace) | Missing | |
| Moving assets between projects | Asset packages | Migrating Assets | Export a selection with its dependencies as a pack another project imports (6.17, new) | Missing | |
| Asset metadata | Labels, user data | Asset Metadata | Labels and key-value notes in the sidecar (6.17, new) | Missing | |
| Loading assets by address | Addressables, Resources | Asset Manager, Primary Assets | Assets asked for by id or name; loaded from the cache in development and from packs when shipped (6.17) | Missing | |
| Content bundles | AssetBundles | Pak files, IoStore containers | Packs: cooked blobs in independently decodable blocks, in streaming order (6.17) | Missing | |
| Content downloaded after install | Addressables remote content | ChunkDownloader | Packs fetched over HTTP from any host, checked by hash and mounted (6.17, new for the download) | Missing | |
| Extra content and patches | Addressables content update | Patching and DLC | Packs mounted over each other; binary patches computed block by block (6.17) | Missing | |
| Hot reload of assets | Automatic refresh in the Editor | Reimport while the editor runs | Every asset kind reloads in the editor and in a running game, also over the network (6.17) | Missing | |
| Thumbnails | Asset previews | Thumbnails | Live thumbnails drawn by the renderer (6.18) | Missing | |
| Validation of content | - | Data Validation, Map Check | Validation rules in the database, run on save and before a ship (6.17) | Missing | |
| Large files outside the repository | Git LFS support, Unity Version Control | Virtual Assets | Large source files stored by hash beside the repository and fetched on need (6.17, new) | Missing | |
| Version upgrades of asset data | Serialized version upgrade | Versioning of Assets and Packages | Type records travel with the data; changed layouts convert field by field (3.1) | Missing | |
| Text and binary data assets | Text assets | File assets | Data table and text table kinds, plus kinds a game registers (6.17) | Missing | |
| Live link to a modeling tool | - | Send to Unreal, Live Link for content tools | Kiln link: a model saved in Kiln updates in the editor and in a running game (6.17) | Missing | |
| Asset store | Unity Asset Store | Fab | Later: a store is a paid outside service, not engine code | Later | |
| Scanned asset library | - | Quixel Bridge | Later: an outside content service | Later | |
| Cloud asset management | Asset Manager | - | Later: a paid outside service | Later | |

## Import and export formats

| Feature | Unity 6 | Unreal 5 | Lathe | State | Proof |
| --- | --- | --- | --- | --- | --- |
| FBX import | FBX model import | FBX Content Pipeline: static, skeletal, animation, morph, material, scene | FBX reader for meshes, skeletons, clips, morphs and materials (6.17) | Missing | |
| FBX export | FBX Exporter | FBX export | FBX writer (6.17, new) | Missing | |
| glTF import | glTFast package | glTF import | glTF and GLB reader (6.17) | Missing | |
| glTF export | glTFast export | glTF Exporter | glTF and GLB writer (6.17, new) | Missing | |
| OBJ | OBJ import | OBJ import | OBJ reader (6.17) | Missing | |
| COLLADA, 3DS, DXF | .dae, .3ds, .dxf import | - | COLLADA, 3DS and DXF readers (6.17, new) | Missing | |
| Files of modeling tools | .blend, .max, .ma through the installed tool | - | Not read directly: Kiln through the Kiln link, other tools through FBX, glTF and USD (6.17) | Missing | |
| SketchUp | SketchUp import | Datasmith for SketchUp | Read through COLLADA and glTF exports; the SKP format itself is closed (6.17, new) | Missing | |
| Alembic | Alembic | Alembic File Importer, Geometry Cache | Alembic reader for baked geometry, point caches and hair curves (6.17, new) | Missing | |
| Universal Scene Description | USD Importer and Exporter packages | USD Stage, USD import and export | USD reader and writer for text and binary layers (6.17, new) | Missing | |
| CAD and building data | Pixyz (paid) | Datasmith | Readers for the open formats STEP, IGES and IFC with Lathe's own tessellator; closed formats through those exports (6.17, new) | Missing | |
| Import cleanup rules | AssetPostprocessor | Dataprep | Import rules that rename, merge, simplify and tag on the way in (6.17, new) | Missing | |
| MaterialX | - | MaterialX | MaterialX documents read into the material graph (6.5, new) | Missing | |
| Measured materials | - | X-Rite AxF | Read through MaterialX and texture sets; the AxF format itself is closed (6.5, new) | Missing | |
| Tree files | SpeedTree import | SpeedTree import | Lathe's own tree maker; SpeedTree models through their FBX export (6.7, new) | Missing | |
| Common image formats | PNG, JPEG, TGA, BMP, GIF, PSD, EXR, HDR | PNG, JPEG, TGA, BMP, PSD, EXR, HDR, DDS | PNG, JPEG, TGA, BMP, GIF, WebP, PSD, EXR, HDR, DDS and KTX2, read by own code (6.17) | Missing | |
| Further image formats | TIFF, IFF, PICT | TIFF, PCX | TIFF, IFF, PICT and PCX readers (6.17, new) | Missing | |
| Layered image files | 2D PSD Importer | - | PSD with layers kept as separate sprites (6.17) | Missing | |
| Pixel art tool files | 2D Aseprite Importer | - | Aseprite reader: frames, layers, tags, slices (6.17) | Missing | |
| Sprite sheet and tile map files | - | Paper 2D import of sprite sheet JSON and Tiled maps | Tiled, LDtk and sprite sheet JSON readers (6.17) | Missing | |
| Sound files | WAV, AIFF, MP3, Ogg Vorbis | WAV, AIFF, FLAC, Ogg Vorbis, Opus | WAV, FLAC, Vorbis, Opus, MP3 and ADPCM; AIFF added (6.10, new for AIFF) | Missing | |
| Tracker music | Tracker Modules: MOD, IT, S3M, XM | - | MOD, XM and IT; S3M added (6.10, new for S3M) | Missing | |
| MIDI files | - | MIDI file import in Harmonix | MIDI with SF2 instruments (6.10) | Missing | |
| Fonts | TTF, OTF | TTF, OTF | Own TrueType and OpenType reader (6.4, 6.17) | Missing | |
| Terrain height images | RAW heightmap import and export | Heightmap import and export | 16-bit PNG and RAW height images in and out of terrain (6.5, new) | Missing | |
| Point clouds | - | LiDAR Point Cloud Plugin | PLY, LAS and XYZ point clouds, drawn with the splat path (6.5, 6.17, new for LAS and XYZ) | Missing | |
| Gaussian splats | - | Gaussian Splats | Gaussian splat import and drawing (6.5) | Missing | |
| Volume files | - | OpenVDB import to Sparse Volume Textures | OpenVDB reader into sparse volumes (6.5, new) | Missing | |
| Light profile files | IES importer | IES Light Profiles | IES reader for light profiles (6.5) | Missing | |
| Data tables | - | CSV and JSON import to Data Tables | CSV, JSON and XML into data tables bound to reflected structs (6.17) | Missing | |
| Projects of the other engine | - | - | Unity import: scenes, prefabs, materials, meshes, textures and sound from text-serialized projects (6.17) | Missing | |
| Unreal asset files | - | .uasset and .umap | Later: a closed binary format | Later | |

## 2D

| Feature | Unity 6 | Unreal 5 | Lathe | State | Proof |
| --- | --- | --- | --- | --- | --- |
| 2D projects | 2D project mode | Paper 2D | A 2D game is a scene with an orthographic camera and flat content, not a separate mode (3.3) | Missing | |
| Sprites | Sprite Renderer | Paper 2D Sprites | Batched and instanced sprites with flip, tint and custom shaders (6.4) | Missing | |
| Sprite editing | Sprite Editor | Paper 2D Sprite Editor | Sprite editor: cut sheets, pivots, borders, shapes (6.18) | Missing | |
| 9-slice | 9-slicing | Box draw mode | 9-slice and tiled sprites (6.4) | Missing | |
| Atlases | Sprite Atlas | Sprite sheets | Atlases built at cook time (6.4) | Missing | |
| Draw order | Sorting Layers, Sorting Group, 2D render order | Translucency sort priority | Sorting by layer, axis or depth (6.4) | Missing | |
| Sprite masks | Sprite Mask | - | Masks through the stencil (6.4, new) | Missing | |
| Normal and mask maps on sprites | Secondary Textures | Sprite materials with normal maps | Normal and height maps on sprites (6.4) | Missing | |
| Tight sprite meshes | Custom Outline | Sprite render geometry | Sprite outlines trimmed to meshes at cook time (6.4, new) | Missing | |
| Sprite collision shapes | Custom Physics Shape | Sprite Collision | Per-frame collision shapes (6.4) | Missing | |
| Attachment points on sprites | - | Sprite Sockets | Per-frame pivots and named points (6.4) | Missing | |
| Frame animation | Sprite animation clips | Paper 2D Flipbooks | Frame clips with tags and events, blends between clips (6.4) | Missing | |
| Bones in 2D | 2D Animation: bones, weights, mesh deformation | - | 2D skeletons, mesh deformation and weights with a rig editor (6.4) | Missing | |
| 2D inverse kinematics | 2D IK | - | IK in the 2D rig (6.4) | Missing | |
| Swappable sprite sets | Sprite Library, Sprite Resolver | - | Skins and attachments (6.4) | Missing | |
| Characters from layered art | 2D PSD Importer character rig | - | PSD layers become the parts of a 2D rig (6.4, 6.17) | Missing | |
| Shapes along a curve | 2D SpriteShape | - | Sprite strips and filled shapes along splines, with collision (6.4, 6.15, new) | Missing | |
| Tile maps | Tilemap, Tile Palette | Paper 2D Tile Sets and Tile Maps | Square tile maps in chunks with layers of real depth (6.4) | Missing | |
| Isometric and hexagonal maps | Isometric and Hexagonal Tilemaps | Isometric and hexagonal Tile Maps | Isometric and hexagonal maps (6.4) | Missing | |
| Rule tiles and animated tiles | 2D Tilemap Extras | - | Auto-tiling rules and animated tiles (6.4) | Missing | |
| Coded tiles and brushes | Scriptable Tiles, Scriptable Brushes, Brush Picks | - | Tile behaviors and brushes from modules; saved brush picks in the tile painter (6.4, 6.18, new) | Missing | |
| Tile collision | Tilemap Collider 2D, Composite Collider 2D | Tile collision | Tile collision merged into chains; tile navigation (6.4) | Missing | |
| 2D rigid bodies | Rigidbody 2D | Paper 2D physics on a plane | 2D bodies on the shared deterministic solver (6.9) | Missing | |
| 2D collision shapes | Circle, Box, Polygon, Edge, Capsule, Composite and Custom Collider 2D | - | Circle, capsule, polygon and chain shapes (6.9) | Missing | |
| 2D joints | Distance, Fixed, Friction, Hinge, Relative, Slider, Spring, Target and Wheel Joint 2D | - | The joint set in 2D form, with friction, relative and target joints added (6.9, new for those three) | Missing | |
| 2D force zones | Area, Buoyancy, Point, Platform and Surface Effector 2D | - | Force zones: area, point, buoyancy and surface; one-way platforms (6.9, new) | Missing | |
| 2D lights | Light 2D | - | Point, spot, area and sun lights on sprites (6.4) | Missing | |
| 2D shadows | Shadow Caster 2D | - | Soft shadows from occluder shapes (6.4) | Missing | |
| Pixel-exact camera | Pixel Perfect Camera | - | Pixel-perfect camera with smooth sub-pixel scrolling (6.4) | Missing | |
| 2D renderer | 2D Renderer in URP | - | The one renderer: flats share lights, depth and post effects with 3D (3.3, 6.6) | Missing | |
| Vector art | Vector drawing in UI Toolkit | - | Filled and stroked paths with gradients at any zoom; vector animation (6.4) | Missing | |
| 2D starter content | 2D templates and samples | Paper 2D templates | Platformer and top-down kits (6.16) | Missing | |

## Cameras

| Feature | Unity 6 | Unreal 5 | Lathe | State | Proof |
| --- | --- | --- | --- | --- | --- |
| Cameras | Camera component | Camera Component, Camera Actor | Camera components; any number of views (6.5) | Missing | |
| Projections | Perspective, orthographic, oblique | Perspective, Orthographic Camera | Perspective, orthographic and off-axis projections (6.5) | Missing | |
| Physical camera | Physical Camera: sensor, lens shift, gate fit | Cine Camera Actor: filmback, lens | Sensor size, focal length, aperture and gate fit on the camera (6.5, new) | Missing | |
| Camera layers | Camera stacking | - | Views drawn over each other in a set order (6.5) | Missing | |
| Split screen | Viewport rectangles | Local multiplayer split screen | Split screen with split lines that move (6.5) | Missing | |
| Several monitors | Multi-display | Several game windows | Views on several monitors (6.1, 6.5) | Missing | |
| Render to texture | Render Texture | Scene Capture 2D, Render Targets | Views that draw into a texture (6.5) | Missing | |
| Cube captures | Camera.RenderToCubemap | Scene Capture Cube | Six-sided captures of a view (6.5, new) | Missing | |
| Depth and motion outputs | Depth and motion vector textures | Scene textures | Frame graph targets that materials and passes can read (6.3) | Missing | |
| Camera rig system | Cinemachine | Gameplay Camera System | Cameras kit (6.16) | Missing | |
| Follow and orbit rigs | Cinemachine follow, orbital and third-person rigs | Spring Arm Component | Follow, orbit, shoulder and top-down rigs (6.16) | Missing | |
| Blends and priorities | Cinemachine Brain blends | View target blends, Camera Manager | Blends between rigs by priority (6.16) | Missing | |
| Camera shake | Cinemachine Impulse | Camera Shakes | Shake as authored curves (6.16) | Missing | |
| Camera collision | Cinemachine Deoccluder and Decollider | Spring Arm probe | Rig collision against the scene (6.16) | Missing | |
| Rails and cranes | Cinemachine Spline Dolly | Camera Rig Rail, Camera Rig Crane | Rail rigs on splines (6.16) | Missing | |
| 2D framing | Cinemachine Confiner 2D, Target Group | - | 2D rig with rooms, limits and group framing (6.16) | Missing | |
| First-person view layer | - | First Person Rendering | A first-person layer with its own field of view and depth range (6.5, new) | Missing | |