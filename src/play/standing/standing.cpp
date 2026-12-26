#include "play/standing/standing.h"
#include "play/drawing/drawing.h"
#include "play/laying/laying.h"
#include "play/tilework/tilework.h"
#include "world/cells/cells.h"
#include "world/commands/commands.h"
#include "world/entities/entities.h"
#include "world/queries/queries.h"
#include "world/store/store.h"
#include "stock/essentials/basics/basics.h"
#include "stock/math/vectors/vectors.h"
#include "stock/memory/bytes/bytes.h"

uint64_t play::standing_key ( world::entity map, int32_t x, int32_t y ) {

	return static_cast < uint64_t > ( map.index ) << 32 | static_cast < uint64_t > ( static_cast < uint32_t > ( y ) & 0xFFFFu ) << 16 | ( static_cast < uint32_t > ( x ) & 0xFFFFu );

}

bool play::standing_away ( const world::world& in ) {

	lathe::network told;

	return world::cells_resource ( in, in.types.network, told ) && told.role == lathe::NETWORK_CLIENT;

}

void play::standing_tell ( const standing_work& work, const char* words, const char* name ) {

	if ( !work.output || !work.output->report )
		return;

	code::module_report made;
	const lathe::report_value given ( name );

	made.level = lathe::report_level::FAULT;
	made.words = words;
	made.given = &given;
	made.count = 1;
	made.system = LAYING_SYSTEM;
	made.from = work.context;
	work.output->report ( work.output->teller, made );

}

void play::standing_fresh ( world::world& in, stock::list < standing_patch >& out ) {

	world::query_walk walk;
	world::query_chunk chunk;

	while ( world::query_each ( in, in.types.tile_map_2d, walk, chunk ) ) {

		for ( int32_t i = 0; i < chunk.count; i++ ) {

			tiling_map map;

			if ( !tiling_read ( in, chunk.ids [ i ], map ) || map.placed )
				continue;

			const tilework_rules* rules = tiling_rules ( map );

			if ( !rules || rules->objects.empty ( ) )
				continue;

			standing_patch& made = out.emplace ( );

			made.map = chunk.ids [ i ];
			made.end_x = static_cast < int32_t > ( stock::min ( map.width, map.stored_width ) );
			made.end_y = static_cast < int32_t > ( stock::min ( map.height, map.stored_height ) );

		}

	}

	for ( const standing_patch& one : out ) {

		lathe::tile_map_2d* map = world::cells_edit < lathe::tile_map_2d > ( in, one.map, in.types.tile_map_2d );

		if ( map )
			map->placed = true;

	}

}

void play::standing_sort ( standing_work& work, const stock::list < standing_patch >& patches ) {

	world::world& in = *work.context->in;
	world::query_walk walk;
	world::query_chunk chunk;

	while ( world::query_each ( in, in.types.tile_object_2d, walk, chunk ) ) {

		for ( int32_t i = 0; i < chunk.count; i++ ) {

			lathe::tile_object_2d object;
			world::entity from;
			tiling_map map;

			world::cells_read ( in, chunk.ids [ i ], in.types.tile_object_2d, object );
			stock::bytes_copy ( &from, &object.map, sizeof ( from ) );

			if ( !world::entities_alive ( in.entities, from ) || !tiling_read ( in, from, map ) ) {

				world::commands_destroy ( *work.context->commands, chunk.ids [ i ] );

				continue;

			}

			bool changed = false;

			for ( const standing_patch& one : patches )
				changed = changed || ( one.map == from && object.x >= one.x - 1 && object.x <= one.end_x && object.y >= one.y - 1 && object.y <= one.end_y );

			if ( changed && tiling_at ( map, object.x, object.y ) != object.tile ) {

				world::commands_destroy ( *work.context->commands, chunk.ids [ i ] );

				continue;

			}

			work.count++;

			if ( changed )
				work.kept.set ( standing_key ( from, object.x, object.y ), 1 );

		}

	}

}

void play::standing_place ( standing_work& work, const tiling_map& map, const world::placed_transform& placed, const world::pattern_entry& entry, const lathe::tile_object_2d& object ) {

	const world::type_registry& types = work.context->in->types;
	world::command_list& into = *work.context->commands;
	world::entity made = world::commands_place ( into, entry.key );
	world::entity from;
	lathe::pattern_spot where;
	bool deep = entry.parts [ entry.root ].types.find ( types.position ) >= 0;

	if ( deep ) {

		double x = 0.0;
		double y = 0.0;

		tiling_middle ( map, object.x, object.y, x, y );

		stock::vector3 offset = stock::rotate ( placed.rotation, { static_cast < float > ( x ) * placed.scale.x, static_cast < float > ( y ) * placed.scale.y, 0.0f } );

		where.stand = lathe::pattern_stand::AT_TURNED;
		where.at = { placed.position.x + offset.x, placed.position.y + offset.y, placed.position.z + offset.z };
		where.turned = { placed.rotation.x, placed.rotation.y, placed.rotation.z, placed.rotation.w };

	} else {

		double x = 0.0;
		double y = 0.0;

		tiling_cell_center ( map, placed, object.x, object.y, x, y );
		where.stand = lathe::pattern_stand::FLAT;
		where.at = { x, y, 0.0 };
		where.angle = drawing_turn ( placed.rotation );

	}

	code::module_stand ( into, types, made, where );
	world::commands_add ( into, made, types.tile_object_2d, &object, sizeof ( object ) );
	stock::bytes_copy ( &from, &object.map, sizeof ( from ) );
	world::commands_belong ( into, made, from );
	work.count++;

}

void play::standing_fill ( standing_work& work, const standing_patch& patch ) {

	const world::world& in = *work.context->in;
	tiling_map map;

	if ( !tiling_read ( in, patch.map, map ) )
		return;

	const tilework_rules* rules = tiling_rules ( map );

	if ( !rules || rules->objects.empty ( ) )
		return;

	const world::placed_transform placed = drawing_place ( in, patch.map );
	stock::list < const world::pattern_entry* > entries;

	for ( const stock::text& name : rules->objects )
		entries.push ( world::patterns_ready ( in, name.get ( ) ) );

	for ( int32_t y = patch.y; y < patch.end_y; y++ ) {

		for ( int32_t x = patch.x; x < patch.end_x; x++ ) {

			lathe::tile_object_2d object;

			object.tile = tiling_at ( map, x, y );

			int32_t kind = object.tile ? tilework_of ( *rules, object.tile ).object : TILEWORK_NONE;

			if ( kind == TILEWORK_NONE || work.kept.has ( standing_key ( patch.map, x, y ) ) )
				continue;

			if ( !entries [ kind ] ) {

				if ( !work.told.has ( rules->objects [ kind ] ) ) {

					work.told.push ( rules->objects [ kind ] );
					standing_tell ( work, "{} is placed by a tile, but it is missing or has a mistake", rules->objects [ kind ].get ( ) );

				}

				continue;

			}

			if ( work.count >= STANDING_MOST ) {

				standing_tell ( work, "{} places more than 65536 patterns; the rest are left out", map.rules );

				return;

			}

			stock::bytes_copy ( &object.map, &patch.map, sizeof ( object.map ) );
			object.x = x;
			object.y = y;
			work.kept.set ( standing_key ( patch.map, x, y ), 1 );
			standing_place ( work, map, placed, *entries [ kind ], object );

		}

	}

}

void play::standing_run ( world::system_context& context, stock::list < standing_patch >& patches ) {

	standing_work work;

	if ( standing_away ( *context.in ) )
		return;

	work.context = &context;
	work.output = static_cast < const code::module_output* > ( context.record->given );
	standing_fresh ( *context.in, patches );
	standing_sort ( work, patches );

	for ( const standing_patch& one : patches )
		standing_fill ( work, one );

}