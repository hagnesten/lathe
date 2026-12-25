# The profiler

Where each frame's time and memory go: every thread's markers, the graphics card's passes, memory by tag and file loads on one timeline, a ring of recent frames, captures saved in Lathe's own format, and the stats drawn over the Game and Scene views (`src/tools/profiler`, `src/gpu/timing`, `src/workshop/profiling`, `src/workshop/views/profiler`, `src/workshop/overlaying`).

## The Profiler view

![The Profile workspace: the game playing above, the Profiler below with its frame chart, the picked frame's timeline with a lane for each thread, and the marker table](../media/profiler.png)

The Profiler is a tab view like the others. `workspace_use name=Profile` arranges the game and scene views over the Profiler and the Console, with the hierarchy and inspector at the sides; `view_show view=profiler` opens it beside the Console in any workspace.

| Part | Shows and does |
| --- | --- |
| Bar | Record, which becomes Pause while recording; Clear; Open capture, which picks a `.profile` file with the system's file dialog, or writes `profiler_open file=` into the console's command line where there is none; Save capture, which writes `profiler_save file=` into the console's command line; how many frames the ring keeps, 120 to 4000, where picking a size starts a fresh recording; Slowest frame; and the picked frame's time, graphics card time, ticks and draw calls, or the picked marker's times |
| Frame chart | One bar for each kept frame, the newest on the right, its height the frame's time, stacked by the kinds of the main thread's outermost markers and topped in gray by time no marker covers. Lines mark 60 and 30 frames a second, the gold line is the total memory of each frame, and the picked frame is outlined. A click, or a drag along the chart, picks a frame with `profiler_pick` |
| Timeline | The picked frame. A ruler in milliseconds or microseconds over a lane for each thread that marked anything, the main thread first, its markers nested in rows; then the graphics card's passes on its own clock, the files loaded by any thread, the memory of each tag as a strip sized by bytes, the sound, with the voices heard and silent and a level bar for each bus of the mixer, and the network. The wheel zooms around the pointer and a drag pans, both through `profiler_view`; a double click fits the whole frame; Shift and the wheel, or the wheel over the lane names, scrolls the lanes. A click on a marker or pass picks it: its name, length, self time, start and thread show in the bar, and every marker of the same name is outlined |
| Marker table | Each marker name in the picked frame with its kind, calls, self time and total time, the kind's color beside it. A click on Marker, Calls, Self or Total sorts by it with `profiler_sort`, and a second click turns the order around; a click on a row outlines that marker in the timeline |

When lanes are out of sight, a thin bar at the right edge of the timeline shows how far it is scrolled.

For a shot of the editor, `--profile N` plays the game for N frames before the shot with the profiler keeping all of them, each frame built, painted and drawn as in the editor's window on the graphics card, or on the reference renderer when there is no Vulkan device, and then picks a recent frame. It prints the processor time a frame took to play, to build the interface and to draw, and the slowest frame; the shot itself is drawn by the reference renderer.

## Recording

Recording keeps a ring of the newest frames, 300 unless `frames` says otherwise. A frame is one pass of the editor's loop: the window's events, the game's ticks, building the interface, painting, drawing, presenting and waiting for the frame rate cap, each marked, so the frame's time is the time from one frame to the next. Pausing keeps the frames to look at; recording again goes on from where it stopped, with the frame numbers following on. The ring starts empty again when its size changes, after a capture was opened, or with Clear.

Each frame also keeps the draw calls and triangles the graphics device counted, the entities in the world, the ticks run, the voices heard and silent, every bus's peak level since the frame before ([sound.md](sound.md#the-mixer-view)), and the bytes and blocks of every memory tag ([memory](#memory-loading-and-network)).

### What is marked

| Kind | Marked |
| --- | --- |
| `tick` | Each game tick while playing |
| `phase` | Each phase of the world's schedule that has systems in it: `input`, `before_tick`, `tick`, `after_tick`, `frame` and `draw` |
| `system` | Every world system, by its name, on the thread that ran it, so systems run as jobs on the pool show on the workers' lanes |
| `pass` | The processor side of drawing: every frame graph pass by its name, and the renderer's own steps, `canvas upload`, `canvas draw`, `3d scenes`, `2d lights`, `sun shadow`, `lamp shadows`, `bloom` and `post finish` |
| `load` | Every picture, model, model picture, sky, sound and map read from a file, named by its path, on any thread |
| `editor` | The editor's own frame: `window events`, `shell` and each view by its title, `paint`, `present`, and `profiler collecting` for the profiler's own work at the end of each frame |
| `wait` | Waiting for the frame rate cap |
| `code` | Anything else that is marked |

### Markers in engine code

```cpp
#include "tools/profiler/marks/marks.h"

tools::mark_scope marked ( "pathfinding", tools::mark_group::CODE );
```

A marker lasts until the end of its block. Its name must outlive the frame: a string literal, or a name made with `tools::marks_text ( text )`, which keeps a copy while the profiler records. Markers can be made on any thread; each thread writes to a lane of its own, a ring of 16,384 events taken at the end of every frame, so threads never wait on each other. A lane that fills drops whole markers rather than halves of them and counts what it dropped. A marker that is still open when a frame ends is cut at the frame's edge and goes on in the next frame, counted as a call in the frame it began in.

### What recording costs

While nothing records, a marker reads one flag and does nothing else. While recording, it reads the clock twice and writes two events into its thread's lane. The budget test holds recording to under 5% of a tick of 100 systems that each run for 10 microseconds and under 0.5 ms of an editor frame (15% and 2 ms in debug builds); on the reference machine the tick took 1.002 ms without recording and 1.007 ms with it, and the editor frame 0.094 ms both ways.

## The graphics card lane

Every pass is timed on the graphics card under its name: each `pass_begin` to `pass_end`, and each frame graph pass as a whole. On Vulkan these are timestamp queries written before and after the pass and read back when the frame's turn comes around again, two frames later, so the lane fills a moment after the frame is drawn; the queries are reset from the processor, which needs Vulkan 1.2's `hostQueryReset`. The reference renderer stamps its own clock as it reaches each pass, so its lane shows how long the processor took to draw them. A device that writes no timestamps, or cannot reset them, leaves the lane with the reason. Times in the lane run on the graphics card's own clock from the frame's first pass. Lathe has no Direct3D 12 backend, so Vulkan and the reference renderer are the two that are timed.

## Memory, loading and network

Every memory tag is read at the end of each frame, its bytes and its blocks, the profiler's own lanes under `profiler`. The timeline shows the picked frame's tags as a strip, the largest first, and the frame chart draws the total of each frame as a line. The loading lane shows the `load` markers of every thread. The network lane shows the traffic of a server or client that is running, and says so when there is none. The last press lane shows where the time of the newest key or mouse button press in the game went, until the picture that shows it and until the server's answer ([where a press goes](networking.md#where-a-press-goes)).

### Memory budgets

Each memory tag can have a budget in megabytes, set under Memory budgets in the project's settings, where every row also says how much the tag holds now, or with an action:

```
project_set field=memory.sound value=64
```

The project file keeps it as `memory sound 64`, and 0 takes the budget away. While the game plays in the editor, a tag that goes over its budget is reported once in the Log as a warning, with what it holds and what it may hold. It is reported again only after it has fallen below 95% of the budget and gone over once more. The timeline's memory strip shows a tag that is over its budget in red. The tags count the whole program, so what the editor itself holds under a tag is part of the number.

### Memory left behind

`--leaks` after any command, or after a shipped game's program, reports the memory still held when it ends, by tag, on the error stream:

```
3 memory blocks were left behind, 99 KB
  sound: 2, 1 KB
  world: 1, 98 KB
```

A command that succeeded but left memory behind then returns 1, so a build script can check for it. The self-tests check the same after every test.

## Captures

`profiler_save` writes the kept frames to a `.profile` file and `profiler_open` reads one back, stopping any recording. A capture is little-endian:

| Part | Holds |
| --- | --- |
| Header | `LPROFILE`, version 4, the counts of frames, names, lanes and memory tags, and flags, which are 0 |
| Names | Each marker and pass name as a 16-bit length and UTF-8, at most 1,024 bytes |
| Lanes | Each thread's name and id |
| Memory tags | Each tag's name, then the graphics card note and the network note |
| Frames | Each frame's number, start, length, draw calls, triangles, entities, ticks, bytes sent and received, the clients, round trip, loss, snapshot size and corrections of a networked game, voices heard and silent, the seven parts of the last press in microseconds, graphics card frame and time, the bytes and blocks of every tag, then its markers (start, length, self time, name, lane, depth, kind, value and flags, 40 bytes each), its passes (start, length, name and depth, 24 bytes each) and its bus levels (name and decibels, 8 bytes each) |
| Checksum | CRC-32 of everything before it |

A file that is too short, has another magic number or version, fails its checksum, claims more frames, markers or passes than it holds, names a name or lane that is not there, has frames out of order or a marker that does not fit inside its frame, or has bytes left over is refused, and the reason is shown. Comparing two captures and profiling a game on another machine are not built yet.

## Actions

| Action | Does |
| --- | --- |
| `profiler_record [frames=300]` | Records, or resumes a paused recording; `frames` keeps 2 to 4000 frames and starts fresh |
| `profiler_pause` | Stops recording and keeps the frames |
| `profiler_clear` | Drops every frame; recording goes on if it was on |
| `profiler_save file=run` | Writes the frames to `run.profile`, inside the project when the path is relative |
| `profiler_open file=run` | Reads a capture |
| `profiler_pick frame=slowest` | Picks a frame by number, or `newest`, `oldest` or `slowest` |
| `profiler_view from=2 span=0.5` | Shows half a millisecond of the picked frame from 2 ms in; `span=0` fits the frame |
| `profiler_sort column=self [order=down]` | Sorts the marker table by `name`, `calls`, `self` or `total` |
| `profiler_report [frame=slowest]` | Answers with a frame's time, passes, memory and costliest markers as text, for agents and logs |
| `game_stats [shown=on\|off]` | Shows or hides the stats over the Game view |
| `scene_stats [shown=on\|off]` | Shows or hides the stats over the Scene view |

They need the editor's window, are not undo steps, and are in the Profile menu (`game_stats` is in Play), the finder and MCP as `lathe_profiler_record` and so on.

## Statistics overlays

Stats in the Game view's bar and the Scene view's mode buttons show, in the view's top right corner, the profiler's frames a second and mean frame time with the slowest of the last 30 frames, the tick's time and ticks a frame, draw calls and triangles with the graphics card's time and how large 3D is drawn when that is less than the whole picture, the entities and memory, and the three costliest systems. Turning one on starts the profiler recording unless it was paused or a capture is open, which the stats then say.