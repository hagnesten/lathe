# The world

`src/world` holds all game state. The rule from the plan: world state is plain data in chunks, the engine owns all of it, and game code owns none. Save, undo, replication, rollback, replay and live code are then all copies and diffs of the same memory.

## Pieces

| Piece | What it is |
| --- | --- |
| World | One self-contained simulation. A process may hold many (a server and four clients in the editor, a preview per view). No global state: everything hangs off the world. |
| Entity | A 64-bit id: a 32-bit index and a 32-bit generation. Indexes are reused in a fixed order (last freed, first reused), so two machines that do the same things hand out the same ids. |
| Component | A plain struct, trivially copyable. Its type record holds name, size, alignment, the fields with offsets and types, a layout hash, and the byte ranges that hold real data (padding left out). |
| Kind | Tick components are simulation state. Frame components are presentation state (interpolated transforms, particle state that does not matter to the outcome). The two never mix: see "Two clocks". |
| Table | All entities with exactly the same set of component types. A table stores rows in chunks. |
| Chunk | 16 KB of memory holding a fixed number of rows as one array per component plus an array of entity ids. Each array carries the tick at which it was last written. |
| Resource | One instance of a struct per world (settings, time, input state). |
| Event | A typed message. Written in one phase, read in the next, in a fixed order. |
| Store | World-owned memory for variable-size data: per-entity buffers and texts. Components refer into it by handle (page and offset), never by pointer, so a copy of the world's pages is a working copy of the world. |

## Changing the world

| Operation | When it happens |
| --- | --- |
| Write a component of an existing entity | Immediately, in place, by a system with write access |
| Create or destroy an entity, add or remove a component, change a buffer's size | Recorded as a command and applied at the next sync point. Commands from parallel work are applied in a fixed order: by system, then by chunk, then by row. |
| Sync points | Between phases, and wherever a system asks for one before it runs |

Adding or removing a component moves the entity's row to another table. Rows stay packed: removing a row moves the last row of that chunk into its place.

## Queries

A query names components to read, components to write, and filters (`with`, `without`, `changed`, `added`). The world keeps the list of matching tables per query and updates it when a table is created. Iteration walks chunks and hands out typed array pointers; the inner loop is a loop over plain arrays. `changed` skips chunks whose array was not written since the system last ran.

## Two clocks

| Phase | Clock | May read | May write |
| --- | --- | --- | --- |
| `input` | Frame | Devices, frame and tick state | Input resources |
| `before_tick`, `tick`, `after_tick` | Tick (fixed step; zero or more per frame) | Tick components, tick resources, input sampled for this tick | Tick components, tick resources, events |
| `frame` | Frame | Everything | Frame components, frame resources |
| `draw` | Frame | Everything | Nothing in the world; fills the renderer's lists |

The checker in the reflection generator enforces the table: a tick system that names a frame component does not compile. That is what makes the simulation the same everywhere: nothing a tick system can see depends on frame rate, the wall clock or the machine.

A tick component may be marked interpolated. The world then keeps last tick's value, and frame systems read a blend of the two for the current point between ticks.

## Systems and the schedule

A system is a function plus a record: name, phase, what it reads and writes (components, resources, event types), order constraints (`before`, `after`), and whether its query may be split across cores.

Within a phase the order is: explicit constraints first, then module order, then the order of declaration. Two systems run at the same time only if neither writes what the other touches. The result is the same as running them one after another in that order, for any number of cores. A system marked parallel has its chunks handed to jobs; each job writes only its own chunk and its own command list.

The schedule is built once per change of the system set (startup, a module reload) and stored as a graph the job system runs.

## Snapshots

| Operation | How |
| --- | --- |
| Copy | Copies chunks, the store's pages, resources, pending events and the entity table. With a base snapshot given, only arrays written since the base are copied. |
| Restore | Writes them back. Tables that did not exist in the snapshot are emptied. |
| Hash | A 64-bit hash over tick state only, field ranges only (never padding), in table and chunk order. Two machines in the same state give the same hash. |
| Diff | The arrays and rows that differ between two snapshots; the base for undo and replication. |
| Ring | The last N ticks for rewind and rollback. Restoring tick T and running forward with the recorded inputs reproduces the present exactly; a test checks this on every sample. |

## Links, hierarchy, transforms

- A field of type `entity` is a link. Links are remapped when a pattern is instantiated or a scene is loaded, and a link to a dead entity reads as none.
- `parent` is a link component; the world keeps each parent's child list in the store. Children are ordered by a sibling index, never by memory order.
- Transforms: `position`, `rotation`, `scale` in 3D and `position_2d`, `rotation_2d`, `scale_2d` in 2D are tick components. Positions are 64-bit. World-space matrices are computed parents-first by a built-in system and are frame components when used for drawing.

## Reading and writing worlds

| Form | Used for | Notes |
| --- | --- | --- |
| Binary | Snapshots, saves, replication, cooked scenes | Type records travel with the data (names and layout hashes). On load, a type whose layout changed is converted field by field by name; fields can declare old names. |
| Lines (`stock/formats/lines`) | Scenes and patterns in a project | One fact per line and stable ids, for small diffs and clean merges. Values are written with the shortest exact number form. |

## Replays

A replay is the starting snapshot plus, per tick, the sampled inputs and the world hash. Playing it back and comparing hashes finds the first tick, and then the first system and field, where two builds or two machines disagree.

## Folders

| Folder | Holds |
| --- | --- |
| `src/world/types` | Type records, registration, field ranges |
| `src/world/entities` | Ids, generations, the entity table |
| `src/world/tables` | Tables, chunks, row moves |
| `src/world/store` | Pages for buffers and texts, handles |
| `src/world/queries` | Matching and iteration |
| `src/world/commands` | Deferred changes and their ordered merge |
| `src/world/resources`, `src/world/events` | Singletons and typed queues |
| `src/world/schedule` | Phases, the system graph, running it on jobs |
| `src/world/snapshots` | Copy, restore, hash, diff, ring |
| `src/world/links` | Remapping, hierarchy, transforms |
| `src/world/binary`, `src/world/lines` | The two stored forms |
| `src/world/replays` | Recording and playback |
