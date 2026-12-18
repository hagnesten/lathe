# The world

`src/world` holds all game state as plain data in chunks; the design and the reasons are in [design/world.md](../design/world.md). This page covers what is built: type records, entity ids, tables and chunks, changing entities, queries, deferred commands, resources, events, systems and the schedule, snapshots, the store for buffers and texts, links, the hierarchy and transforms, scenes as lines, the binary form and replays. Game code reaches the world through the reflection generator and modules next.

## Type records

Every component, tag, resource, event and value type the world stores has a `type_record` in the world's `type_registry` (`src/world/types`). The reflection generator will write these from game code; engine code and tests register them by hand.

| Field | Holds |
| --- | --- |
| `name`, `role` | The name, and whether it is a `COMPONENT`, `TAG` (no data), `RESOURCE`, `EVENT` or `VALUE` (a struct used inside others) |
| `size`, `align` | Bytes and alignment (a power of two up to 64; size up to 8192 and a multiple of the alignment) |
| `clock`, `interpolated` | `TICK` or `FRAME` state, and whether last tick's value is kept for blending |
| `fields` | Name, kind, offset, element count, nested record for `RECORD` fields, and `was` for a former name |
| `defaults` | The bytes a new component starts as; when none are given, zeros with each nested record's defaults in place |
| `ranges` | The byte ranges that hold data, worked out from the fields, nested records included, merged and sorted. Padding is never in them, so hashing, diffing and copying never see it |
| `layout_hash` | A hash of the size, alignment and each field's name, kind, offset and count (nested records by their own hash); the type's own name is not in it. Data whose type changed hash is converted field by field by name |

Field kinds: `BOOLEAN`, whole numbers of 8 to 64 bits signed and unsigned, `FLOAT32`, `FLOAT64`, `ENTITY` (a link), `TEXT` and `BUFFER` (handles into the world's store), `ASSET`, `ENUM` and `RECORD`. `types_builtin` registers `vector2`, `vector3`, `vector4`, `quaternion` (defaulting to the identity), `vector2d` and `vector3d` as values.

`types_add` refuses a record with a name already used, an alignment or size out of range, fields with no name, the same name twice, no elements, an unregistered nested type, an alignment stricter than the type's, an offset out of alignment or past the end, or overlapping another field; the reason names the type.

## Entities

An `entity` is a 32-bit index and a 32-bit generation (`src/world/entities`); the empty id has generation 0. Destroying an entity moves its slot's generation on and puts the index on a free list that is used last-freed-first, so two machines doing the same things hand out the same ids, and an old id of a reused index reads as dead.

## Tables and chunks

All entities with exactly the same set of component types live in one `table` (`src/world/tables`). Its rows are kept in chunks of 16 KB: an array of entity ids first, then one array per component, each aligned to its type, so a loop over a component is a loop over a plain array. The number of rows per chunk is the most that fit (819 rows for one 12-byte component); a component too large for that gets chunks of one row. Each chunk keeps, per component array, the tick at which it was last written, for change filters and for snapshots that copy only what changed.

A new row goes into the first chunk with room and starts from each type's defaults. Removing a row moves the last row of the same chunk into the gap, so every chunk stays packed and other chunks are untouched; empty chunks at the end are given back.

## Changing entities

`world_start` makes an empty world with the built-in types and the table for entities with no components.

| Call | Does |
| --- | --- |
| `world_create`, `world_create_with ( world, types, count )` | Makes an entity, in the table for its set of types in any order |
| `world_destroy` | Removes its row and frees its id |
| `world_add`, `world_remove` | Moves the entity's row to the table with one type more or less, copying the components both share; new components start from their defaults |
| `world_read`, `world_write` | A component's bytes; writing also marks the chunk's array with the world's current tick |
| `world_has`, `world_count` | Whether an entity holds a type (tags included), and how many entities are alive |

A table is made the first time its set of types is needed and kept; sets are found by a hash of the sorted type ids. Structural changes inside systems will go through deferred commands applied in a fixed order; these calls are the immediate form used at setup and by those commands.

## Queries

A `query` (`src/world/queries`) names up to 16 types, each with an access: `READ`, `WRITE`, `WITH` (must be there, not handed out), `WITHOUT` (must not be there) and `CHANGED` (must be there and written since the query last finished). It keeps the list of matching tables and adds tables made later the next time it is walked, checking each table once.

```
world::query moving;
world::query_walk walk;
world::query_chunk chunk;

world::query_add ( moving, position, world::query_access::WRITE );
world::query_add ( moving, velocity, world::query_access::READ );

while ( world::query_next ( game, moving, walk, chunk ) )
	for ( int32_t r = 0; r < chunk.count; r++ )
		step ( chunk.arrays [ 0 ] + r * position_size, chunk.arrays [ 1 ] + r * velocity_size );

world::query_finish ( game, moving );
```

`query_next` hands out one chunk at a time in table order and then chunk order, which is the same on every machine: its row count, its entity ids and one array per term (null for tags and `WITHOUT`). A chunk handed to a query with `WRITE` access is marked written at the world's tick. A chunk with a `CHANGED` term is skipped unless that term's array was written after the tick of the query's last `query_finish`. `query_count` counts matching rows.
## Deferred commands

Systems never change the shape of the world while they run. They record changes in a `command_list` (`src/world/commands`), one per system or per job, and the lists are applied together at the next sync point.

| Call | Records |
| --- | --- |
| `commands_create ( list, types, count )` | A new entity; returns a fresh id that later commands in the same list can name |
| `commands_destroy`, `commands_add`, `commands_remove` | Structural changes; `commands_add` may carry the component's bytes |
| `commands_set` | A component's new bytes |
| `commands_emit` | An event |

`commands_at ( list, system, chunk, row )` sets the place the following commands come from. `commands_apply ( world, lists, count )` sorts every command by system, then chunk, then row, then list, then the order it was recorded in, and applies them in that order, so the result and the ids handed out are the same however many jobs recorded them and in whatever order the lists arrive. Fresh ids are turned into the real ones as their entities are made; commands naming dead entities are skipped. The lists are emptied afterwards.

## Resources and events

A resource is one value of a `RESOURCE` type per world (`src/world/resources`): `resource_add` makes it from the type's defaults, `resource_read` reads it, and `resource_write` gives it for writing and marks it with the tick.

Events (`src/world/events`) are values of `EVENT` types. Emitted through command lists, they are posted in command order into the type's queue for the next phase; `events_advance`, run at each phase boundary, makes them readable through `events_read ( world, type, count )` for one phase, then drops them.
## Systems and the schedule

A system is a function `void ( world::system_context& )` with a `system_record` (`src/world/schedule`): its name, phase, what it reads and writes (type ids of components, resources and events), names it runs `before` and `after`, its module and a `given` pointer for its own state. The reflection generator will write these records from game code.

The phases are `INPUT`, `BEFORE_TICK`, `TICK`, `AFTER_TICK`, `FRAME` and `DRAW`. `schedule_build` orders each phase: the order constraints must hold; among systems free to go next, the one from the lower module goes first, then the one declared first. A constraint naming no system or one in another phase, constraints that loop, and two systems with one name are refused with the reason in `problem`.

`schedule_run_phase ( schedule, world, phase, pool )` moves the world's change tick on, makes last phase's events readable, gives each system its own command list keyed by its place in the phase, and runs the systems: with a job pool, as a task graph in which a system waits only for earlier systems that write what it touches or touch what it writes, so the result is exactly the one running them one after another gives; without one, one by one. At the end of the phase every system's commands are applied together in that order: the sync point. `schedule_tick` runs the three tick phases.

A test runs twelve systems over 3,000 entities for 30 ticks on eight workers and alone, and checks the two worlds hash the same.
## The store

Variable-size data (per-entity buffers and texts) lives in the world's `store` (`src/world/store`), never in components. A component holds an 8-byte `store_handle` (a slot and a generation) in a `TEXT` or `BUFFER` field, so copying the store's pages and slot table copies every buffer, and no pointer into the world ever needs fixing.

Blocks come in powers of two from 16 bytes to 64 KB, cut from 64 KB pages; larger ones get a page of their own. A freed block goes on a free list for its size and is used again last-freed-first; a freed slot moves its generation on, so old handles find nothing. `store_make`, `store_bytes`, `store_size`, `store_resize` (in place while the block has room, otherwise moved with its contents kept and the rest cleared) and `store_free`; `store_text_set` and `store_text` for text. Destroying an entity or removing a component frees the handles its fields hold, nested records included. Snapshots carry the store and the hash reads every live block.
## Links, hierarchy and transforms

A field of kind `ENTITY` is a link; `world_link ( world, stored )` gives it back while that entity lives and the empty id after (`src/world/links/hierarchy`).

`types_builtin` registers the components every world has: `parent` (the parent's id and a sibling index), `children` (a store buffer listing the children), `position` (64-bit), `rotation`, `scale` (starting at 1), `position_2d` (64-bit), `rotation_2d` (an angle), `scale_2d`, the frame component `world_transform` (a 64-bit position, a rotation and a scale) `scene_entry` (a stable id and the scene an entity belongs to, below), `pattern_member` (where a placed pattern's entity came from, below), `shape_2d` and `camera_2d` (what the engine draws, [play.md](play.md#shapes-and-cameras)) and `name` (a text the editor shows the entity by). It also registers three resources: `tick` (the step and the tick number), `input` (two sticks, held buttons and buttons pressed this tick) and the frame resource `view` (the window's size, the blend between the last two ticks and the time).

`hierarchy_set_parent ( world, child, parent, order )` attaches a child, moving it out of its old parent's list and into the new one's, which stays sorted by sibling index and then by id; it refuses a parent that is the child or one of its descendants, or dead. An empty parent detaches the child. `hierarchy_parent`, `hierarchy_order`, `hierarchy_children` and `hierarchy_descends` read the tree; `hierarchy_destroy` takes an entity out of its parent's list before destroying it, and `hierarchy_destroy_tree` destroys an entity with everything under it.

`transforms_update ( world )` (`src/world/links/transforms`) gives every entity with a `position` or `position_2d` a `world_transform` and fills it parents first, walking down from each placed entity that has no placed ancestor: a child is scaled by its parent's scale, turned by its rotation and moved by its position, with the offset worked in floats and added to the 64-bit position, so a millimeter stays a millimeter ten thousand kilometers out. Entities without a position in between pass their parent's transform through. 2D entities turn about +Z, counter-clockwise for positive angles. World transforms are frame state, so they never reach the hash.
## Scenes as lines

`scene_write ( world, writer )` and `scene_read ( world, letters, size, why )` (`src/world/lines`) store a world as text in the [line format](formats.md#lines), one fact per line:

```
lathe scene 1
@0 entity
@0 health.amount 1.5
@1 entity
@1 parent.entity @0
@1 parent.order 2
@1 player
@1 spot.where 1.0 -2.25 0.1
@2 label.name "the \"third\" one"
```

Entities go in id order, then their components by type name, then fields in declaration order, so changing one value changes one line and two people's changes merge cleanly. Values: truths as `true` and `false`, whole numbers, floats in the shortest digits that read back to the same bits, records as the run of their fields' values, fixed arrays as runs of values, links as references (`none` for a dead link), texts quoted, buffers as hex. A tag is a line with its name alone. Only tick components and tags are written; the `children` lists are rebuilt from the `parent` links on reading, and frame state is worked out again.

Reading makes one entity per id met and resolves links once every entity exists. It refuses, with the line number, a missing header, unknown types or fields, values of the wrong kind or out of range, too many or too few values, and links to ids the scene does not hold.

## Scenes

An entity in a scene carries the built-in component `scene_entry`: a 64-bit id that never changes and the number of the scene it belongs to. Written as lines, the id is the entity's reference (`@5170723961224133466`), entities go in id order and `scene_entry` itself is not written, so adding an entity adds only its own lines, removing one removes only its lines, and changing a field changes one line. An entity without a `scene_entry` is written by its index, as above.

`src/world/scenes` keeps a `scene_set` of the scenes loaded in a world:

| Call | Does |
| --- | --- |
| `scenes_start ( set, seed )` | Starts a set; new ids come from a random stream with that seed, never 0 and never one already in the world |
| `scenes_load ( world, set, name, letters, size, why )` | Reads a scene file into the world as a new scene and returns its number. Each entity keeps the id it was saved with; a link may name an entity in any scene already loaded. A file that fails, or holds an id already loaded, leaves nothing behind |
| `scenes_save ( world, scene, writer )` | Writes only that scene's entities; a link into another scene is written as the target's id |
| `scenes_unload ( world, set, scene )` | Destroys the scene's entities and leaves the others; links into it then read as none |
| `scenes_create ( world, set, scene )`, `scenes_adopt ( world, set, entity, scene )` | Make an entity part of a scene, with a new id if it has none |
| `scenes_find ( world, id )`, `scenes_count ( world, scene )`, `scenes_named ( set, name )` | Look up by id, count members, find a loaded scene by name |

## Patterns

A pattern is a reusable tree of entities, what other engines call a prefab. `src/world/patterns` keeps patterns in a `pattern_library`: a world of its own where each pattern is a scene, so a pattern is saved and read like any scene file.

| Call | Does |
| --- | --- |
| `patterns_start ( library, like, seed )` | Starts a library whose world has the same types as `like` |
| `patterns_add ( library, name, letters, size, why )`, `patterns_save ( library, name, writer )` | Reads a pattern from scene text and writes it back |
| `patterns_place ( world, set, scene, library, name, why )` | Copies the pattern's tree into a scene with fresh ids: links inside the tree point inside the copy, texts and buffers are copied, the hierarchy is rebuilt. Returns the placed root |
| `patterns_detect ( world, library, pattern )` | Compares every placed copy with its pattern and notes each field that differs, and each component added or taken away, as an override |
| `patterns_update ( world, set, library, name, letters, size, why )` | Changes a pattern. Overrides are noted first, then every copy takes the change except where it has its own value; entities added to the pattern appear in every copy and entities taken out leave. A change that does not read is refused and the pattern stays as it was |
| `patterns_revert ( world, library, entity, path )` | Puts the pattern's value back for one field (`health.amount`), one component (`health`) or, with no path, everything |
| `patterns_apply ( world, set, library, entity, why )` | Makes a copy's values the pattern's, then passes them on to every other copy, which keeps its own overrides |
| `patterns_nest ( library, outer, inner, why )` | Places a pattern inside another, under its root |
| `patterns_variant ( library, base, name, why )` | Makes a new pattern that is a copy of another; values changed in it are its overrides |

Each placed entity carries the built-in component `pattern_member`: the pattern's key (a hash of its name), the id of the entity in the pattern it came from, the id of the placed root, and its overrides as text such as `health.amount spot`. It is saved with scenes, so a scene keeps its copies and their overrides, and a saved pattern keeps the patterns nested in it.

Because the library is a world, nesting and variants are copies placed inside patterns. A change runs outward in order: a wheel's change reaches the wheel placed in the cart pattern, then the red cart variant made from the cart, then every red cart placed in a game, and each step keeps its own overrides.

## The binary form

`binary_write ( world, bytes )` and `binary_read ( world, bytes, size, why )` (`src/world/binary`) store a whole world for saves, cooked scenes and live code: a header, the type table (each type's name, layout hash, size, role, clock and fields with their names, kinds, offsets, counts and nested types), the change tick, the entity table with its free list, each non-empty table as its type list, its rows' ids and one block per component, the store's slots with their bytes, and the resources. Two worlds in the same state write the same bytes.

Reading matches the file's types to the program's by name. A type with the same layout hash is copied; a changed one is converted field by field by name, a field's `was` name finding data written under its old name: the same kind is copied, a number of one kind becomes the nearest number of the other (rounded and clamped for whole numbers), records convert field by field in turn, and fields the file lacks take their defaults. Types the program no longer has are dropped. Ids, generations, the free list and store handles come back exactly, so the next id handed out is the same. A damaged or cut file is refused with a reason and leaves the world empty.
## Snapshots

`src/world/snapshots` copies, restores, hashes and compares whole worlds.

| Call | Does |
| --- | --- |
| `snapshot_take ( world, snapshot )` | Copies every chunk of every table with its write ticks, the entity table with its free list, resources, pending events and the change tick |
| `snapshot_restore ( world, snapshot )` | Puts it all back. Tables are found by their sets of types, so a snapshot also restores into a fresh world with the same types registered; tables that were empty in the snapshot are emptied. Ids handed out afterwards are the ones the original would have handed out |
| `snapshot_hash ( world )` | A 64-bit hash of tick state only: entity slots and the free list, then each table with rows in table and chunk order, its entity ids and its `TICK` components through their data ranges only, `TICK` resources and pending events. Padding and `FRAME` components never reach it |
| `snapshot_compare ( world, before, after, diff )` | The cells that differ between two snapshots, as rows per table, chunk and component (column -1 is the entity ids), and whether the entity table or resources changed |
| `ring_start`, `ring_push`, `ring_back ( ring, ticks )` | A ring of the last N snapshots; `ring_back ( ring, 0 )` is the newest |

Restoring a snapshot from N ticks ago and running the same ticks again reaches the same hash; a test checks this. A system's own variables, and a query's last-run tick, are not in the world, so anything a system needs after a rewind belongs in a resource.
## Replays

A `world_replay` (`src/world/replays`) is the starting world in the binary form, the input resource's bytes for every tick and the world hash after every tick. `replay_begin ( tape, world, input_type )` starts one; `replay_tick ( tape, world, schedule, pool, input )` writes the input into its resource, runs the tick phases and records both. `replay_play ( tape, world, schedule, pool )` reads the start into a world, feeds the same inputs and compares every tick's hash, returning the first tick that differs with both hashes. `replay_save` and `replay_load` turn a replay into bytes and back. A test records 120 ticks, plays them back alone and on four workers, and shows a system that changes its behavior from tick 37 is caught at tick 37.
## Tests

`world_types_describe_their_layout`, `world_types_refuse_bad_records`, `world_entities_reuse_ids_last_freed_first`, `world_rows_stay_packed_in_chunks`, `world_components_move_between_tables`, `world_writes_mark_their_chunks`, `world_queries_match_and_walk_chunks`, `world_queries_skip_unchanged_chunks`, `world_commands_apply_in_a_fixed_order`, `world_resources_and_events`, `schedule_orders_by_constraints_then_module_then_declaration`, `schedule_refuses_bad_constraints`, `schedule_applies_commands_between_phases`, `schedule_on_jobs_matches_one_by_one`, `snapshots_restore_the_world_exactly`, `snapshots_hash_only_tick_data`, `snapshots_compare_finds_changed_rows`, `snapshots_rewind_and_replay`, `store_hands_out_and_reuses_blocks`, `store_resizes_in_place_or_by_moving`, `store_holds_texts`, `store_follows_components_and_snapshots`, `links_keep_ordered_children`, `links_refuse_loops_and_read_dead_as_none`, `links_destroy_whole_trees`, `transforms_combine_parents_first`, `transforms_work_in_2d`, `scene_lines_round_trip_a_world`, `scene_lines_change_one_line_per_fact`, `scene_lines_refuse_bad_scenes`, `scenes_keep_ids_through_saves`, `scenes_change_only_the_lines_that_changed`, `scenes_load_several_at_once`, `patterns_place_trees`, `patterns_keep_overrides_through_changes`, `patterns_revert_and_apply`, `patterns_nest_and_vary`, `binary_round_trips_a_world`, `binary_converts_changed_layouts`, `binary_refuses_damaged_files`, `replays_play_back_to_the_same_hashes`, `replays_find_the_first_tick_that_differs`, `replays_refuse_damaged_files`.