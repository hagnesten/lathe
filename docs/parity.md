# Parity

Every feature area of Unity 6 and Unreal Engine 5, row by row, with Lathe's answer to each. The rows follow the table of contents of the Unity 6 Manual, the Unity package list, the High Definition Render Pipeline manual and the table of contents of the Unreal Engine 5 documentation. Lathe is finished only when no row here is Partial or Missing.

Sources, as checked on 2026-12-18: the Unity 6 Manual's top-level contents were read from docs.unity.com. The Unreal Engine 5 contents page is drawn by script and could not be read; single Unreal pages could, so the Unreal column comes from those pages and from public knowledge of Unreal Engine 5.6, and has not been checked entry by entry against the live contents.

## States

| State | Meaning |
| --- | --- |
| Done | Built, with its editor view, action, self-test, docs and pictures. Rows below the editor (base and host) need the test and docs only. |
| Partial | Part of it is built and tested. The Lathe column says which part. |
| Missing | Not built yet. |
| Later | Not before 1.0. Allowed only for console platforms (licensed SDKs and dev kits), VR and AR (needs a headset to prove), stores, ads, analytics, cloud builds and other paid outside services (not engine code), Unreal's own binary asset formats (closed), and wiring graphs and the mod script machine (after 1.0). Everything else gets a real answer, and features for hardware this PC lacks are proven by tests that need no hardware. The Lathe column gives the reason. |

How to read a row: `Unity 6` and `Unreal 5` give the feature's name in that engine, or a dash when it has nothing built in. `Lathe` gives the planned answer in the plan's own names, followed by the plan section that covers it; `new` after the section means the plan does not list the feature yet. `Proof` names the self-tests once there are any.

## Summary

| Section | Rows | Done | Partial | Missing | Later |
| --- | --- | --- | --- | --- | --- |
| Editor: shell and views | 51 | 1 | 20 | 30 | 0 |
| Editor: extension and automation | 13 | 0 | 2 | 11 | 0 |
| Programming model | 52 | 0 | 19 | 33 | 0 |
| Core runtime | 22 | 7 | 11 | 4 | 0 |
| Scenes, objects and patterns | 24 | 0 | 8 | 16 | 0 |
| Asset pipeline | 28 | 0 | 0 | 25 | 3 |
| Import and export formats | 32 | 0 | 3 | 28 | 1 |
| 2D | 32 | 0 | 3 | 29 | 0 |
| Cameras | 17 | 0 | 2 | 15 | 0 |
| Rendering | 46 | 0 | 0 | 46 | 0 |
| Lighting | 28 | 0 | 1 | 27 | 0 |
| Materials and shaders | 32 | 0 | 6 | 26 | 0 |
| Post-processing | 13 | 0 | 0 | 13 | 0 |
| Sky, water and volumes | 13 | 0 | 0 | 13 | 0 |
| Terrain and foliage | 15 | 0 | 0 | 15 | 0 |
| World building | 16 | 0 | 0 | 16 | 0 |
| Visual effects | 18 | 0 | 0 | 18 | 0 |
| Animation | 44 | 0 | 0 | 44 | 0 |
| Physics | 30 | 0 | 0 | 30 | 0 |
| Sound | 26 | 0 | 1 | 25 | 0 |
| Video | 10 | 0 | 0 | 10 | 0 |
| Interface | 28 | 0 | 6 | 22 | 0 |
| Input | 20 | 0 | 7 | 13 | 0 |
| AI and navigation | 21 | 0 | 0 | 21 | 0 |
| Gameplay frameworks | 16 | 0 | 2 | 14 | 0 |
| Networking | 28 | 0 | 0 | 26 | 2 |
| Cinematics | 22 | 0 | 0 | 21 | 1 |
| Build and platforms | 30 | 0 | 4 | 21 | 5 |
| Tools and profiling | 18 | 0 | 1 | 16 | 1 |
| Testing | 11 | 0 | 2 | 9 | 0 |
| Languages | 13 | 0 | 0 | 13 | 0 |
| Access | 8 | 0 | 0 | 8 | 0 |
| XR | 8 | 0 | 0 | 0 | 8 |
| Services and collaboration | 14 | 0 | 1 | 3 | 10 |
| Total | 799 | 8 | 99 | 661 | 31 |

## Editor: shell and views

| Feature | Unity 6 | Unreal 5 | Lathe | State | Proof |
| --- | --- | --- | --- | --- | --- |
| Docked window layout | Editor layouts, dockable windows | Dockable tabs, saved layouts | Docked tab views with saved workspaces (6.18). Every view is a tab in a tree of split groups: tabs drag to join a group or split it on any side, gaps drag to size, views close and show, and the arrangement is saved as a named workspace, with 2D and Code built in and the last one kept between runs, all through actions ([manual](manual/workshop.md#views-and-workspaces), picture `docs/media/docking.png`). The Animate, Profile, 3D and Interface workspaces wait for their views | Partial | `docking_moves_views_between_groups`, `docking_splits_and_collapses`, `docking_writes_and_reads_workspaces`, `shell_docks_views_by_dragging_tabs`, `arranging_saves_and_uses_workspaces` |
| Project launcher | Unity Hub | Project Browser, Epic Games Launcher | Project hub with recent projects and templates (6.18). The editor's start page lists the projects opened before, newest first, and the samples, opens one with a click, and makes new ones ([manual](manual/workshop.md#the-start-page), picture `docs/media/start.png`); opening as an action, removing from the list and finding projects on disk are next | Partial | `shell_start_page_opens_and_makes_projects`, `editing_opens_a_project_from_the_start_page`, `project_hub_finds_and_remembers` |
| Project templates | Project templates, Feature sets | Templates, custom templates | Templates in the project hub; any project can be saved as one (6.18). One built-in 2D starter that plays and ships as made ([manual](manual/workshop.md#the-start-page)); more templates and saving a project as one are next | Partial | `project_starter_ships_and_plays`, `shell_start_page_opens_and_makes_projects` |
| Scene tree | Hierarchy window | Outliner | Hierarchy view (6.18). The scene's entities as a tree with an icon each and fold arrows on parents, selected by clicking, searched by name, renamed in place with a double click, moved under another by dragging and back to the top below the rows, with a right-click menu to create a child, rename, move to the top and destroy, all through actions ([manual](manual/workshop.md#the-editor-window)); picking several and reordering among siblings are missing | Partial | `shell_lists_and_inspects_the_scene`, `shell_hierarchy_searches_renames_and_drags` |
| Property editing | Inspector window | Details panel | Inspector built from reflection (6.18). Every component of the selected entity from its type record as a folding section named in title case, each field a name and a control by field type: a box for true and false, a number for each part of a number or vector that can be typed or dragged, the whole drag one undoable step, and a swatch for colors; other values in a field; components added by name and removed ([manual](manual/workshop.md#the-editor-window)); controls from field attributes (ranges, units, tips) are missing | Partial | `shell_lists_and_inspects_the_scene`, `shell_inspector_edits_values`, `shell_inspector_adds_and_removes`, `shell_inspector_checks_and_scrubs` |
| Editing many objects as a table | Multi-object editing in the Inspector | Property Matrix | The inspector edits a whole selection; a table mode with one row per object (6.18, new) | Missing | |
| Asset browser | Project window | Content Browser, Content Drawer | Content browser with live thumbnails (6.18). The Content view shows the game's folders as a folding tree beside the shown folder's tiles, with an icon for each kind and pictures as thumbnails, searches the folder by name, opens folders with a double click, leads back up by its path and lists and shows folders through actions ([manual](manual/workshop.md#the-content-view), picture `docs/media/content.png`); live thumbnails of scenes, dragging content into the scene and the asset database come next | Partial | `content_view_browses_the_game_folder`, `content_actions_list_and_show`, `content_actions_take_folders_from_the_game`, `content_lists_folders_first_with_kinds`, `gui_pictures_show_in_tiles` |
| Asset filters and saved searches | Labels, saved search queries | Filters, Collections, Advanced Search Syntax | Content browser filters, labels, collections and a query syntax (6.18, new) | Missing | |
| Search everything | Unity Search, search providers | Global Asset Picker, Semantic Search | Finder over actions, assets, entities and settings (6.18). Ctrl+K opens the finder over the editor: what is typed finds actions by name, title and keyword with their shortcuts, the scene's entities by name and the game's files by path; picking runs the action, selects the entity or shows the file in the Content view ([manual](manual/workshop.md#the-finder), picture `docs/media/finder.png`). The console's command line also finds and completes actions. Settings are missing, as there are none yet | Partial | `content_finder_finds_actions_entities_and_files`, `registry_finds_actions`, `shell_shortcuts_and_the_console` |
| Reference picking | Object picker, Advanced Object Selector | Asset picker | Asset and entity fields open the finder filtered by kind (6.18) | Missing | |
| Log view | Console window | Output Log, Message Log | Console view (6.18). The Console tab lists every action as the command that ran with its answer, and the code swaps and build problems ([manual](manual/workshop.md#the-editor-window)); log categories, levels and the game's own log are missing | Partial | `shell_shortcuts_and_the_console` |
| Tool bar and status bar | Toolbar, Status bar, Background Tasks window | Level Editor Toolbar, status bar | Menu bar, tool bar and a status bar that shows background work (6.18). A menu bar made from every action's menu place, with shortcuts, dim entries for what cannot run, and entries that finish in the console; a tool row with Create, Undo and Redo, Play, Pause and Step centered and dimmed when they cannot run, and Ship and the workspace; a status bar with the last message, the zoom and the steps; the whole interface zoomed from 50 to 200 percent with Ctrl and the wheel or Ctrl and =, - and 0 ([manual](manual/workshop.md#zoom), picture `docs/media/menus.png`). Background work in the status bar is missing | Partial | `shell_menus_run_actions`, `shell_buttons_run_actions`, `arranging_zooms_the_interface` |
| Shortcut editing | Shortcuts Manager | Keyboard Shortcuts editor | Shortcuts are data on each action and editable (3.4, 6.18). Each action carries its own shortcut, and the editor runs the action whose shortcut is pressed, on the selected entity when it takes one. The Shortcuts view searches the actions, records new keys as they are pressed, refuses keys another action has with the reason, and clears and resets one or all, through `shortcut_set` and `shortcut_reset`; the changed ones are kept in `shortcuts.lines` for the next start ([manual](manual/workshop.md#shortcuts), picture `docs/media/shortcuts.png`). Each action has one shortcut for the whole editor | Done | `keying_sets_saves_and_loads_shortcuts`, `keying_view_edits_shortcuts`, `keying_resets_shortcuts`, `registry_finds_actions`, `shell_shortcuts_and_the_console` |
| Undo history | Undo History window | Undo History panel | Undo and redo from the journal, with a list of transactions (3.1, 6.18). The journal with steps, grouping, undo, redo and the saved point is built ([manual](manual/workshop.md#the-journal)); the history view is missing | Partial | `journal_undoes_and_redoes_every_change`, `journal_groups_a_drag_into_one_step`, `journal_tracks_the_saved_point` |
| Editor preferences | Preferences window | Editor Preferences | Settings view; user settings kept apart from project settings (6.18) | Missing | |
| Project settings | Project Settings window | Project Settings | Project settings are documents edited in the settings view (6.18) | Missing | |
| Themes | Editor theme, Colors preferences | Editor appearance settings | Dark and light themes from one token table (6.12, 6.18). Both themes from one table of tones and sizes, following Windows' light or dark setting by default and live, with `theme_use` and Window and Theme to choose, kept for the next start, are built ([manual](manual/workshop.md#the-editor-window)); colors chosen by the user are missing | Partial | `gui_paints_on_the_reference`, `registry_describes_tools_for_mcp` |
| Color picking | Color picker, HDR color picker, gradient editor | Color Picker | Color field with a picker, HDR values and gradients (6.12) | Missing | |
| Curve editing | Curve editor | Curve Editor, curve assets | Curve fields in the inspector and the animation editor's curve view (6.18) | Missing | |
| Math in number fields | Numeric field expressions | Math expressions in numeric fields | Number fields accept expressions (6.12, new) | Missing | |
| Play in the editor | Play mode | Play In Editor, Simulate In Editor | Play copies the authoring world into a play world; pause, step and rewind (6.18). Play, pause, step and stop on a copy with the scene's modules, played with the keyboard and gamepads through the game's action file, and rewound on a timeline to any tick played, are built ([manual](manual/workshop.md#playing)); changing values while it plays is missing | Partial | `shell_plays_a_copy_of_the_scene`, `shell_plays_with_the_keyboard`, `shell_rewinds_on_the_timeline`, `playing_rewinds_and_plays_on` |
| Fast entry to play | Enter Play Mode options | Play In Editor settings | No reload step: play starts from a snapshot of the authoring world (6.2, 6.18). Play starts from the world's binary form with the modules already loaded; nothing reloads | Partial | `shell_plays_a_copy_of_the_scene` |
| Keeping changes made in play | - | Keep Simulation Changes | Values changed while playing can be kept on request (6.18) | Missing | |
| Game preview | Game view | Play In Editor viewport and window | Game view with resolution and aspect presets (6.18). A game view running the game's own draw systems inside the editor, kept to the project's window shape ([manual](manual/workshop.md#the-editor-window)); resolution and aspect presets to pick from are missing | Partial | `gui_viewports_draw_inside_their_box`, `shell_plays_a_copy_of_the_scene` |
| Device preview | Device Simulator | Mobile Preview, Preview Platform | Device frames in the game view: screen size, safe areas, touch and quality tier (6.18, new) | Missing | |
| Preview on a real device | Unity Remote | Unreal Remote (Remote Session) | Remote attach to a game on another machine: inspect, tweak, profile, reload (6.18) | Missing | |
| Several players in the editor | Multiplayer Play Mode | Play In Editor multiplayer options | Several play worlds as a server and clients with a simulated network (6.18) | Missing | |
| Command-line interface | Command-line arguments, batch mode | Command-line arguments, commandlets | `lathe do <action>` for every action, with or without a window (3.4). `lathe do <scene> <action> name=value` runs any action on a scene file and saves it ([manual](manual/workshop.md#actions)); running against an open editor is missing | Partial | `arguments_split_like_windows`, `registry_runs_commands_as_steps` |
| Version control | Version Control settings, Perforce integration, Unity Version Control | Source Control: Perforce, Subversion, Git and others | Version control view that drives the installed git; other clients through the same provider interface (6.18, new for other clients) | Missing | |
| Diff and merge of scenes | Smart Merge, diff tool support | Unreal Diff Tool | Scenes and patterns are text with stable ids and merge in git; a side-by-side diff view for scenes, patterns and graphs (6.2, 6.18, new for the diff view) | Missing | |
| Crash recovery and autosave | Scene backup after a crash | Recovery Hub, autosave | The journal since the last save is on disk and replayed on restart (6.18) | Missing | |
| In-editor tutorials | Tutorial Framework, Tutorial Authoring Tools | Interactive tutorials | Guided walkthroughs: steps that point at a view and wait for an action to run (3.4, new) | Missing | |
| Editor language | Editor language packs | Editor language setting | Editor text comes from the same string tables games use (6.12, new) | Missing | |
| Scene view | Scene view | Level Editor viewports | 2D and 3D scene views (6.18). The 2D scene view beside the game view: entities as boxes from position, scale and turn, picked with a click ([manual](manual/workshop.md#the-scene-view)); the 3D view is missing | Partial | `shell_scene_view_selects_and_moves` |
| View navigation and bookmarks | Scene view navigation, Scene Camera | Viewport controls, camera bookmarks, World Bookmarks | Fly, orbit and pan controls; camera bookmarks (6.18). 2D pan and zoom about the pointer; in 3D, looking around with the right button, flying with WASD, Q and E (Shift faster), Alt-drag orbit, pan, dolly, click picking and Frame selected on F ([manual](manual/workshop.md#in-3d)), are built; camera bookmarks are missing | Partial | `shell_scene_view_selects_and_moves`, `space_view_orbits_picks_and_moves`, `space_view_flies_and_frames`, `space_boxes_are_hit_by_rays` |
| Transform gizmos | Move, Rotate, Scale, Rect and Transform tools | Transform gizmos | Gizmos for move, rotate, scale and box edit (6.18). In 2D, moving by dragging, a turn handle and corner sizing; in 3D, move arrows, plane squares and a free middle, turn rings, and size knobs on the entity's own axes with even sizing from the middle, picked with W, E and R, Ctrl snapping, one undoable step per drag ([manual](manual/workshop.md#in-3d)), are built; local or world space for move and turn, and box edits of one side, are missing | Partial | `shell_scene_view_selects_and_moves`, `shell_scene_view_turns_and_sizes`, `space_handles_move_turn_and_size` |
| Snapping | Grid snapping, increment snap, vertex snap | Actor Snapping: grid, vertex, surface | Snapping to grid, increments, vertices and surfaces (6.18). With Ctrl held, moves snap to the grid's step, turns to 15 degrees and sizes to quarter units in the 2D view; vertex and surface snapping are missing | Partial | `shell_scene_view_turns_and_sizes` |
| Grids and measuring | Scene view grid | Viewport grid, measure tool | Grids and measuring in game units (6.18). A 2D grid in game units that steps by fives as the view zooms, with the axes marked, is built; measuring is missing | Partial | `shell_scene_view_selects_and_moves` |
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
| Menu and action extension | MenuItem, shortcut attributes | Tool Menus, Scripted Actions | Modules add actions to the registry; menus, shortcuts and tools follow from the definition (3.4). The registry with menus, shortcuts, finder and tools from one definition is built, and the editor's menu bar is drawn from it; adding actions from modules is missing | Partial | `registry_runs_commands_as_steps`, `registry_describes_tools_for_mcp`, `shell_menus_run_actions` |
| Editor scripting | Editor scripts in C# | Editor Utility Blueprints | Any action as one line in a script file (3.4). Every action runs from one command line; running a file of them is missing | Partial | `registry_runs_commands_as_steps` |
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
| Native gameplay code | Native plug-ins | C++ gameplay classes | Game code is C++ against `sdk/lathe.h`, run directly over the engine's arrays (5). Built, and Ember is written this way ([manual](manual/sdk.md)); the shipped single executable is missing | Partial | `driver_builds_loads_and_runs_a_module`, `ember_modules_replay_identically` |
| Managed scripting | C# scripts on Mono or IL2CPP | - | No script layer by design: native C++ with live code gives the same edit-and-run loop (5) | Missing | |
| Visual scripting | Visual Scripting: Script Graphs, State Graphs | Blueprints Visual Scripting | Wiring: graphs that generate the same C++ a developer would write (5) | Missing | |
| Graph libraries and macros | Subgraphs | Blueprint Function Libraries, Macro Libraries, Blueprint Interfaces | Wiring subgraphs shared between modules (5) | Missing | |
| Graph debugging | Live graph values in Play mode | Blueprint Debugger | Wiring graphs show live values; breakpoints map to the generated C++ (5) | Missing | |
| Components on objects | MonoBehaviour, components | Actor Components | Components are plain structs; behaviors give the per-object style (3.1, 5) | Missing | |
| Data-only assets | ScriptableObject | Data Assets, Primary Data Assets | Reflected structs saved as assets and read as resources (5, 6.17) | Missing | |
| Entity component system | Entities | MassEntity | The world itself: entities in chunks, systems over arrays (3.1, 6.2). Type records, entity ids, tables of 16 KB chunks and component changes are built; queries, systems and the schedule are next | Partial | `world_rows_stay_packed_in_chunks`, `world_components_move_between_tables`, `world_entities_reuse_ids_last_freed_first` |
| Queries over entities | EntityQuery | Mass entity queries | Queries compiled from system signatures with change filters (6.2) | Missing | |
| Job system | C# Job System | Tasks System | Work-stealing jobs, parallel loops, fixed merge order (6.1) | Missing | |
| Automatic threading of game code | Entities system scheduling | Mass processors | Systems are scheduled across cores from what their signatures read and write (5) | Missing | |
| High-performance compiled code | Burst | - | Game code is native clang code, whole-program optimized when shipped (5) | Missing | |
| Reflection | C# reflection, Unity Properties | Reflection System: UCLASS, UPROPERTY, UFUNCTION, Unreal Header Tool | Reflection generator over attributes; no macros in user code (5). The reader, the model with its checks and the generated registration are built ([manual](manual/reflect.md)); the editor's use of the type records is missing | Partial | `generator_model_reads_a_module`, `generator_emits_registration_and_glue` |
| Field attributes | SerializeField, Range, Tooltip and others | Property and metadata specifiers | Field attributes for ranges, units, tips, replication, save and rename history (5). Rename history (`was`) works; ranges, units, tips, replication and save are read and checked but not used yet | Partial | `generator_model_reads_a_module`, `live_converts_changed_components` |
| Object serialization | Script serialization | UObject serialization | World chunks written and read with field-by-field migration (3.1). The binary form with migration by field name, and scenes as lines, are built | Partial | `binary_round_trips_a_world`, `binary_converts_changed_layouts`, `scene_lines_round_trip_a_world` |
| Memory management for game objects | Garbage collector, incremental collection | Garbage collection, smart pointer library | No collector: the engine owns all state in chunks; ids carry a generation (3.1, 6.2) | Missing | |
| Object references | Object references, instance ids | Object pointers, weak and soft references | Entity links and asset handles that survive a copy; a link to a dead entity reads as none (3.1). Entity links survive saves, scenes and patterns; asset handles are missing | Partial | `scene_lines_round_trip_a_world`, `patterns_place_trees`, `links_refuse_loops_and_read_dead_as_none` |
| Events and delegates | UnityEvent, C# events, SendMessage | Delegates, Event Dispatchers | Typed event queues read in a fixed order (6.2). Built, and used from game code through the SDK; timers on events are missing | Partial | `modules_run_systems_through_the_sdk`, `driver_draws_and_plays_through_the_sdk` |
| Update order | Event function execution order, Script Execution Order | Tick groups, Actor Ticking | Schedule: phases, declared before and after, order by data use (6.2). Built, with order read from system attributes; splitting one system across cores is missing | Partial | `schedule_orders_by_constraints_then_module_then_declaration`, `schedule_on_jobs_matches_one_by_one` |
| Custom main loop | PlayerLoop | - | Phases and the system graph are data a module can extend (6.2) | Missing | |
| Fixed time step | FixedUpdate, Time settings | Fixed tick, Physics Sub-Stepping | Two clocks: a fixed tick and a per-frame clock that interpolates (3.2) | Missing | |
| Time scale and pause | Time.timeScale | Time dilation, pause | Tick rate, pause and time scale are per world (3.2, new for time scale) | Missing | |
| Coroutines | Coroutines | Latent actions | Coroutines on the frame side; timers and state machines on the tick side (5, 6.2) | Missing | |
| Asynchronous code | Awaitable | Tasks, async loading | Jobs with fibers for waits (6.1) | Missing | |
| Timers | Invoke, InvokeRepeating | Gameplay Timers | Timers that save and rewind with the world (6.2) | Missing | |
| Value-over-time graphs | - | Blueprint Timelines | Property clips played by the animation system (6.8) | Missing | |
| One-per-world services | - | Programming Subsystems, Game Instance | Resources: one instance per world, kept across scene loads (5). Resources are built and kept through live swaps; keeping them across scene changes comes with scene changes | Partial | `modules_run_systems_through_the_sdk`, `live_swaps_code_and_keeps_state` |
| Code modules | Assembly definitions | Modules | A game is a set of modules: DLLs in development, one executable when shipped (5). Modules as DLLs are built; the single shipped executable is missing | Partial | `driver_builds_loads_and_runs_a_module` |
| Build tool for game code | Script compilation pipeline | UnrealBuildTool | `lathe build`: generator, clang and lld, changed files only (5). Built ([manual](manual/build.md)); the editor's build view is missing | Partial | `driver_builds_only_what_changed`, `driver_reports_errors_with_places` |
| Own C++ compiler and linker | Mono and IL2CPP with platform compilers | MSVC, clang | `lathe cc`: Lathe's own preprocessor, parser, checker, optimizer, x86-64 code and PE linker, faster to build than clang and lld (5b). The preprocessor is built ([manual](manual/compiler.md)); the rest is next | Partial | `expand_paints_names_that_would_recurse`, `expand_refuses_runaway_input`, `expand_survives_mutated_source` |
| IDE support | Visual Studio, Rider and VS Code integration | Visual Studio, Rider, VS Code and Xcode setup, UnrealVS | `compile_commands.json`, a Visual Studio project and debugger settings (5). The compilation database, a project whose F5 starts the editor on the game under the debugger, and a solution are written with every build, modules link with debug information, and the editor opens the solution, a file or a problem's line in Visual Studio ([manual](manual/workshop.md#code-in-visual-studio)); VS Code tasks and launch settings are missing | Partial | `driver_writes_compile_commands_and_a_project`, `space_opens_code_in_visual_studio` |
| New code from templates | Script templates | C++ Class Wizard | `lathe new component`, `system`, `behavior`, `module` (5) | Missing | |
| Code reload while running | Domain reload, Hot Reload of scripts in Play mode | Live Coding, Hot Reload | Live code: a one-file change runs in under a second with state kept (5). Built and used on Ember as modules ([manual](manual/live.md)), and in the editor, where a saved change reaches the authored scene and the game while it plays ([manual](manual/workshop.md#changing-code-while-it-plays)); the one-second budget test on a large project is missing | Partial | `live_swaps_code_and_keeps_state`, `ember_modules_change_while_running`, `editing_swaps_new_code_while_playing` |
| Compile errors in the editor | Console errors, Safe Mode | Compiler Results, Live Coding log | Code errors view with jump to the developer's editor; old code keeps running (5, 6.18). Errors come back as records with file, line and column, the old code keeps running, and the editor's Code tab lists them with the source around each ([manual](manual/workshop.md#the-editor-window)); a double click opens the problem's line in Visual Studio ([manual](manual/workshop.md#code-in-visual-studio)); a picture of the view holding problems is missing | Partial | `driver_reports_errors_with_places`, `live_keeps_running_code_when_a_build_fails`, `shell_code_tab_shows_problems`, `editing_swaps_new_code_while_playing`, `space_opens_code_in_visual_studio` |
| Debugging game code | C# debugging | C++ debugging, Blueprint Debugger | The developer's native debugger; rewind as a debugger (5, 6.2). F5 in the game's solution starts the editor under Visual Studio's debugger, with the module's debug information, so breakpoints stop the game as it plays ([manual](manual/build.md#your-own-editor-and-debugger)); rewind as a debugger is missing | Partial | `driver_writes_compile_commands_and_a_project` |
| Build flags and symbols | Scripting symbols, conditional compilation | Build configurations, target rules | Flags per module and per target in the project file (5, new) | Missing | |
| Unused code removal | Managed code stripping | Linker dead stripping | Whole-program link drops unused code (5) | Missing | |
| Code analysis | Roslyn analyzers, source generators | Static Code Analysis, Include What You Use, Clang Sanitizers | The generator's checks on components and systems; clang analyzers and sanitizers on development builds (5, new). The generator's checks are built; analyzers and sanitizers are missing | Partial | `generator_model_reports_mistakes` |
| Standard library use | .NET class libraries | C++ standard library, limited | Off by default; a module can opt in and gives up the fast build and identical tick for its own code (5) | Missing | |
| Settings files | ProjectSettings assets | Configuration Files | Settings as text files per project and per user (6.1, 6.20) | Missing | |
| Console variables | - | Console Variables and Commands | Console commands and settings, in editor and game (6.20) | Missing | |
| Logging | Debug.Log, Unity Logging, log files | UE_LOG, log categories | Log with categories and levels, to the console view and a file (6.20, new) | Missing | |
| Assertions | Debug.Assert, Assertions | Asserts: check, verify, ensure | Errors are values; a failing system is reported with its entity and field and the tick continues or pauses (5) | Missing | |
| Asset references in code | Direct references, AssetReference | Hard and soft object references, TSubclassOf | Asset handles by id; a handle is valid at once and the data arrives when read (6.17) | Missing | |
| Asynchronous asset loading | Addressables async loading, Resources.LoadAsync | Asynchronous Asset Loading | Async reads on jobs; handles are counted and unloaded after a grace time (6.1, 6.17) | Missing | |
| Asynchronous scene loading | SceneManager.LoadSceneAsync | Asynchronous Level Loading | Several scenes loaded at once; scene streaming (6.2, 6.15) | Missing | |
| Renames that keep data | FormerlySerializedAs | Core Redirects | Rename history attribute on fields and types (5). Field renames with `[[lathe::was]]` keep data through saves and live swaps; type renames are missing | Partial | `binary_converts_changed_layouts`, `live_converts_changed_components` |
| Data validation | OnValidate | Data Validation | Validation rules in the asset database (6.17) | Missing | |
| Web requests | UnityWebRequest | HTTP module | HTTP client on Lathe's own sockets and encryption (6.1, 6.14, new) | Missing | |
| Random numbers | Random | Random streams | Seeded random streams per system (3.2). PCG32 streams with unbiased ranges are built in `stock/numbers/random`; one stream per system comes with the world | Partial | `random_follows_the_pcg_reference`, `random_draws_are_fair_and_in_range` |
| Native plug-ins and outside libraries | Native plug-ins, managed plug-ins | Third-Party Libraries | A module may link outside libraries by opting in. Run-time library loading exists today; the module loader does not (5) | Partial | `library_opens_and_finds_symbols` |
| Code per scene | Scene scripts | Level Blueprint | Systems limited to one scene by a scene tag (6.2, new) | Missing | |
| Code that builds objects at edit time | ExecuteAlways, OnValidate | Construction Script | Edit-phase systems rebuild a pattern from its fields (5, new) | Missing | |

## Core runtime

| Feature | Unity 6 | Unreal 5 | Lathe | State | Proof |
| --- | --- | --- | --- | --- | --- |
| Memory allocators | Native memory allocators | Memory allocators | Page source, a general allocator with per-thread caches, arenas with marks, and pools with generation-checked handles (6.1) | Done | `memory_slots_cover_every_size`, `memory_blocks_keep_their_bytes`, `threads_churning_blocks_never_share_one`, `arena_hands_out_aligned_memory_and_rewinds`, `pool_handles_go_stale_when_removed` |
| Memory tracking by tag | Memory Profiler counters | Low-Level Memory Tracker | Tags with counts are built; budgets per tag are not (6.1) | Partial | `memory_counts_follow_use` |
| Leak detection | Native leak detection | Memory leak tracking | Every self-test is checked for memory it left behind; the leak report at exit is not built (6.1) | Partial | The runner, on every run |
| Containers | Collections | TArray, TMap, TSet | Lists, sorting, tables (maps in insertion order), groups (sets), rings and pools are built; sparse sets come with the world (6.1) | Partial | `list_grows_and_keeps_order`, `list_runs_constructors_and_destructors`, `table_matches_a_plain_array`, `group_keeps_each_member_once`, `ring_wraps_grows_and_keeps_order` |
| Strings and encodings | string, FixedString | FString, FName, FText, Character Encoding | UTF-8 text, UTF-16 conversion, a formatting writer, correctly rounded number parsing and path helpers are built; string ids and shortest number writing are not (6.1) | Partial | `text_compares_and_searches`, `utf8_rejects_bad_bytes`, `wide_text_round_trips`, `writer_formats_numbers`, `scan_reads_known_hard_doubles`, `scan_breaks_exact_ties_to_even`, `paths_normalize_dots_and_slashes`, `paths_relative_to_a_base` |
| Math library | Mathematics | Core math types | Scalar functions, own sin, cos, exp, log and pow within one ulp, vectors, matrices with reversed-depth projections, quaternions, transforms, 64-bit positions and Q32.32 fixed point are built, all with the same bits in every build; SIMD is not (6.1) | Partial | `scalar_fmod_is_exact`, `function_outputs_match_their_golden_hashes`, `space_matrices_follow_the_conventions`, `space_quaternions_rotate_like_matrices`, `space_math_keeps_its_bits`, `space_positions_stay_precise_far_away`, `fixed_point_rounds_like_exact_arithmetic` |
| Checksums and hashes | Hash128 | CRC, SHA-1, fast hashes | CRC-32, CRC-32C, Adler-32, SHA-1, SHA-256, SHA-512 and a fast 64-bit content hash (6.1) | Done | `crc32_matches_the_published_check_values`, `crc32c_matches_the_rfc_3720_vectors`, `sha1_matches_the_fips_vectors`, `sha256_matches_the_fips_vectors`, `sha512_matches_the_fips_vectors`, `hash_bytes_spreads_and_repeats` |
| Base64 and hex text | .NET Convert | FBase64, hex helpers | Base64 in standard, URL and bare forms; hex (6.1) | Done | `base64_matches_the_rfc_4648_vectors`, `base64_url_and_bare_forms`, `base64_rejects_malformed_text`, `hex_round_trips_and_rejects_bad_digits` |
| Compression | LZ4 and LZMA | Oodle Data, zlib | DEFLATE with zlib and gzip framing is built, reading and writing; Lathe's own fast codec for loading and strong codec for packs are not (6.1) | Partial | `inflate_reads_hand_checked_streams`, `inflate_rejects_malformed_streams`, `deflate_writes_the_known_small_streams`, `deflate_round_trips_varied_data`, `inflate_survives_random_bytes` |
| Child processes | System.Diagnostics.Process | Platform process creation | Child processes with exact argument quoting, captured output, fed input, time limits and kill on close; used by the build driver and version control (6.1, 5) | Done | `spawn_quotes_hostile_arguments_back_exactly`, `spawn_captures_a_megabyte_on_both_streams`, `spawn_waits_with_a_time_limit_and_kills`, `spawn_kills_children_when_their_parent_exits` |
| File access | File APIs, async read manager | Platform file layer, pak mounting | Files, folders, safe replace, known places and memory mapping are built; async reads, the mount table of loose files and packs, and file watching are not (6.1) | Partial | `files_write_read_seek_and_truncate`, `whole_files_save_load_and_replace`, `folder_walks_visit_the_whole_tree_in_order`, `paths_longer_than_260_characters_work`, `maps_read_a_file_and_write_through_to_it` |
| JSON | JsonUtility, JSON serialization | Json module | JSON reader and writer; reflected structs to and from JSON (6.1). The reader (strict RFC 8259, with comments and trailing commas on request) and the writer are built; reflected structs come with the reflection generator in stage 2 | Partial | `json_accepts_what_the_standard_allows`, `json_refuses_what_the_standard_refuses`, `json_writes_and_reads_back`, `json_survives_damaged_input` |
| CSV, XML and INI | TextAsset parsing | CSV and XML parsers, config files | CSV (RFC 4180), XML 1.0 and INI readers and writers (6.1) | Done | `csv_reads_fields_quotes_and_line_ends`, `csv_writes_and_reads_back`, `ini_reads_sections_keys_and_comments`, `ini_writes_and_reads_back`, `xml_reads_elements_attributes_and_text`, `xml_refuses_what_is_not_well_formed`, `xml_writes_and_reads_back` |
| Unicode data | .NET globalization | ICU | Categories, case, normalization, line breaking, bidirectional text (6.1) | Missing | |
| Windows and display modes | Screen, full-screen modes | Game User Settings, window modes | Windows with events, several at once, monitors, per-monitor DPI and borderless full screen are built; HDR is not (6.1) | Partial | `window_opens_hidden_with_its_size_title_and_handle`, `window_translates_maximize_restore_and_dpi_changes`, `monitors_list_the_primary_first_with_work_areas`, `window_goes_fullscreen_on_a_monitor_and_back` |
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
| Built-in shapes | Primitive and placeholder objects | Basic shapes | Shape meshes and placeholder sprites made by code (6.5, 6.4). Cube, sphere, plane, cylinder and cone made by code and drawn with `mesh_3d`, and 2D boxes and circles with `shape_2d`, are built ([manual](manual/play.md#solids-and-3d-cameras)); a capsule, a torus and placeholder sprites are missing | Partial | `meshes_solids_are_closed_and_unit_sized`, `drawing_places_meshes_for_a_camera` |
| Constraint components | Aim, Look At, Parent, Position, Rotation and Scale Constraints | Attachment rules, constraints in Sequencer | Constraint components solved with the hierarchy (6.2, 6.8, new) | Missing | |
| Reusable object trees | Prefabs | Blueprint Classes, Level Instances | Patterns (6.2). A library of patterns kept as scenes, placed as trees with fresh ids and links kept inside each copy ([manual](manual/world.md#patterns)); the editor's pattern view is missing | Partial | `patterns_place_trees` |
| Nesting | Nested prefabs | Child Actor Component, nested Level Instances | Patterns nested in patterns (6.2). Nested patterns saved and read back, with changes running outward through every level; the editor view is missing | Partial | `patterns_nest_and_vary` |
| Variants | Prefab variants | Blueprint child classes | Pattern variants (6.2). A variant is a pattern made from another; it keeps its own values when the base changes; the editor view is missing | Partial | `patterns_nest_and_vary` |
| Per-instance overrides | Prefab overrides, apply and revert | Instance-editable properties | Per-instance overrides with apply and revert (6.2). Overrides by field and by component, kept through pattern changes, reverted per field or whole, and applied back to the pattern and on to the other copies; the inspector's override marks are missing | Partial | `patterns_keep_overrides_through_changes`, `patterns_revert_and_apply` |
| Creating objects at run time | Instantiate | Spawning Actors | Patterns spawned through deferred commands in a fixed order (6.2) | Missing | |
| Reuse of object memory | ObjectPool | - | Rows stay packed in chunks and ids are reused in a fixed order; add and remove without stalls (6.2) | Missing | |
| Scenes | Scenes | Levels | Scenes as text files with stable ids and stable ordering (6.2). Every entity in a scene keeps a 64-bit id, entities are written in id order and fields in type order, so a change touches only its own lines ([manual](manual/world.md#scenes)); the editor's scene view is missing | Partial | `scenes_keep_ids_through_saves`, `scenes_change_only_the_lines_that_changed` |
| Several scenes at once | Multi-scene editing, additive loading | Sublevels, Managing Multiple Levels | Several scenes loaded at once (6.2). Scenes load into one world side by side, link to each other by stable id, save only their own entities and unload alone; the editor and MCP switch the open scene with `scene_open`, saving the one before ([manual](manual/workshop.md#the-content-view)); editing several at once in the editor is missing | Partial | `scenes_load_several_at_once`, `editing_opens_another_scene` |
| Text scene files | Text-based scene files (UnityYAML) | - | The lines format: one fact per line, shortest exact numbers (6.2). The format's reader and writer are built, and worlds are written and read in it; scene files and stable editor ids come with the editor | Partial | `lines_read_words_numbers_text_and_references`, `lines_write_and_read_back`, `scene_lines_round_trip_a_world`, `scene_lines_change_one_line_per_fact` |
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
| Scanned asset library | - | Quixel Bridge | Later: a paid outside content service | Later | |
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
| Common image formats | PNG, JPEG, TGA, BMP, GIF, PSD, EXR, HDR | PNG, JPEG, TGA, BMP, PSD, EXR, HDR, DDS | PNG, JPEG, TGA, BMP, GIF, WebP, PSD, EXR, HDR, DDS and KTX2, read by own code: PNG, TGA and BMP are read and written; the others are not (6.17) | Partial | `png_round_trips_every_layout`, `png_reads_interlaced_files`, `bmp_writes_and_reads_back`, `tga_writes_and_reads_back` |
| Further image formats | TIFF, IFF, PICT | TIFF, PCX | TIFF, IFF, PICT and PCX readers (6.17, new) | Missing | |
| Layered image files | 2D PSD Importer | - | PSD with layers kept as separate sprites (6.17) | Missing | |
| Pixel art tool files | 2D Aseprite Importer | - | Aseprite reader: frames, layers, tags, slices (6.17) | Missing | |
| Sprite sheet and tile map files | - | Paper 2D import of sprite sheet JSON and Tiled maps | Tiled, LDtk and sprite sheet JSON readers (6.17) | Missing | |
| Sound files | WAV, AIFF, MP3, Ogg Vorbis | WAV, AIFF, FLAC, Ogg Vorbis, Opus | WAV, FLAC, Vorbis, Opus, MP3 and ADPCM; AIFF added (6.10, new for AIFF). WAV is read (8, 16, 24 and 32-bit whole, 32 and 64-bit float, extensible, loops) and written; the others are next | Partial | `wav_round_trips_every_kind`, `wav_reads_other_depths_and_skips_chunks`, `wav_refuses_damaged_files` |
| Tracker music | Tracker Modules: MOD, IT, S3M, XM | - | MOD, XM and IT; S3M added (6.10, new for S3M) | Missing | |
| MIDI files | - | MIDI file import in Harmonix | MIDI with SF2 instruments (6.10) | Missing | |
| Fonts | TTF, OTF | TTF, OTF | Own TrueType and OpenType reader: TrueType, CFF and collections are read and rasterized with exact coverage; the import step and the OpenType layout tables are not (6.4, 6.17) | Partial | `built_font_opens_with_its_metrics`, `cff_font_gives_the_same_outlines_as_glyf`, `raster_places_a_glyph_bitmap` |
| Terrain height images | RAW heightmap import and export | Heightmap import and export | 16-bit PNG and RAW height images in and out of terrain (6.5, new) | Missing | |
| Point clouds | - | LiDAR Point Cloud Plugin | PLY, LAS and XYZ point clouds, drawn with the splat path (6.5, 6.17, new for LAS and XYZ) | Missing | |
| Gaussian splats | - | - | Gaussian splat import and drawing (6.5) | Missing | |
| Volume files | - | OpenVDB import to Sparse Volume Textures | OpenVDB reader into sparse volumes (6.5, new) | Missing | |
| Light profile files | IES importer | IES Light Profiles | IES reader for light profiles (6.5) | Missing | |
| Data tables | - | CSV and JSON import to Data Tables | CSV, JSON and XML into data tables bound to reflected structs (6.17) | Missing | |
| Projects of the other engine | - | - | Unity import: scenes, prefabs, materials, meshes, textures and sound from text-serialized projects (6.17) | Missing | |
| Unreal asset files | - | .uasset and .umap | Later: a closed binary format | Later | |

## 2D

| Feature | Unity 6 | Unreal 5 | Lathe | State | Proof |
| --- | --- | --- | --- | --- | --- |
| 2D projects | 2D project mode | Paper 2D | A 2D game is a scene with an orthographic camera and flat content, not a separate mode (3.3). Scenes of shapes seen through a 2D camera, drawn the same in the editor and in shipped games, are built ([manual](manual/play.md#shapes-and-cameras)); sprites in scenes are missing | Partial | `drawing_places_shapes_in_the_view` |
| Sprites | Sprite Renderer | Paper 2D Sprites | Batched and instanced sprites with flip, tint and custom shaders: instancing, batching, layers, order keys, pivots, rotation, flips and tints are built; custom shaders are not (6.4) | Partial | `sprites_draw_exactly_on_the_reference`, `sprites_match_vulkan` |
| Sprite editing | Sprite Editor | Paper 2D Sprite Editor | Sprite editor: cut sheets, pivots, borders, shapes (6.18) | Missing | |
| 9-slice | 9-slicing | Box draw mode | 9-slice and tiled sprites (6.4) | Missing | |
| Atlases | Sprite Atlas | Sprite sheets | Atlases built at cook time (6.4) | Missing | |
| Draw order | Sorting Layers, Sorting Group, 2D render order | Translucency sort priority | Sorting by layer, axis or depth (6.4). Scene shapes sort by depth, then by stable id ([manual](manual/play.md#shapes-and-cameras)); layers and sorting by axis are missing | Partial | `drawing_places_shapes_in_the_view` |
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
| Cameras | Camera component | Camera Component, Camera Actor | Camera components; any number of views (6.5). The `camera_2d` component and the perspective `camera_3d` (lens height, near, far, background), drawing lit solids relative to the camera, are built ([manual](manual/play.md#solids-and-3d-cameras)); orthographic 3D cameras and several views are missing | Partial | `drawing_places_shapes_in_the_view`, `drawing_places_meshes_for_a_camera`, `meshes_draw_lit_solids_with_depth` |
| Projections | Perspective, orthographic, oblique | Perspective, Orthographic Camera | Perspective, orthographic and off-axis projections (6.5). The 2D orthographic projection, a height in units fitted to the view, is built; perspective and off-axis are missing | Partial | `drawing_places_shapes_in_the_view` |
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

## Rendering

| Feature | Unity 6 | Unreal 5 | Lathe | State | Proof |
| --- | --- | --- | --- | --- | --- |
| Render pipelines | Universal Render Pipeline, High Definition Render Pipeline, Built-in Render Pipeline | Deferred renderer, forward renderer, mobile renderer | One renderer with quality tiers per device; there is no pipeline to choose (6.5, new for tiers) | Missing | |
| Custom render pipelines | Scriptable Render Pipeline | - | The frame graph is data; modules add, replace and drop passes (6.3) | Missing | |
| Render graph | Render Graph in URP and HDRP | Render Dependency Graph | Frame graph: passes declare reads and writes; barriers, memory reuse and unused passes dropped (6.3) | Missing | |
| Custom passes | Renderer Features, Custom Pass | Scene View Extensions, post-process materials | Modules insert passes at named points of the frame graph (6.3, new) | Missing | |
| Graphics interfaces | Direct3D 11 and 12, Vulkan, Metal, OpenGL ES, WebGL, WebGPU | Direct3D 11 and 12, Vulkan, Metal | Device layer on Vulkan, Direct3D 12, Metal and WebGPU (6.3, 2) | Missing | |
| Bindless resources | Bindless in GPU Resident Drawer | Bindless resources | Bindless resource tables in the device layer (6.3) | Missing | |
| Forward and deferred shading | Forward, Forward+, Deferred, Deferred+ | Deferred and forward shading | Visibility buffer with clustered lights; a forward path for glass, small devices and the web (6.5, new for the forward path) | Missing | |
| GPU-driven drawing | GPU Resident Drawer, BatchRendererGroup | GPU Scene, instance culling | GPU-driven drawing in clusters (6.5) | Missing | |
| Occlusion culling | Baked occlusion culling, GPU occlusion culling | Hardware occlusion queries, HZB occlusion, precomputed visibility | Two-pass hierarchical depth occlusion with nothing to bake (6.5) | Missing | |
| Draw batching | SRP Batcher, static and dynamic batching, GPU instancing | Automatic instancing, merged draws | Bindless tables and instance lists make every draw part of a batch (6.3, 6.5) | Missing | |
| Instanced meshes | RenderMeshInstanced, Entities Graphics | Instanced and Hierarchical Instanced Static Mesh | Instance lists drawn as clusters (6.5) | Missing | |
| Virtualized geometry | - | Nanite | Virtual geometry: a cluster hierarchy built at cook time by Lathe's own simplifier, streamed by need (6.5) | Missing | |
| Visibility buffer | - | Nanite visibility buffer | Visibility buffer (6.5) | Missing | |
| Level of detail | LOD Group, Mesh LOD | Static Mesh LODs, automatic LOD generation | Classic LOD chains from Lathe's own simplifier as the fallback (6.5) | Missing | |
| LOD transitions | LOD cross-fade, LOD bias | Dithered LOD transitions, LOD distance scale | Screen-size thresholds with dithered cross-fades and a per-view bias (6.5, new) | Missing | |
| Far-distance merged geometry | - | Hierarchical LOD | Merged far versions of geometry in streaming cells (6.15) | Missing | |
| Mesh simplification | Mesh LOD generation | Mesh reduction, Proxy Geometry tool | Lathe's own simplifier, also as an editor action (6.5) | Missing | |
| Virtual texturing | Streaming Virtual Texturing | Streaming and Runtime Virtual Texturing | Virtual textures for terrain and large surfaces (6.5) | Missing | |
| Texture streaming | Mipmap Streaming | Texture Streaming, texture pool | Mips streamed by screen need within a memory budget (6.5, 6.17, new) | Missing | |
| Mesh streaming | - | Nanite streaming | Cluster pages streamed by need (6.5) | Missing | |
| Mesh shaders | - | Mesh shader path in Nanite | Mesh shader path for clusters where the GPU has it; compute raster otherwise (6.5, new) | Missing | |
| Variable rate shading | Variable Rate Shading | Variable Rate Shading | Shading-rate images from contrast and motion where supported (6.5, new) | Missing | |
| Anti-aliasing | FXAA, SMAA, TAA, MSAA | TSR, TAA, FXAA, MSAA | Temporal anti-aliasing; MSAA on the forward path; a post-process edge filter (6.5, new for MSAA and the edge filter) | Missing | |
| Temporal upscaling | Spatial-Temporal Post-processing | Temporal Super Resolution | Lathe's own temporal upscaler (6.5) | Missing | |
| Vendor upscalers and frame generation | DLSS, FSR | DLSS, FSR, XeSS plugins | Vendor libraries are not linked; the own upscaler covers quality, and own frame interpolation covers generated frames (6.5, new for frame interpolation) | Missing | |
| Dynamic resolution | Dynamic Resolution | Dynamic Resolution | Render scale moved each frame to hold the frame budget (6.5, new) | Missing | |
| HDR display output | HDR Output | HDR display output | HDR output (6.5) | Missing | |
| Color management | Linear color space, color gamut settings | Working Color Space, OpenColorIO | Linear rendering in a chosen working space; color transforms written here (6.5, new for working spaces) | Missing | |
| Hardware ray tracing | Ray Tracing in HDRP | Hardware Ray Tracing | Ray-traced shadows, reflections and global light where the hardware has it (6.5) | Missing | |
| Path tracer | Path Tracing in HDRP | Path Tracer | Path tracer for reference images, baking and stills (6.5) | Missing | |
| Quality levels | Quality settings | Scalability settings | Quality tiers switchable while the game runs (6.5, new) | Missing | |
| Settings per device | Platform quality settings, Device Filtering | Device Profiles | Device profiles choose tiers by GPU and platform (6.5, 6.17, new) | Missing | |
| Pipeline warm-up | Shader warmup, PSO tracing | PSO Precaching, bundled PSO caches | Pipeline cache on disk; background compile with a fallback so no frame waits (6.3) | Missing | |
| Stencil and custom depth | Stencil, Render Objects | Custom Depth-Stencil | Per-object stencil and a custom depth target in the frame graph (6.5, new) | Missing | |
| Meshes | Mesh Renderer, Mesh Filter | Static Mesh Component | Mesh components (6.5) | Missing | |
| Skinned meshes | Skinned Mesh Renderer | Skeletal Mesh Component | Skinned and morphing meshes (6.5) | Missing | |
| Meshes built from code | Mesh API | Procedural Mesh Component, Dynamic Mesh Component | Meshes built from game code each tick or frame (6.5, new) | Missing | |
| Lines and trails | Line Renderer, Trail Renderer | Cable Component, Niagara ribbons | Lines and trails through the effects graph's ribbons (6.5) | Missing | |
| Decals | Decal Projector | Deferred Decals, DBuffer decals | Decals (6.5) | Missing | |
| Impostors | Billboard Renderer, Billboard Asset | Impostor baker | Impostors baked at cook time (6.5) | Missing | |
| Crowd drawing | - | Animation sharing, vertex animation textures | Crowds from animation textures (6.5) | Missing | |
| Hair and fur | Hair package, HDRP hair shader | Groom strands | Hair strands (6.5) | Missing | |
| Transparency order | Transparent sort, sorting priority | Translucency sort priority, Order Independent Translucency | Sorted transparency with an order-independent mode (6.5, new for the order-independent mode) | Missing | |
| Debug views of the renderer | Rendering Debugger | Buffer Visualization, View Modes, Show Flags | Every debug view of the renderer in the scene view (6.18) | Missing | |
| Screenshots | ScreenCapture | High Resolution Screenshot | Async readback for screenshots; tiled captures above screen size (6.3, new for tiles) | Missing | |
| Several GPUs | - | Multi-GPU for nDisplay and the path tracer | The device layer lists every GPU and takes an explicit device choice; split-frame and one-device-per-view modes; tested by opening the one GPU twice as two devices (6.3, new) | Missing | |

## Lighting

| Feature | Unity 6 | Unreal 5 | Lathe | State | Proof |
| --- | --- | --- | --- | --- | --- |
| Light types | Directional, Point, Spot, Area lights | Directional, Point, Spot, Rect and Sky Light | Sun, point, spot, area and sky (6.5). A sun from `light_3d` and a soft sky light are built ([manual](manual/play.md#solids-and-3d-cameras)); point, spot and area lights and shadows are missing | Partial | `meshes_draw_lit_solids_with_depth`, `drawing_places_meshes_for_a_camera` |
| Many lights | Forward+ and Deferred+ light lists | Clustered deferred lighting, MegaLights | Thousands of lights through clustered lists; stochastic many-light sampling in the ray-traced tier (6.5, new for sampling) | Missing | |
| Physical light units | Physical light units in HDRP | Lux, candela and nits units | Physical units on every light and on the camera exposure (6.5, new) | Missing | |
| Light profiles | IES profiles | IES Light Profiles | Light profiles (6.5) | Missing | |
| Light cookies and functions | Light cookies | Light Functions | Light functions (6.5) | Missing | |
| Light linking | Rendering Layers, light layers | Lighting Channels | Light layers through the filter matrix (6.5) | Missing | |
| Cascaded shadows | Shadow cascades | Cascaded Shadow Maps | Cascades as the fallback for virtual shadow maps (6.5, new for the fallback) | Missing | |
| Virtual shadow maps | - | Virtual Shadow Maps | Virtual shadow maps for every light type (6.5) | Missing | |
| Contact shadows | Contact Shadows | Contact Shadows | Contact shadows (6.5) | Missing | |
| Ray-traced shadows | Ray-traced shadows | Ray Traced Shadows | Ray-traced shadows (6.5) | Missing | |
| Distance field shadows | - | Distance Field Soft Shadows | Distance-field shadows in the dynamic tier (6.5) | Missing | |
| Capsule shadows | - | Capsule Shadows | Soft character shadows from capsule proxies (6.5, new) | Missing | |
| Mesh distance fields | SDF Bake Tool | Mesh Distance Fields, Global Distance Field | Distance fields built at cook time (6.5) | Missing | |
| Baked lightmaps | Progressive Lightmapper | GPU Lightmass, CPU Lightmass | Baked tier: lightmaps from Lathe's own path tracer (6.5) | Missing | |
| Lightmap coordinates | Generate Lightmap UVs | Lightmap UV generation | Own chart unwrapping and packing for lightmap coordinates (6.5, new) | Missing | |
| Light probes | Light Probes, Adaptive Probe Volumes | Volumetric Lightmaps | Probe volumes from the baker (6.5) | Missing | |
| Lighting scenarios | APV Lighting Scenarios | Lighting Scenarios | Probe and lightmap sets per scenario, blended at run time (6.5, new) | Missing | |
| Dynamic global illumination | Enlighten Realtime GI, screen-space and ray-traced GI | Lumen | Dynamic tier for any GPU: distance fields plus a surface cache (6.5) | Missing | |
| Ray-traced global illumination | Ray-Traced Global Illumination | Lumen with hardware ray tracing | Ray-traced tier with reservoir resampling and Lathe's own denoiser (6.5) | Missing | |
| Screen-space global illumination | Screen Space Global Illumination | Screen Space Global Illumination | Screen-space bounce as the lowest dynamic setting (6.5, new) | Missing | |
| Ambient occlusion | SSAO, ray-traced AO | SSAO, distance field AO, ray-traced AO | Screen-space, distance-field and ray-traced ambient occlusion (6.5, new as a named row) | Missing | |
| Reflection probes | Reflection Probes, Planar Reflection Probe | Sphere and Box Reflection Captures, Planar Reflections | Probes and planar reflections (6.5) | Missing | |
| Screen-space reflections | Screen Space Reflection | Screen Space Reflections | Screen-space reflections (6.5) | Missing | |
| Ray-traced reflections | Ray-Traced Reflections | Lumen reflections, ray-traced reflections | Ray-traced and distance-field reflections, picked per tier (6.5) | Missing | |
| Sky lighting | Environment lighting, ambient probe | Sky Light with real-time capture | Sky light captured live from the atmosphere (6.5) | Missing | |
| Emissive surfaces as lights | Emission with global illumination | Emissive materials in Lumen | Emissive materials feed every global light tier (6.5) | Missing | |
| Bake view | Lighting window | Build Lighting, Lightmass settings | Light baking view in the 3D tools (6.18) | Missing | |
| Baking on several machines | - | Swarm distributed Lightmass | A bake split across machines on the local network (6.5, new) | Missing | |

## Materials and shaders

| Feature | Unity 6 | Unreal 5 | Lathe | State | Proof |
| --- | --- | --- | --- | --- | --- |
| Physically based surfaces | Lit shader: metallic and specular | Default Lit, physically based materials | Physically based surface model (6.5) | Missing | |
| Special surface models | StackLit, Hair, Fabric, Eye shaders | Clear Coat, Cloth, Hair, Eye, Subsurface, Thin Translucent | Clear coat, cloth, skin, hair, eyes, glass and foliage (6.5) | Missing | |
| Layered materials | StackLit, Layered Lit | Substrate, Material Layers | Material layers (6.5) | Missing | |
| Subsurface scattering | Subsurface Scattering, Diffusion Profiles | Subsurface Profiles | Skin with subsurface profiles (6.5) | Missing | |
| Glass and refraction | Transparent surfaces, refraction | Translucency, refraction | Glass with screen-space refraction (6.5) | Missing | |
| Material graph | Shader Graph | Material Editor | Material graph that compiles to the shader language (6.5) | Missing | |
| Graph functions | Sub Graphs | Material Functions | Subgraphs in the material graph (6.5) | Missing | |
| Material instances | Material variants, MaterialPropertyBlock | Material Instances, dynamic material instances | Instances that override graph parameters, also from game code at run time (6.5) | Missing | |
| Global material parameters | Global shader properties | Material Parameter Collections | Global material parameters set from game code (6.5, new) | Missing | |
| Hand-written shaders | ShaderLab and HLSL | Custom nodes, USF shader files | Lathe's own shader language, `.shade`: written by hand, compiled to SPIR-V and drawn with on the GPU; shader assets and live reload are not built (6.3) | Partial | `shade_sprites_draw_with_compiled_shaders`, `shade_checker_accepts_well_formed_shaders` |
| Shader compiler | Shader compilation with DXC | Shader compiler, ShaderCompileWorker | Own compiler: the lexer, parser, checker, layout and the SPIR-V target are built, with several errors per run, and the SPIR-V runs on the GPU; the IR, optimizer and the DXIL and Metal text targets are not (6.3) | Partial | `shade_lexer_reads_every_mark_and_keyword`, `shade_parser_follows_operator_precedence`, `shade_checker_reports_each_rule_with_its_message`, `shade_spirv_modules_are_well_formed`, `shade_compute_matches_the_cpu` |
| Shader variants | Shader keywords, variant stripping | Static switches, permutations | Variants by specialization (6.3) | Missing | |
| Shader cache | Shader cache | Derived Data Cache for shaders | Cooked shaders cached by content hash (6.3, 6.17) | Missing | |
| Background shader compile | Asynchronous shader compilation | Asynchronous shader compiling | Background compile with a fallback (6.3) | Missing | |
| Compute shaders | Compute shaders | Global shaders, compute passes | Compute in the shader language: entry points with a group size, thread ids, uniforms and buffers compile and run on the GPU, checked against the CPU; storage images compile but no test runs them yet (6.3) | Partial | `shade_compute_matches_the_cpu` |
| Shader debugging | RenderDoc and PIX integration | RenderDoc plugin, shader debugging | The processor reference runs any shader one instruction at a time; the stepping view and pixel history in the frame debugger are not built (6.3, 6.20) | Partial | `processor_samples_like_vulkan` |
| Shaders checked without a driver | - | - | Every shader compared against the processor reference in the self-tests: the reference runs compute, vertex and pixel shaders and matches the GPU on the test shaders; the engine's own shaders are not written yet (6.3) | Partial | `processor_runs_the_compute_test_like_the_cpu`, `shade_probe_matches_the_processor` |
| Textures | Texture import settings | Texture assets, texture groups | Texture kinds with cook settings (6.17) | Missing | |
| Texture processing | Texture import: sRGB, alpha, mipmap generation, resizing | Texture settings: sRGB, Mip Gen Settings, resizing | Picture layouts, sRGB and linear conversion, premultiplied alpha, flips, crops, resizing in linear light and mip chains are built; the cook step around them is not (6.17) | Partial | `srgb_transfer_is_the_exact_curve`, `alpha_premultiplies_in_linear_light`, `resize_box_averages_in_linear_light`, `mip_chain_halves_down_to_one_pixel` |
| Texture compression | BC, ASTC and ETC formats | BC, ASTC and ETC formats, Oodle Texture | Own BC1-7 and ASTC encoders; ETC2 added for older phones (6.17, new for ETC2) | Missing | |
| Texture arrays, volumes and cubes | Texture2DArray, Texture3D, Cubemap | Texture arrays, volume textures, cube maps | Arrays, volumes and cubes in the device layer (6.3) | Missing | |
| Procedural textures | - | Texture Graph | A texture graph that bakes textures from noise, shapes and filters (6.5, new) | Missing | |
| Material baking | - | Material baking in Merge Actors | Bake a material graph to textures (6.5, new) | Missing | |
| Vertex offsets | Vertex displacement in Shader Graph | World Position Offset | Vertex offsets in the material graph (6.5) | Missing | |
| Displacement | Tessellation in HDRP | Nanite Tessellation, displacement | Displacement on virtual geometry (6.5, new) | Missing | |
| Parallax mapping | Parallax Occlusion Mapping | Bump Offset, Parallax Occlusion Mapping | Parallax occlusion in the material graph (6.5, new) | Missing | |
| Quality switches in materials | Shader LOD, quality keywords | Material Quality Level switch | Quality switch nodes tied to tiers (6.5, new) | Missing | |
| Full-screen materials | Fullscreen Shader Graph | Post Process Materials | Post materials from the material graph (6.5) | Missing | |
| Decal materials | Decal Shader Graph | Deferred Decal material domain | Decal materials (6.5) | Missing | |
| Interface materials | UI Shader Graph | User Interface material domain | Interface materials from the graph (6.12, new) | Missing | |
| Sprite materials | Sprite Lit and Unlit graphs | Paper 2D sprite materials | Sprite materials from the graph (6.4, 6.5) | Missing | |
| Material cost view | Shader Graph preview | Material Stats, Material Analyzer | Instruction counts per target and a live preview in the graph (6.5, new) | Missing | |

## Post-processing

| Feature | Unity 6 | Unreal 5 | Lathe | State | Proof |
| --- | --- | --- | --- | --- | --- |
| Post-process volumes | Volume framework | Post Process Volume | Post settings as volumes that blend by position (6.5, new for volumes) | Missing | |
| Bloom | Bloom | Bloom, convolution bloom | Bloom (6.5) | Missing | |
| Depth of field | Depth of Field | Cinematic Depth of Field | Depth of field (6.5) | Missing | |
| Motion blur | Motion Blur | Motion Blur | Motion blur (6.5) | Missing | |
| Exposure | Exposure: fixed, automatic, curve | Auto Exposure, Local Exposure | Exposure with automatic and local modes (6.5) | Missing | |
| Tone mapping | Tonemapping: ACES, Neutral | Filmic tone mapper | Tone mapping (6.5) | Missing | |
| Color grading | Color Adjustments, Channel Mixer, Lift Gamma Gain, Shadows Midtones Highlights, LUTs | Color Grading, LUTs | Grading with LUTs (6.5) | Missing | |
| White balance | White Balance | White Balance | White balance in grading (6.5) | Missing | |
| Lens effects | Chromatic Aberration, Vignette, Lens Distortion, Panini Projection | Chromatic Aberration, Vignette, Lens Distortion | Lens effects (6.5) | Missing | |
| Lens flares | Lens Flare (SRP), Screen Space Lens Flare | Lens Flares | Lens flares, from sources and from the screen (6.5) | Missing | |
| Film grain | Film Grain | Film Grain | Film grain (6.5) | Missing | |
| Sharpening | Contrast Adaptive Sharpening | Tonemapper sharpen | Sharpening after the upscaler (6.5) | Missing | |
| Custom post effects | Custom post-processing, Fullscreen Pass | Post Process Materials | Post materials (6.5) | Missing | |

## Sky, water and volumes

| Feature | Unity 6 | Unreal 5 | Lathe | State | Proof |
| --- | --- | --- | --- | --- | --- |
| Physical sky | Physically Based Sky | Sky Atmosphere | Physical atmosphere (6.5) | Missing | |
| Day and night | - | Sun Position Calculator, sky with time of day | Day and night with stars and moon (6.5) | Missing | |
| Volumetric clouds | Volumetric Clouds | Volumetric Clouds | Volumetric clouds (6.5) | Missing | |
| Height fog | Fog | Exponential Height Fog | Fog (6.5) | Missing | |
| Volumetric fog | Volumetric fog, Local Volumetric Fog | Volumetric Fog, Local Fog Volumes | Volumetric fog with local volumes (6.5) | Missing | |
| Light shafts | Volumetric light | Light Shafts | Light shafts (6.5) | Missing | |
| Sparse volumes | - | Heterogeneous Volumes, Sparse Volume Textures | Smoke and fire volumes from the effects graph and OpenVDB files (6.5) | Missing | |
| Ocean | Water System: ocean | Water: Ocean | Ocean with waves (6.5) | Missing | |
| Rivers and lakes | Water System: river, pool | Water: River, Lake | Lakes and rivers on splines (6.5, 6.15) | Missing | |
| Foam, caustics and deformers | Water foam, caustics, deformers | Water waves, caustics | Foam and caustics (6.5) | Missing | |
| Buoyancy | Water surface queries | Buoyancy Component | Buoyancy (6.5, 6.9) | Missing | |
| Underwater | Underwater rendering | Underwater post process | Underwater fog and post (6.5, new) | Missing | |
| Water simulation | - | Water fluid simulation, shallow water | Living terrain water and the tick-side fluid solver (6.7) | Missing | |

## Terrain and foliage

| Feature | Unity 6 | Unreal 5 | Lathe | State | Proof |
| --- | --- | --- | --- | --- | --- |
| Height terrain | Terrain | Landscape | Height terrain (6.5) | Missing | |
| Sculpting and painting | Terrain Tools | Landscape Sculpt and Paint modes | Sculpt and paint tools (6.5, 6.18) | Missing | |
| Terrain layers | Terrain Layers | Landscape layers and layer blending | Layers with virtual texturing (6.5) | Missing | |
| Non-destructive terrain edits | - | Landscape Edit Layers | Edit layers on terrain that can be hidden, reordered and merged (6.5, new) | Missing | |
| Terrain from brushes | - | Landmass brushes | Shape brushes blended into the height field (6.5, new) | Missing | |
| Holes | Terrain holes | Landscape visibility mask | Holes (6.5) | Missing | |
| Terrain splines | Splines package | Landscape Splines | Splines that cut, raise and paint terrain (6.15) | Missing | |
| Erosion | Terrain Tools erosion | Water and Landmass erosion | Erosion in the procedural kit (6.7) | Missing | |
| Large terrain | Neighbor terrains, tiles | Landscape in World Partition | Terrain streamed in cells (6.5, 6.15) | Missing | |
| Terrain collision | Terrain Collider | Landscape collision | Height field shape (6.9) | Missing | |
| Grass and details | Terrain details | Landscape Grass Types, Grass Tool | Grass in instanced clusters with wind (6.5) | Missing | |
| Foliage painting | Paint Trees, details painting | Foliage Mode | Foliage painting in the 3D tools (6.5, 6.18) | Missing | |
| Procedural foliage | - | Procedural Foliage Tool | Scattering rules in the placement graph (6.15) | Missing | |
| Tree making | Tree Editor | SpeedTree integration | Lathe's own tree maker in the procedural kit (6.7, new) | Missing | |
| Wind | Wind Zone | Wind Directional Source | Wind from the weather system (6.15) | Missing | |

## World building

| Feature | Unity 6 | Unreal 5 | Lathe | State | Proof |
| --- | --- | --- | --- | --- | --- |
| Open world streaming | Additive scene loading by hand | World Partition | Streaming cells loaded by distance and need (6.15) | Missing | |
| Loading by volume | Trigger-driven scene loading | Level Streaming Volumes | Streaming by volumes as well as by distance (6.15) | Missing | |
| Conditional world layers | - | Data Layers | Layers of a world loaded by condition: story state, platform, editor-only (6.15, new) | Missing | |
| Editing part of a big world | - | World Partition loading regions, minimap | A world map view of cells; load regions by box in the editor (6.15, 6.18, new) | Missing | |
| Large coordinates | Floating origin by hand | Large World Coordinates | 64-bit positions and camera-relative drawing (6.15) | Missing | |
| Moving origin | - | Origin rebasing | Moving reference frames (6.15) | Missing | |
| Procedural placement | - | Procedural Content Generation framework | Placement graph (6.15) | Missing | |
| Splines | Splines package | Spline Component | Splines for roads, rivers, fences and cables (6.15) | Missing | |
| Meshes along splines | Spline Extrude, Spline Instantiate | Spline Mesh Component | Meshes swept and bent along splines (6.15) | Missing | |
| Blockout | ProBuilder | Geometry brushes, Modeling Mode | Blockout brushes with boolean cuts (6.15) | Missing | |
| Modeling in the editor | ProBuilder, Polybrush | Modeling Mode | Polygon editing, bevel, booleans and UV tools in the 3D tools; full modeling through the Kiln link (6.18, 6.17, new for polygon editing) | Missing | |
| Mesh painting | Polybrush | Mesh Paint Mode | Vertex color and texture painting on meshes (6.18, new) | Missing | |
| Mesh operations from code | - | Geometry Scripting | Mesh operations callable from game code and as actions (6.15, new) | Missing | |
| Mesh view | Model import settings | Static Mesh Editor | A mesh view: collision, LOD, materials, sockets (6.18, new) | Missing | |
| Modular snapping | ProGrids | Socket snapping | Snap points on patterns (6.18, new) | Missing | |
| Cables | - | Cable Component | Ropes on splines (6.9, 6.15) | Missing | |

## Visual effects

| Feature | Unity 6 | Unreal 5 | Lathe | State | Proof |
| --- | --- | --- | --- | --- | --- |
| GPU particles | Visual Effect Graph | Niagara | Effects graph simulated on the GPU (6.5) | Missing | |
| Processor particles | Particle System | Niagara CPU simulation, Cascade | Tick-side effects for outcomes that matter; processor simulation for small effects (6.5) | Missing | |
| Ribbons and trails | Trails, VFX Graph strips | Niagara Ribbon renderer | Ribbons (6.5) | Missing | |
| Mesh particles | Mesh output | Mesh renderer | Meshes (6.5) | Missing | |
| Particle lights | Light output | Light renderer | Lights (6.5) | Missing | |
| Particle decals | Decal output | Decal renderer | Decals (6.5) | Missing | |
| Particle collision | Depth and distance field collision | Depth buffer and distance field collision | Collision with depth and distance fields (6.5) | Missing | |
| Particle events | GPU events | Niagara events, Data Channels | Events between emitters and out to game code (6.5, new for game code) | Missing | |
| Grid simulations | - | Simulation Stages, Grid 2D and 3D | Grid stages in the effects graph (6.5, 6.7, new) | Missing | |
| Effect fluids | - | Niagara Fluids | Particle liquids and smoke (6.7) | Missing | |
| Flipbook baking | Flipbook Player, texture sheet animation | SubUV, Niagara Flipbook baker | Flipbook playback, and baking 3D effects into sheets (6.5, new for baking) | Missing | |
| Point caches | Point Cache Bake Tool | - | Point caches sampled from meshes (6.5, new) | Missing | |
| Effects debugger | VFX Control, debug views | Niagara Debugger, FX Outliner | Counts, bounds, timings, pause and step per effect (6.5, 6.20, new) | Missing | |
| Effect budgets | - | Effect Types, scalability | Budgets per effect type and tier (6.5, new) | Missing | |
| Effect templates | VFX templates | Emitter and system templates | Effect templates in the content browser (6.5, new) | Missing | |
| Effect parameters | Exposed properties | User Parameters | Effect fields bound to components (6.5) | Missing | |
| Effects in the interface | - | Niagara UI Renderer | Effects drawn inside the interface (6.12, new) | Missing | |
| 2D particles | Particle System in 2D | - | The same effects graph on flat content (6.4) | Missing | |

## Animation

| Feature | Unity 6 | Unreal 5 | Lathe | State | Proof |
| --- | --- | --- | --- | --- | --- |
| Animation clips | Animation Clips | Animation Sequences | Clips with skeletal, morph, property and sprite tracks (6.8) | Missing | |
| Keyframe editing | Animation window, Dopesheet | Animation editor, Sequencer keying | Animation editor with a dope sheet (6.18) | Missing | |
| Curves | Animation curves, Curves view | Curve Editor, animation curves | Curves with tangents (6.8) | Missing | |
| Animation events | Animation Events | Anim Notifies, Notify States | Events on clips, read in tick order (6.8) | Missing | |
| Animation compression | Keyframe reduction, compression settings | Animation Compression codecs | Clip compression (6.8) | Missing | |
| State machines | Animator Controller | Animation Blueprint state machines | State machines in the animation graph (6.8) | Missing | |
| Blend spaces | Blend Trees | Blend Spaces, Aim Offsets | Blend spaces (6.8) | Missing | |
| Layers and masks | Animator layers, Avatar Masks | Layered blend per bone, Slots | Layers and masks (6.8) | Missing | |
| Additive animation | Additive layers | Additive animations | Additive poses (6.8) | Missing | |
| Sync groups | - | Sync Groups, Sync Markers | Sync groups (6.8) | Missing | |
| Animation graph | Animator Controller graph | Animation Blueprints | Animation graph editor with live values (6.8, 6.18) | Missing | |
| Shared animation graphs | Animator Override Controller | Linked Anim Graphs, Linked Anim Layers | Graph instances with clip overrides and linked layers (6.8, new for linked layers) | Missing | |
| Montages | - | Animation Montages | One-shot clips with sections played over the graph (6.8, new) | Missing | |
| Clip choice tables | - | Chooser Tables | Tables that pick a clip from conditions (6.8, new) | Missing | |
| Root motion | Root Motion | Root Motion | Root motion fed to physics characters (6.8, 6.9, new) | Missing | |
| Motion warping | - | Motion Warping | Root motion bent to reach a target (6.8, new) | Missing | |
| Humanoid rigs | Humanoid Avatar | IK Rig | Humanoid skeleton definitions for retargeting (6.8) | Missing | |
| Retargeting | Humanoid retargeting | IK Retargeter | Retargeting between skeletons of different proportions (6.8) | Missing | |
| Mirroring | Mirror in Animator | Mirror Data Tables | Mirrored poses by a bone map (6.8, new) | Missing | |
| Inverse kinematics | IK in Animator, Animation Rigging | Two Bone IK, FABRIK, CCDIK, Full Body IK | Two-bone, chain, look-at, foot placement and full body (6.8) | Missing | |
| Rig constraints | Animation Rigging constraints | Control Rig constraints | Constraints in the animation graph (6.8, new) | Missing | |
| Rigging graphs | Animation Rigging | Control Rig | A rig graph for procedural and hand-keyed control (6.8, new) | Missing | |
| Animating in the editor with controls | - | Control Rig animation mode | Key rig controls in the scene view (6.18, new) | Missing | |
| Motion matching | - | Pose Search | Motion matching over a clip database, with build and inspect tools (6.8) | Missing | |
| Morph targets | Blend Shapes | Morph Targets | Morph targets (6.8) | Missing | |
| Pose assets | - | Pose Assets | Named poses blended by curves (6.8, new) | Missing | |
| Facial animation | - | MetaHuman face rig, Live Link Face | Face bone rigs and morphs; lip sync from audio (6.8) | Missing | |
| Lip sync | - | - | Lip sync from audio (6.8) | Missing | |
| Ragdolls | Ragdoll Wizard | Physics Assets | Ragdolls (6.8) | Missing | |
| Physics-driven animation | - | Physical Animation Component | Active ragdolls with motors toward the animated pose (6.8) | Missing | |
| Hit reactions | - | Physics blend weights | Hit reactions blended in physics (6.8) | Missing | |
| Secondary motion | - | AnimDynamics, Rigid Body node, Spring Controller | Springs, chains and secondary motion (6.8) | Missing | |
| Procedural legs | - | - | Procedural walk for many-legged things (6.8) | Missing | |
| Learned deformation | - | ML Deformer | Corrective shapes trained from simulated poses by a small own network (6.8, new) | Missing | |
| Deformers | - | Deformer Graph | Mesh deformers written in the shader language (6.5, 6.8, new) | Missing | |
| Character customization | - | Mutable | Character parts and morphs merged into one mesh and atlas at run time (6.8, new) | Missing | |
| Skin weight editing | - | Skeletal Mesh Editing Tools, Skin Weight painting | Weight painting in the 3D tools, or in Kiln through the link (6.18, new) | Missing | |
| Animation budgets | - | Animation Budget Allocator | Update rate per character by distance and budget (6.8, new) | Missing | |
| Animation sharing | - | Animation Sharing plugin | Shared poses and animation textures for crowds (6.5) | Missing | |
| Contextual animation | - | Contextual Animation | Paired animations aligned between characters and objects (6.8, new) | Missing | |
| Recording animation | Recorder animation clips, GameObject Recorder | Take Recorder | Record any field during play into a clip (6.8, 6.2, new) | Missing | |
| Animation preview | Animation preview window | Animation editor viewport | Preview world per editor view (6.2, 6.18) | Missing | |
| Stepped animation | - | - | Per-material stepped animation, on twos or threes (6.5, 6.6) | Missing | |
| Motion capture devices | - | Live Link with capture hardware | Live poses read from the open streaming protocols capture systems send (OSC and VRPN-style UDP streams), retargeted onto skeletons; tested with a sender inside the test on loopback (6.8, new) | Missing | |

## Physics

| Feature | Unity 6 | Unreal 5 | Lathe | State | Proof |
| --- | --- | --- | --- | --- | --- |
| Physics engine | PhysX, Unity Physics, Havok Physics for Unity | Chaos Physics | One solver core for 2D and 3D, written here and deterministic (6.9) | Missing | |
| Deterministic physics | Unity Physics (stateless), Havok | Chaos deterministic mode for networking | Every part deterministic, solved in sorted order (6.9, 3.2) | Missing | |
| Rigid bodies | Rigidbody | Simulated Physics Bodies | Rigid bodies (6.9) | Missing | |
| Collision shapes | Box, Sphere, Capsule, Mesh, Terrain, Wheel Colliders | Simple collision, complex collision | Sphere, capsule, box, convex hull, triangle mesh, height field, compound (6.9) | Missing | |
| Convex decomposition | - | Auto convex collision | Own convex decomposition (6.9) | Missing | |
| Physics materials | Physics Material | Physical Materials | Friction, bounce and surface kinds (6.9, new) | Missing | |
| Collision filters | Layer Collision Matrix | Collision channels and presets | Layers with a filter matrix (6.9) | Missing | |
| Triggers | Trigger colliders | Overlap events | Overlap events through the typed event queues (6.9, 6.2) | Missing | |
| Continuous collision | Continuous collision detection | CCD | Speculative contacts and time of impact (6.9) | Missing | |
| Sub-stepping | Fixed timestep | Physics Sub-Stepping | Sub-steps in the solver (6.9) | Missing | |
| Sleeping and islands | Sleeping | Sleep, islands | Islands and sleeping (6.9) | Missing | |
| Joints | Fixed, Hinge, Spring, Character, Configurable Joint | Physics Constraints | Fixed, hinge, slider, ball, cone, distance, spring, motor, gear, wheel and six-axis (6.9) | Missing | |
| Articulations | Articulation Body | - | Reduced-coordinate chains for robots and machines (6.9, new) | Missing | |
| Queries | Raycast, SphereCast, Overlap queries | Line, sweep and overlap traces | Ray, shape cast, overlap and closest point (6.9) | Missing | |
| Batch queries | RaycastCommand | Async traces | Queries in batches on jobs (6.9, 6.1, new) | Missing | |
| Character controller | Character Controller | Character Movement Component, Mover | Capsule controller with steps, slopes, platforms, crouch and swim (6.9) | Missing | |
| Vehicles | Wheel Collider | Chaos Vehicles | Wheels, suspension, tires, engine, gearbox and differential; tracked and hover (6.9) | Missing | |
| Cloth | Cloth | Chaos Cloth, Cloth Panel Editor | Cloth by position-based dynamics (6.9) | Missing | |
| Ropes and chains | - | Cable Component | Ropes and chains (6.9) | Missing | |
| Soft bodies | - | Chaos Flesh | Soft bodies (6.9) | Missing | |
| Destruction | - | Chaos Destruction, Geometry Collections | Pre-cut and run-time fracture with debris pooling (6.9) | Missing | |
| Fracture tools | - | Fracture Mode | Fracture tools in the 3D tools (6.9, 6.18, new) | Missing | |
| Physics fields | - | Physics Fields | Force and break fields as volumes (6.9, new) | Missing | |
| Ragdoll setup | Ragdoll Wizard | Physics Asset Editor | A ragdoll view to fit shapes and joints (6.8, 6.18, new) | Missing | |
| Fluids | - | Chaos Fluids | Particle liquids for looks; a tick-side solver for liquids that matter (6.7) | Missing | |
| Buoyancy | Water surface queries | Buoyancy Component | Buoyancy against water (6.5, 6.9) | Missing | |
| Moving platforms and frames | - | Based movement | Moving reference frames for ships and planets (6.9) | Missing | |
| Networked physics | - | Physics replication, networked physics | Physics state replicated and rolled back with the world (6.14) | Missing | |
| Physics debugger | Physics Debugger | Chaos Visual Debugger | Physics debug views, recorded with rewind (6.20, 6.2) | Missing | |
| Scenes with their own physics | Physics scenes | - | Several worlds, each with its own physics (6.2) | Missing | |

## Sound

| Feature | Unity 6 | Unreal 5 | Lathe | State | Proof |
| --- | --- | --- | --- | --- | --- |
| Sources and listeners | Audio Source, Audio Listener | Audio Component, listener | Voice components and listeners per view (6.10) | Missing | |
| Mixer | Audio Mixer | Submixes, Sound Classes | Mixer with buses and sends (6.10) | Missing | |
| Voice limits | Voice limits, priority | Sound Concurrency, virtualization | Voices with priorities and virtual voices (6.10) | Missing | |
| Snapshots and ducking | Mixer snapshots, ducking | Sound Mix, Audio Modulation | Snapshots and ducking (6.10) | Missing | |
| Parameter modulation | - | Audio Modulation | Parameters driven by curves, game values and buses (6.10, new) | Missing | |
| Effects | Audio effects on mixer groups | Submix effects, source effects | Equalizer, compressor, limiter, reverb, delay, chorus, distortion, pitch and time stretch (6.10) | Missing | |
| Convolution reverb | - | Convolution Reverb | Convolution reverb (6.10) | Missing | |
| Distance and cones | 3D sound settings, rolloff | Attenuation, Sound Attenuation assets | Distance curves and cones (6.10) | Missing | |
| Doppler | Doppler level | Doppler | Doppler (6.10) | Missing | |
| Head-related filtering | Spatializer plug-ins | Spatialization, built-in HRTF | Head-related filtering from Lathe's own head model (6.10) | Missing | |
| Occlusion | - | Occlusion traces | Occlusion from physics rays (6.10) | Missing | |
| Reverb zones | Audio Reverb Zone | Audio Volumes, reverb settings | Reverb zones (6.10) | Missing | |
| Ambisonics | Ambisonic audio clips | Soundfield submixes | Ambisonic beds decoded to the output (6.10, new) | Missing | |
| Random and sequenced sounds | Audio Random Container | Sound Cues | Sound containers: random, sequence, switch and layer (6.10, new) | Missing | |
| Procedural sound graph | - | MetaSounds | Synthesis graph of oscillators, FM, wavetables, noise, filters and envelopes (6.10) | Missing | |
| Granular playback | - | Granular synth | Granular playback (6.10) | Missing | |
| Sample-accurate timing | PlayScheduled, DSP time | Quartz | Sample-accurate scheduling and the sound clock (6.10) | Missing | |
| Interactive music | - | Harmonix music system | Layers and segments with beat-synced transitions and stingers; tempo maps (6.10) | Missing | |
| MIDI playback | - | Harmonix MIDI | MIDI with SF2 instruments (6.10) | Missing | |
| Streaming sound | Streaming load type | Stream caching | Streaming from packs (6.10) | Missing | |
| Compression formats | Vorbis, ADPCM, PCM | Vorbis, Opus, ADPCM, BINKA | Own encoders and decoders: Vorbis, Opus, ADPCM (6.10) | Missing | |
| Microphone input | Microphone | Audio Capture | Input streams on the sound device (6.1) | Partial | `sound_devices_list_with_names_and_formats` |
| Sound analysis | AudioSource spectrum data | Audio Synesthesia, envelope following | Loudness, onset and spectrum analysis on buses (6.10, new) | Missing | |
| Sound middleware | FMOD and Wwise integrations | FMOD and Wwise integrations | Not needed: the mixer, containers and synthesis graph cover the same work (6.10) | Missing | |
| Sound debugging | Audio profiler module | Audio Insights | Voice list, bus meters and timings in the profiler (6.20, new for the voice list) | Missing | |
| Latency calibration | - | - | Input and output latency calibration (6.10) | Missing | |

## Video

| Feature | Unity 6 | Unreal 5 | Lathe | State | Proof |
| --- | --- | --- | --- | --- | --- |
| Video playback | Video Player | Media Framework, Media Player | Video player decoding with Lathe's own code (6.12, new) | Missing | |
| Video codecs | H.264, H.265, VP8 through the platform | Platform codecs, Electra player | Own decoders for open codecs: AV1, VP9 and an own fast intra codec for cooked video (6.17, new) | Missing | |
| Bink video | - | Bink Video | Covered by the own codecs; Bink itself is a closed format (6.17, new) | Missing | |
| Video on surfaces | Video textures, render texture target | Media Textures | Video drawn into textures on any material (6.5, 6.12, new) | Missing | |
| Video in the interface | Video in UI | Media in UMG | Video content in the interface (6.12) | Missing | |
| Video with transparency | Alpha in VP8 and ProRes | Image sequence alpha | Alpha in the own intra codec (6.17, new) | Missing | |
| Image sequences | Image sequence import | Img Media | Image sequences as video (6.17, new) | Missing | |
| Streaming video from a web address | URL sources | Stream sources | Video read over HTTP (6.12, new) | Missing | |
| Startup movies | Splash Screen | Startup Movies | Startup video played before the first scene (6.17, new) | Missing | |
| Video sound | Video audio output | Media Sound Component | Video sound routed into the mixer (6.10, new) | Missing | |

## Interface

| Feature | Unity 6 | Unreal 5 | Lathe | State | Proof |
| --- | --- | --- | --- | --- | --- |
| Interface system | UI Toolkit, Unity UI | UMG, Slate | One retained interface system for games and the editor (6.12) | Missing | |
| Immediate-mode interface | IMGUI | Slate declarative syntax | An immediate-style API on top of the retained tree (6.12). Built for boxes, labels and buttons, with ids kept by key ([manual](manual/gui.md)); the rest of the widgets are missing | Partial | `gui_ids_follow_keys`, `gui_buttons_click_once` |
| Layout | Flexbox in UI Toolkit, Layout Groups | Panels: Canvas, Horizontal, Vertical, Grid, Overlay | Flex, grid, anchors and scrolling (6.12). Rows and columns with gaps, padding, growth and alignment, and scrolling columns that clip their children, are built; grid and anchors are missing | Partial | `gui_lays_out_rows_and_columns`, `gui_scrollers_scroll_and_clip` |
| Anchors and scaling | Rect Transform anchors, Canvas Scaler, Panel Settings | Anchors, DPI Scaling | Anchors and a DPI-aware scale (6.12) | Missing | |
| Style sheets | USS | Slate styles, widget styles | Style sheets, themes and states (6.12) | Missing | |
| Templates | UXML | Widget Blueprints | Interface documents in text with reusable parts (6.12, new) | Missing | |
| Visual designer | UI Builder | UMG Designer | Interface designer with live data (6.12) | Missing | |
| Data binding | Runtime data binding | UMG Viewmodel (MVVM) | Fields bound to components and resources (6.12) | Missing | |
| Interface animation | USS transitions, Animator on UI | UMG Animations | Transitions and animations that land on whole pixels (6.12) | Missing | |
| Text | TextCore, TextMeshPro | Text Block, Rich Text Block | Text with rich spans: plain text laid out with kerning and word wrap and drawn from a glyph atlas with sub-pixel placement is built; rich spans and shaping are not (6.12) | Partial | `layout_places_glyphs_with_kerning_and_lines`, `glyphs_draw_text_on_the_reference`, `glyphs_match_vulkan` |
| Distance-field fonts | TextMeshPro SDF font assets | Distance field fonts | Distance-field and direct outline drawing (6.4) | Missing | |
| Color emoji | Color emoji in TextCore | Emoji fonts | Color glyphs (6.4) | Missing | |
| Text fields and IME | TextField, InputField | Editable Text, IME | Text fields with IME support (6.12, 6.1) | Missing | |
| Lists and trees | ListView, TreeView, MultiColumnListView | List View, Tile View, Tree View | Virtual lists and trees (6.12) | Missing | |
| Clipping and masks | Mask, RectMask2D, overflow | Clipping, Retainer Box | Clipping and masks (6.12, new) | Missing | |
| Vector shapes | Vector API, Painter2D | - | Vector shapes: boxes, rounded boxes, ellipses, lines with caps, outlines and gradients drawn by signed distance are built; filled and stroked paths are not (6.12) | Partial | `shapes_resolve_edges_on_the_reference`, `shapes_match_vulkan` |
| 3D in the interface | Render textures in UI | Widget render targets | 3D views as interface content (6.12) | Missing | |
| Interface in the world | World Space UI | Widget Component | Interface on surfaces in the 3D scene (6.12) | Missing | |
| Focus and gamepad navigation | Navigation, Event System | Widget navigation, Common UI | Mouse, touch, keyboard and gamepad focus (6.12) | Missing | |
| Menus and screen stacks | - | Common UI activatable widgets | Screen stacks with input routing (6.12, new) | Missing | |
| Input prompts | - | Common UI controller data | Device glyphs for prompts (6.11) | Missing | |
| Safe areas | Screen.safeArea | Safe Zone | Safe areas in layout (6.12, new) | Missing | |
| Tooltips and context menus | Tooltips, ContextualMenuManipulator | Tooltips, menu anchors | Tooltips and context menus as interface modules (6.12). Tips on any node after a rest, wrapped and kept in the window; choice lists that open below or above; right-click menus in the editor's hierarchy ([manual](manual/gui.md#layout)). A context menu widget any game can place, and tips in games, come with the interface modules | Partial | `gui_tips_and_choices`, `shell_bar_tips_and_workspaces`, `shell_hierarchy_searches_renames_and_drags` |
| Drag and drop | Drag and drop events | Drag Drop Operation | Drag and drop inside the interface (6.12) | Missing | |
| Interface debugger | UI Toolkit Debugger | Widget Reflector | Interface debugger: tree, layout boxes, styles (6.12, new). The audit walks the laid-out tree and names text cut short, boxes that overlap or spill out of their parents and parts off the screen ([manual](manual/gui.md#the-audit)); every editor layout passes it at two sizes. A view of the tree, its boxes and styles is missing | Partial | `gui_audit_finds_trouble`, `shell_audits_clean` |
| Interface performance | UI Toolkit profiler markers | Invalidation, Slate Insights | Retained tree with invalidation; interface cost in the profiler (6.12, 6.20) | Missing | |
| Interface sounds | - | Common UI sounds | Interface sounds from styles (6.12, new) | Missing | |
| Heads-up display | Canvas | HUD class | Interface modules drawn over views (6.12) | Missing | |

## Input

| Feature | Unity 6 | Unreal 5 | Lathe | State | Proof |
| --- | --- | --- | --- | --- | --- |
| Input actions | Input System actions | Enhanced Input actions | Named actions and axes bound to any device (6.11). Buttons, axes and sticks bound to keys, mouse buttons, pad buttons, pad axes and sticks, key pairs and squares, kept in a line file and filling the world's `input` resource each tick ([manual](manual/input.md)); editing maps in the editor is missing | Partial | `actions_read_and_write_back`, `actions_sample_sticks_axes_and_buttons`, `actions_fill_the_input_resource` |
| Contexts | Action Maps | Input Mapping Contexts | Contexts with priorities (6.11). Named contexts switched on and off; priorities that let one context take a key from another are missing | Partial | `actions_follow_chords_and_contexts` |
| Triggers and modifiers | Interactions, Processors | Triggers, Modifiers | Chords, holds, taps, dead zones and curves (6.11). All five, plus scale, thresholds and a flipped y; their editor view is missing | Partial | `actions_press_hold_and_tap`, `actions_follow_chords_and_contexts`, `actions_sample_sticks_axes_and_buttons` |
| Rebinding | Interactive rebinding | Player Mappable Input | Run-time rebinding with a ready-made screen (6.11). Catching the next key, button or axis, rebinding and saving the map; the ready-made screen is missing | Partial | `actions_capture_for_rebinding` |
| Legacy polling | Input Manager | Raw key state | Raw device state for game code (6.11) | Missing | |
| Keyboard and mouse | Keyboard, Mouse | Keyboard, mouse | Keyboard and mouse (6.1) | Missing | |
| Gamepads | Gamepad support | Gamepad support | Gamepads through XInput and HID with own report readers (6.1). XInput pads are read from the system with hot-plug, seats, presses and battery; the DualShock 4, DualSense, Switch Pro and generic HID report readers are built; reading HID devices from the system is next | Partial | `pads_xinput_reads_every_control`, `pads_hub_follows_plugs_presses_and_rumble`, `pads_dualsense_reads_every_control_on_both_links`, `pads_generic_reads_every_button_hat_and_axis` |
| Joysticks and flight sticks | HID support | Raw Input plugin | HID joysticks and throttles (6.1) | Missing | |
| Racing wheels | HID support | Raw Input, force feedback plugins | Wheels with force feedback (6.1) | Missing | |
| Touch and gestures | Touchscreen, Enhanced Touch | Touch input, gestures | Touch with gestures (6.1, 6.11, new for gestures) | Missing | |
| Pen | Pen | Stylus Input plugin | Pen with pressure and tilt (6.1) | Missing | |
| Motion sensors | Accelerometer, Gyroscope | Motion input | Gyro on gamepads and phones (6.1) | Missing | |
| Rumble and haptics | Gamepad rumble | Force Feedback, Haptic Feedback Effects | Rumble, adaptive triggers and force feedback as curves (6.11). Timed two-motor rumble on XInput pads is built; curves, adaptive triggers and force feedback are next | Partial | `pads_hub_follows_plugs_presses_and_rumble` |
| Controller lights and touchpads | DualSense support | Game controller plugins | Lights and touchpads from own report readers (6.1) | Missing | |
| On-screen controls | On-Screen Stick and Button | Virtual Joysticks | On-screen sticks and buttons (6.11, new) | Missing | |
| Local players | PlayerInputManager | Local players | Devices assigned to local players (6.11, new) | Missing | |
| Input debugger | Input Debugger | showdebug enhancedinput | Device and action view in the profiler (6.11, 6.20, new) | Missing | |
| Input injection for tests | InputTestFixture | Input injection | Inputs sent from tests and over MCP (6.11, 6.19) | Missing | |
| Input recording | Input Recorder sample | - | Inputs recorded per tick for replays, tests and fuzzing (6.11). The world's `input` resource is recorded every tick with the world's hash, and Ember as modules replays identically; fuzzing from recorded inputs is missing | Partial | `ember_replay_round_trips`, `replays_play_back_to_the_same_hashes`, `ember_modules_replay_identically` |
| Fighting game input buffer | - | - | Input buffer with motion sequences (6.11) | Missing | |

## AI and navigation

| Feature | Unity 6 | Unreal 5 | Lathe | State | Proof |
| --- | --- | --- | --- | --- | --- |
| Navigation meshes | AI Navigation: NavMesh Surface | Navigation System, Recast navigation mesh | Navigation meshes from Lathe's own voxelizer (6.13) | Missing | |
| Rebuilding while running | NavMesh Surface runtime bake | Dynamic navigation mesh generation | Tiled meshes rebuilt while the game runs (6.13) | Missing | |
| Links | NavMesh Link, Off Mesh Links | Nav Link Proxy, Smart Links | Links (6.13) | Missing | |
| Areas and costs | NavMesh areas | Nav Areas, query filters | Areas and costs (6.13) | Missing | |
| Obstacles | NavMesh Obstacle | Nav Modifiers, dynamic obstacles | Obstacles that carve tiles (6.13, new) | Missing | |
| Agent sizes | Agent types | Supported Agents | Several agent sizes per world (6.13, new) | Missing | |
| Path following | NavMeshAgent | Path Following Component | Path following with smoothing (6.13) | Missing | |
| Hierarchical paths | - | Hierarchical pathfinding | Hierarchical search (6.13) | Missing | |
| Avoidance | NavMeshAgent avoidance | RVO, Detour Crowd | Avoidance for thousands of agents (6.13) | Missing | |
| Mass crowds | - | MassAI, ZoneGraph | Crowds with formations and lanes (6.13) | Missing | |
| Behavior trees | Behavior package | Behavior Trees | Behavior trees with an editor and live debugger (6.13) | Missing | |
| State trees | - | StateTree | State machines for decisions with an editor and live debugger (6.13) | Missing | |
| Utility scoring | - | - | Utility scoring (6.13) | Missing | |
| Goal planners | - | - | Goal planners (6.13) | Missing | |
| Perception | - | AI Perception | Sight, hearing, touch and memory (6.13) | Missing | |
| Position queries | - | Environment Query System | World queries that score positions (6.13) | Missing | |
| Smart objects | - | Smart Objects | Usable places and objects that agents reserve (6.13, new) | Missing | |
| AI debugging | Behavior debugger | Gameplay Debugger, Visual Logger | Live decision debuggers; debug drawing recorded with rewind (6.13, 6.20) | Missing | |
| Machine learning agents | ML-Agents | Learning Agents | Training of small policies from play and rewards on Lathe's own network code (6.13, new) | Missing | |
| Neural network inference | Inference Engine (Sentis) | Neural Network Engine | Own runner for small networks on the processor and the GPU, reading ONNX files (6.13, 6.17, new) | Missing | |
| Bots for tests and matches | - | - | Input-level bots (6.13) | Missing | |

## Gameplay frameworks

| Feature | Unity 6 | Unreal 5 | Lathe | State | Proof |
| --- | --- | --- | --- | --- | --- |
| Game rules framework | - | Gameplay Framework: Game Mode, Game State, Player State | Resources for game rules and player state; a starter module in the kits (5, 6.16, new for the starter) | Missing | |
| Player control | - | Player Controller, Pawn, possession | Input contexts bound to the entity a player controls (6.11, 6.16, new) | Missing | |
| Characters | Character Controller, starter assets | Character class, Character Movement Component, Mover | Characters kit: first-person, third-person, platformer, top-down (6.16) | Missing | |
| Abilities | - | Gameplay Ability System | Abilities kit: attributes, effects, tags, cooldowns with network prediction (6.16) | Missing | |
| Gameplay tags | - | Gameplay Tags | Hierarchical tags in the abilities kit (6.16) | Missing | |
| Ability cues | - | Gameplay Cues | Effects and sounds started from ability events (6.16, new) | Missing | |
| Feature modules | - | Game Features, Modular Gameplay | Modules turned on and off while running (5) | Missing | |
| Inventory | - | - | Items and saves kit: inventory and equipment (6.16) | Missing | |
| Save slots | - | SaveGame, save slots | Save slots with pictures, versioned saves (6.16) | Missing | |
| Dialogue | - | - | Branching dialogue graphs with conditions, voice and languages (6.16) | Missing | |
| Quests | - | - | Quest state in the dialogue and quests kit (6.16) | Missing | |
| Data tables | - | Data Tables, Curve Tables | Tables of reflected structs and curves (6.17) | Missing | |
| Game messages | - | Gameplay Message Router | Typed events between modules (6.2) | Missing | |
| Starter projects | Templates: 3D, 2D, first-person, third-person | Templates: First Person, Third Person, Top Down, Vehicle | Project templates built from the kits (6.18, 6.16). A 2D top-down starter with a moving player, made from the start page ([manual](manual/workshop.md#the-start-page)); the kit-built 3D, first-person and third-person starters are next | Partial | `project_starter_ships_and_plays` |
| Sample games | Sample projects | Lyra, City Sample, Content Examples | The twelve sample games (9). Ember, the stage 1 game, is built; the twelve follow in later stages | Partial | `ember_rules_hold`, `ember_draws_on_the_reference` |
| Genre kits | - | - | Fighting, rhythm, strategy, racing, turn-based, card, visual novel, roguelike (6.16) | Missing | |

## Networking

| Feature | Unity 6 | Unreal 5 | Lathe | State | Proof |
| --- | --- | --- | --- | --- | --- |
| Transport | Unity Transport | Net drivers, sockets | Reliable and unreliable channels over UDP with congestion control and fragmentation (6.14) | Missing | |
| Encryption | DTLS in Unity Transport | Packet handler encryption | Key exchange and encryption written here, checked against RFC vectors (6.14) | Missing | |
| Object replication | Netcode for GameObjects | Actor Replication, Iris | Fields marked in attributes, diffs against acknowledged state (6.14) | Missing | |
| Entity replication | Netcode for Entities | Iris replication system | The same replication over chunks (6.14) | Missing | |
| Remote calls | RPCs | RPCs | Network events (6.14) | Missing | |
| Relevance and priority | Network visibility, relevancy | Relevancy, Replication Graph, dormancy | Relevance, priority and quantization (6.14) | Missing | |
| Ownership | Ownership, authority | Network roles, authority | Ownership and authority (6.14) | Missing | |
| Shared authority | Distributed Authority | - | Authority handed between peers through the relay (6.14, new) | Missing | |
| Client prediction | Netcode for Entities prediction | Network Prediction, Character Movement prediction | Client prediction with server correction (6.14) | Missing | |
| Interpolation | Interpolation | Smoothing | Interpolation of others (6.14) | Missing | |
| Lag compensation | Netcode for Entities lag compensation | - | Lag compensation (6.14) | Missing | |
| Rollback | - | - | Rollback from the snapshot system, with input delay settings and a desync finder (6.14) | Missing | |
| Lockstep | - | - | Input-only lockstep (6.14) | Missing | |
| Dedicated servers | Dedicated Server build target | Dedicated servers | Headless server build (6.14) | Missing | |
| Listen servers and peer-to-peer | Host mode | Listen servers | A player hosts; peer-to-peer rollback (6.14) | Missing | |
| Relay | Relay service | Epic Online Services P2P relay | Relay server in the repository (6.14) | Missing | |
| Lobbies and sessions | Lobby service, Sessions | Online Sessions | Lobby server in the repository (6.14) | Missing | |
| Matchmaking | Matchmaker service | Online subsystem matchmaking | Matchmaker server in the repository (6.14) | Missing | |
| Join codes | Relay join codes | - | Join codes with no account (6.14) | Missing | |
| NAT traversal | Relay | EOS P2P NAT traversal | NAT traversal (6.14) | Missing | |
| Network simulation | Network Simulator | Network Emulation | Network simulator: delay, jitter, loss, reorder (6.14) | Missing | |
| Network profiling | Network Profiler, Runtime Network Stats Monitor | Networking Insights | Network on the profiler timeline (6.20) | Missing | |
| Server replays | - | Replay System | Server-side recordings, spectating, re-simulation (6.14) | Missing | |
| Server-side checks | - | - | Re-simulation to check a client's result (6.14) | Missing | |
| Web requests and sockets | UnityWebRequest | HTTP, WebSockets | HTTP and WebSocket clients on own sockets and encryption (6.14, new) | Missing | |
| Voice chat | Vivox | Voice chat interfaces | Opus voice chat with spatial playback (6.10) | Missing | |
| Game hosting service | Multiplay Hosting | - | Later: a paid outside service; the headless server runs on any machine | Later | |
| Platform online services | Unity Gaming Services | Online Subsystems, Epic Online Services | Later: accounts, friends and achievements are paid outside services | Later | |

## Cinematics

| Feature | Unity 6 | Unreal 5 | Lathe | State | Proof |
| --- | --- | --- | --- | --- | --- |
| Timeline | Timeline | Sequencer | Sequencer (6.8) | Missing | |
| Cameras and cuts | Cinemachine tracks | Camera Cuts track | Cameras and cuts (6.8) | Missing | |
| Shots and nesting | Nested timelines | Subsequences, shots | Sequences inside sequences (6.8, new) | Missing | |
| Event tracks | Signals, markers | Event tracks | Events (6.8) | Missing | |
| Sound tracks | Audio track | Audio track | Sound (6.8) | Missing | |
| Subtitles | - | Subtitles | Subtitles (6.8) | Missing | |
| Animation tracks | Animation track | Skeletal animation track, Control Rig track | Animation (6.8) | Missing | |
| Effects tracks | Particle and activation tracks | Niagara track | Effects (6.8) | Missing | |
| Property tracks | Animation of any property | Property tracks | Property clips (6.8) | Missing | |
| Custom tracks | Custom playables | Custom tracks | Modules add track kinds (6.8, new) | Missing | |
| Cinematic cameras | Physical Camera, Cinemachine | Cine Camera Actor | Physical camera (6.5) | Missing | |
| Rendering movies | Recorder | Movie Render Queue, Movie Render Graph | Offline frame render to images and video with high samples (6.8, 6.5, new) | Missing | |
| Render passes for compositing | Recorder AOVs | Render passes, Cryptomatte | Separate passes and id mattes from the offline render (6.5, new) | Missing | |
| Recording takes | Recorder | Take Recorder | Record play into a sequence (6.8, new) | Missing | |
| Virtual camera | Virtual Camera app | VCam | A camera driven by a gamepad or a phone page served over the local network (6.8, new) | Missing | |
| Compositing | Compositor | Composure | Layers of views and images combined in post (6.5, new) | Missing | |
| Scripting sequences | Timeline API | Sequencer scripting | Sequencer actions and MCP tools (6.8, 6.19) | Missing | |
| LED stage walls | - | nDisplay, In-Camera VFX | Clustered views: several processes each draw one off-axis slice of a shared camera, with frame lock over the network; tested with a cluster on loopback (6.5, 6.14, new) | Missing | |
| Lighting control rigs | - | DMX | DMX over Art-Net and sACN, sent and received from tracks and game code; tested on loopback (6.8, 6.14, new) | Missing | |
| Timecode and genlock | - | Timecode, genlock | Timecode read as LTC decoded from sound and MTC from MIDI messages, driving the sequencer clock; tested with LTC and MTC built inside the test (6.8, 6.10, new) | Missing | |
| Video input and output cards | - | Blackmagic and AJA media | Video in and out through the operating system's video capture interfaces in the OS layer; the test lists devices and is skipped when none are present (6.1, new) | Missing | |
| Virtual scouting | - | VR scouting | Later: needs a headset | Later | |

## Build and platforms

| Feature | Unity 6 | Unreal 5 | Lathe | State | Proof |
| --- | --- | --- | --- | --- | --- |
| Build profiles | Build Profiles | Project Launcher, packaging settings | Ship view and `lathe ship` per target (6.17). `lathe ship` for Windows from a project file with the game's name, window size, scene, module and action file, the editor's Ship button, and the Ship view with the folder, the report and the build's problems ([manual](manual/ship.md#the-ship-view), picture `docs/media/ship-view.png`); other targets are missing | Partial | `ship_bundles_run_on_their_own`, `ship_manifests_read_back`, `project_ships_from_the_editor`, `shell_ship_view_reports` |
| Windows | Windows player | Windows | Windows x64 and ARM64 (2, 6.17). Windows x64 games ship as a folder that runs on its own ([manual](manual/ship.md)); ARM64 is missing | Partial | `ship_bundles_run_on_their_own` |
| Linux | Linux player | Linux | Linux x64 and ARM64 (2, 6.17) | Missing | |
| Steam Deck | Linux player | Linux, Steam Deck | Steam Deck profile (11) | Missing | |
| macOS | macOS player | macOS | macOS with Metal (2, 6.17) | Missing | |
| iOS | iOS | iOS | iOS with Metal (2, 6.17) | Missing | |
| tvOS | tvOS | tvOS | tvOS from the iOS layer (2, new) | Missing | |
| Android | Android | Android | Android with Vulkan; APK and AAB written and signed here (2, 6.17) | Missing | |
| Chrome OS | ChromeOS | - | Chrome OS through the Android layer (2) | Missing | |
| Web | Web (WebGL, WebGPU) | - | Web on WASM and WebGPU (2) | Missing | |
| Embedded Linux | Embedded Linux | Linux ARM64 | Embedded Linux from the Linux layer (2, new) | Missing | |
| QNX | QNX | - | A stage 11 target behind the OS layer, built with QNX's free non-commercial SDK (2, 11, new) | Missing | |
| Consoles | PlayStation, Xbox, Nintendo Switch | PlayStation, Xbox, Nintendo Switch | Later: licensed SDKs and dev kits | Later | |
| Visual headsets as platforms | visionOS, Android XR, Meta Quest | Meta Quest, OpenXR | Later: needs a headset | Later | |
| Cross-building | Build Support modules | Remote builds, cross-compile toolchains | clang targets: one Windows machine builds every target (2) | Missing | |
| Cooking for a target | Build asset processing | Cooking | Cooking per target (6.17) | Missing | |
| One-command build | BuildPipeline, command line | BuildCookRun, BuildGraph | `lathe ship` (6.17). One command builds the game code optimized, bundles it with the player, the scene and the action file, and runs the bundle once to prove it ([manual](manual/ship.md)); cooking content is missing | Partial | `ship_bundles_run_on_their_own`, `ship_refuses_what_it_cannot_ship` |
| Package signing | Code signing, keystore | Signing settings | Package signing written here (6.17) | Missing | |
| Install chunks | Play Asset Delivery, on-demand resources | Chunk installs, ChunkDownloader | Packs by streaming order and install chunk (6.17) | Missing | |
| Size reports | Build report | Size Map, cook stats | Size report with each ship (6.17). Each ship lists every file it wrote with its size and the total in the Ship view ([manual](manual/ship.md#the-ship-view)); sizes per asset and per pack wait for packs | Partial | `project_ships_from_the_editor`, `shell_ship_view_reports` |
| Icons and splash screens | Player settings icons, Splash Screen | Platform icons, splash | Icons and splash pictures per target (6.17, new) | Missing | |
| Player settings | Player settings | Platform settings | Target settings documents (6.17) | Missing | |
| Device list | Build and Run, connected devices | Device manager, Turnkey | Devices in the ship view: run, attach, profile (6.17, 6.18, new) | Missing | |
| Builds across machines | - | Horde, Unreal Build Accelerator | Compile and cook jobs spread over machines on the local network (6.17, new) | Missing | |
| Cloud builds | Build Automation | - | Later: a paid outside service | Later | |
| Mods | - | Mod support through plugins | Data packs and signed code modules from players (6.17) | Missing | |
| Notifications | Mobile Notifications | Local notifications | Local notifications in the host layers (2, new) | Missing | |
| Deep links | Deep linking | Deep links | Launch arguments from links in each host layer (2, new) | Missing | |
| In-app purchases | In-App Purchasing | In-app purchases | Later: a store service | Later | |
| Ads | LevelPlay ads | Advertising plugins | Later: a paid outside service | Later | |

## Tools and profiling

| Feature | Unity 6 | Unreal 5 | Lathe | State | Proof |
| --- | --- | --- | --- | --- | --- |
| Profiler | Profiler window | Unreal Insights | Profiler: processor, GPU, memory, network and loading on one timeline (6.20) | Missing | |
| Per-system cost | Profiler markers | Trace events, stat groups | Per-system and per-pass cost (6.20) | Missing | |
| GPU profiling | GPU Usage module | GPU Visualizer, ProfileGPU | Per-pass GPU timings (6.20) | Missing | |
| Memory profiling | Memory Profiler | Memory Insights, LLM | Memory on the timeline; tags with counts exist today (6.20, 6.1) | Partial | `memory_counts_follow_use` |
| Comparing captures | Profile Analyzer | Insights comparison | Compare two captures (6.20) | Missing | |
| Loading profiling | Asset Loading profiler | Asset Loading Insights | Loading on the timeline (6.20) | Missing | |
| Profiling on a device | Profiler connected to a player | Insights over the network | Remote attach: profile a game on another machine (6.18) | Missing | |
| Frame debugger | Frame Debugger | RenderDoc plugin, GPU dump | Frame debugger: passes, draws, any target, pixel history (6.20) | Missing | |
| GPU crash breadcrumbs | - | GPU crash debugging, breadcrumbs | Markers written around passes so a GPU crash names the pass (6.20, new) | Missing | |
| Statistics overlays | Statistics window | stat commands | Overlays from the profiler (6.20) | Missing | |
| Console commands | - | Console | Console commands and settings (6.20) | Missing | |
| Crash reports | Cloud Diagnostics | Crash Reporter | Own stack walking, private symbols per build, a report folder with replay, picture and log (6.20) | Missing | |
| Crash collection service | Cloud Diagnostics service | Crash report server | Later: a hosted collection service; reports are files Lathe writes | Later | |
| Gameplay debugging | - | Gameplay Debugger | Inspect a running world from the editor or on screen (6.18, 6.20) | Missing | |
| Rewind debugging | - | Rewind Debugger | Rewind: scrub back, step a tick, see which system wrote a field (6.2) | Missing | |
| Visual logging | - | Visual Logger | Debug drawing from game code, recorded with rewind (6.20) | Missing | |
| Performance adapting to heat | Adaptive Performance | - | Quality tiers moved by frame time and device temperature (6.5, new) | Missing | |
| Mobile and remote tweaking | Unity Remote | Remote Control | Remote attach: inspect and tweak (6.18) | Missing | |

## Testing

| Feature | Unity 6 | Unreal 5 | Lathe | State | Proof |
| --- | --- | --- | --- | --- | --- |
| Unit tests | Unity Test Framework (edit mode) | Automation tests, Automation Spec, Low Level Tests | Self-tests: `lathe --self-test`, named sentence tests, a leak check per test; from the editor and MCP later (6.20, 8) | Partial | The runner, on every run |
| Play tests | Play mode tests | Functional Testing | Tests that run a world for some ticks and check it (6.20) | Missing | |
| Picture tests | Graphics Test Framework | Screenshot comparison | Golden frames per feature with a tolerance (8) | Missing | |
| Performance tests | Performance Testing package | Gauntlet, performance captures | Budget tests (8, 9) | Missing | |
| Replay tests | Input Recorder sample | - | Replays with a state hash per tick (6.2, 8). Ember's replay ends in a fixed hash in debug and release, and world replays check a hash every tick and name the first tick that differs; games played in the editor or over MCP are recorded with `play_record` and checked against changed code with `play_replay` ([manual](manual/workshop.md#play-tools)); the first system and field come next | Partial | `ember_replay_round_trips`, `replays_play_back_to_the_same_hashes`, `replays_find_the_first_tick_that_differs`, `playing_records_and_checks_replays` |
| Same results everywhere | - | - | Same-tick tests across systems, builds and thread counts (8) | Missing | |
| Fuzzing | - | - | Fuzzing with replay shrinking (6.20) | Missing | |
| Test runner view | Test Runner window | Session Frontend automation tab | Tests view in the editor (6.18) | Missing | |
| Tests in automation | Batch mode tests | Gauntlet, BuildGraph | Self-tests from the command line and MCP (6.19, 6.20) | Missing | |
| Code coverage | Code Coverage package | - | Coverage from clang instrumentation in development builds (6.20, new) | Missing | |
| Multiplayer tests | Multiplayer Play Mode | Multi-client automation | Several clients and a server in one process (6.2, 6.14) | Missing | |

## Languages

| Feature | Unity 6 | Unreal 5 | Lathe | State | Proof |
| --- | --- | --- | --- | --- | --- |
| String tables | Localization: String Tables | Localization Dashboard, String Tables | String tables (6.12) | Missing | |
| Text gathering | - | Text gathering | Text fields marked for translation gathered by the reflection generator (6.12, 5, new) | Missing | |
| Plurals and formatting | Smart Strings | Text formatting, plural forms | Plurals, numbers and dates per language (6.12) | Missing | |
| Language assets | Asset Tables | Asset localization | Per-language assets (6.12) | Missing | |
| Right-to-left text | Right-to-left in TextCore | Bidirectional text | Right-to-left and bidirectional lines (6.4, 6.12) | Missing | |
| Complex scripts | - | HarfBuzz shaping | Own shaping: kerning, ligatures, marks, then Arabic and Indic (6.4) | Missing | |
| Font fallback | Fallback font assets | Composite Fonts | Font fallback (6.12) | Missing | |
| Pseudo-localization | Pseudo-Localization | Pseudo-localization preview | Pseudo-languages that stretch and accent text (6.12, new) | Missing | |
| Translation files | XLIFF, CSV, Google Sheets | PO files | PO, XLIFF and CSV in and out (6.12, new) | Missing | |
| Translation editor | Localization Tables window | Translation Editor | Language view in production tools (6.18) | Missing | |
| Voice per language | Localized audio | Localized Dialogue Waves | Voice and languages in dialogue (6.16) | Missing | |
| Switching language while running | Locale selection | Culture switching | Language switch with no restart (6.12, new) | Missing | |
| Sorting and case by language | .NET culture | ICU | Collation and case rules from the Unicode data (6.1, new for collation) | Missing | |

## Access

| Feature | Unity 6 | Unreal 5 | Lathe | State | Proof |
| --- | --- | --- | --- | --- | --- |
| Screen readers | Accessibility module for screen readers | Slate screen reader support | Screen reader output (6.12) | Missing | |
| Text to speech | - | Text To Speech | Own speech synthesizer for menus and chat (6.12, new) | Missing | |
| Color vision filters | - | Color deficiency correction | Color filters (6.12) | Missing | |
| Text scale | Font scale settings | DPI scale | Text scale (6.12) | Missing | |
| Subtitles and captions | - | Subtitles | Subtitles and captions (6.12) | Missing | |
| Hold to toggle | - | - | Hold-to-toggle (6.12) | Missing | |
| Flash checks | - | - | Checks of captured frames for harmful flashes and patterns (6.12, 6.20, new) | Missing | |
| Remapping for access | Rebinding | Player Mappable Input | Rebinding of every action (6.11) | Missing | |

## XR

| Feature | Unity 6 | Unreal 5 | Lathe | State | Proof |
| --- | --- | --- | --- | --- | --- |
| OpenXR | OpenXR plug-in | OpenXR | Later: needs a headset to prove | Later | |
| Interaction toolkit | XR Interaction Toolkit | VR Template, XR interaction | Later: needs a headset to prove | Later | |
| Hand tracking | XR Hands | OpenXR hand tracking | Later: needs a headset to prove | Later | |
| Stereo rendering | Single Pass Instanced | Instanced Stereo, Mobile Multi-View | Later: needs a headset to prove | Later | |
| Foveated rendering | Foveated rendering | Foveated rendering | Later: needs a headset to prove | Later | |
| Augmented reality | AR Foundation | ARKit and ARCore support | Later: needs an AR device to prove | Later | |
| Mixed reality | Passthrough, PolySpatial | Passthrough | Later: needs a headset to prove | Later | |
| Device simulation | XR Device Simulator | VR Preview | Later: needs a headset to prove | Later | |

## Services and collaboration

| Feature | Unity 6 | Unreal 5 | Lathe | State | Proof |
| --- | --- | --- | --- | --- | --- |
| Live editing together | - | Multi-User Editing | Live sessions with presence, join codes and per-person undo (6.19) | Missing | |
| AI help in the editor | Unity AI Assistant | - | Every action is an MCP tool; any outside AI client can build and play (6.19). `lathe --mcp` serves every action as a tool to any MCP client, makes its changes as journal steps in the client's name and logs each call ([manual](manual/workshop.md#mcp)), and play tools let it start, step, hold actions in, take pictures of, read, record and replay the game ([manual](manual/workshop.md#play-tools)); an assistant view inside the editor is missing | Partial | `mcp_calls_actions_and_keeps_a_feed`, `playing_answers_over_mcp`, `playing_takes_pictures`, `playing_records_and_checks_replays` |
| AI activity view | - | - | Activity feed of each tool call with client names (6.19) | Missing | |
| Generated assets service | Unity AI Generators | - | Later: a paid outside service | Later | |
| Analytics | Analytics | Analytics providers | Later: a paid outside service | Later | |
| Cloud save | Cloud Save | EOS Player Data Storage | Later: a paid outside service | Later | |
| Cloud code and remote settings | Cloud Code, Remote Config | - | Later: paid outside services | Later | |
| Leaderboards and achievements | Leaderboards | EOS leaderboards and achievements | Later: paid outside services | Later | |
| Accounts | Authentication | Epic Account Services | Later: a paid outside service | Later | |
| In-game economy | Economy | - | Later: a paid outside service | Later | |
| Content delivery service | Cloud Content Delivery | - | Later: a paid outside service; packs download from any web host (6.17) | Later | |
| Hosted version control | Unity Version Control | - | Later: a paid outside service; Lathe drives git (6.18) | Later | |
| Anti-cheat service | - | Easy Anti-Cheat | Later: a paid outside service; server-side re-simulation covers server games (6.14) | Later | |
| Streaming the game from a server | - | Pixel Streaming | Frames encoded with the own video codec and sent to a browser page (6.14, 6.17, new) | Missing | |

## Beyond both

The features of the plan's section 4: things games are known for that took a custom engine or deep engine changes, built into Lathe. Neither Unity 6 nor Unreal 5 has them built in; where one has a partial piece, the last column says which. They are not counted in the summary.

| Lathe feature | Games known for it | Closest in Unity 6 or Unreal 5 | State |
| --- | --- | --- | --- |
| Flats, turned sprites and depth sprites: pixel art lit by real 3D lights (6.6) | Eastward, Dead Cells, Octopath Traveler, Hades | Sprites in a 3D scene with hand-made lit shaders | Missing |
| Flatten: 2D collision made from the 3D scene as seen along the camera (6.6) | Fez, Crush, Paper Mario | - | Missing |
| Grain worlds: every pixel simulated (6.7) | Noita | - | Missing |
| Voxel volumes with destruction and ray-traced light (6.7) | Teardown, Red Faction | Unreal's Chaos Destruction breaks meshes, not volumes | Missing |
| Living terrain: water, lava and sand that flow and erode during play (6.7) | From Dust | Unreal's water fluid simulation is local and for looks | Missing |
| Deterministic tick: rollback and lockstep are settings (6.14, 3.2) | Skullgirls, Street Fighter 6, Factorio | Unity Physics is stateless for netcode; neither has rollback or lockstep built in | Missing |
| Rewind as a game feature and a debugger (6.2) | Braid, Forza Horizon, Prince of Persia | Unreal's Rewind Debugger replays recorded data but cannot restore a game | Missing |
| Portals that carry drawing, physics, sound and navigation (6.15) | Portal, Antichamber, Manifold Garden | Scene captures to textures, by hand | Missing |
| Nested scenes drawn and simulated at any scale (6.15) | Cocoon, Patrick's Parabox, Maquette | - | Missing |
| A million things at once: chunked data, jobs on every core, GPU-driven drawing, flow fields (6.2, 6.13) | Factorio, They Are Billions, Total War | Unity Entities and Unreal Mass, without flow fields | Missing |
| Planets and space without seams: 64-bit positions and moving reference frames (6.15) | Kerbal Space Program, Outer Wilds | Unreal's Large World Coordinates, without moving frames | Missing |
| 3D that reads as drawn: stepped animation, editable shading normals, line drawing (6.5, 6.8) | Guilty Gear Xrd, Hi-Fi Rush | - | Missing |
| Music-exact timing: the sound clock can drive the tick, with latency calibration (6.10) | Crypt of the NecroDancer, Beat Saber | Unreal's Quartz schedules sounds but does not drive game time | Missing |
| Active ragdolls: motors follow the animation (6.8, 6.9) | Gang Beasts, Exanima, Human Fall Flat | Unreal's Physical Animation Component, not deterministic | Missing |
| A level editor inside the game: editor views ship in games (3.5) | Super Mario Maker, Trackmania | - | Missing |
| Glyph grids: worlds made of text (6.4) | Dwarf Fortress, Caves of Qud | - | Missing |
| Era looks: vertex snapping, affine textures, palettes, dithering, scanlines (6.6) | PS1- and N64-style games | - | Missing |
| Views with split lines that move (6.5) | LEGO games, It Takes Two | Fixed split-screen rectangles | Missing |
| Distance-field sculpt volumes (6.7) | Dreams | - | Missing |
| Gaussian splat import and drawing (6.5) | Splat viewers | Outside plugins only | Missing |
| An AI that can build and play: every action is an MCP tool (6.19) | None | - | Missing |
| Working in the same scene together, with each person's AI activity (6.19) | Unreal Multi-User Editing on a local network | Unreal Multi-User Editing, without AI activity or join codes | Missing |