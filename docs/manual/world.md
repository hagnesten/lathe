# The world

`src/world` holds all game state as plain data in chunks; the design and the reasons are in [design/world.md](../design/world.md). This page covers what is built: type records, entity ids, tables and chunks, changing entities and queries. Systems and the schedule, commands, snapshots and the stored forms come next.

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
## Tests

`world_types_describe_their_layout`, `world_types_refuse_bad_records`, `world_entities_reuse_ids_last_freed_first`, `world_rows_stay_packed_in_chunks`, `world_components_move_between_tables`, `world_writes_mark_their_chunks`, `world_queries_match_and_walk_chunks`, `world_queries_skip_unchanged_chunks`.