#include "world/beside/beside.h"
#include "world/assets/assets.h"
#include "world/cells/cells.h"
#include "world/layouts/own/own.h"
#include "world/lines/lines.h"
#include "world/links/hierarchy/hierarchy.h"
#include "world/links/transforms/transforms.h"
#include "world/passage/passage.h"
#include "stock/codecs/hashing/hashing.h"
#include "stock/math/scalar/scalar.h"
#include "stock/memory/allocator/allocator.h"
#include "stock/strings/writer/writer.h"

uint32_t world::beside_number ( uint64_t name ) {

	uint32_t number = static_cast < uint32_t > ( name ) | BESIDE_NUMBERS;

	return number == SCENE_EVERY ? BESIDE_NUMBERS : number;

}

world::beside_state world::beside_look ( const world& in, uint64_t name ) {

	own_beside all;

	cells_resource ( in, in.types.beside, all );

	for ( int32_t i = 0; name != 0 && i < BESIDE_MOST; i++ )
		if ( all.names [ i ] == name )
			return all.placed [ i ] == BESIDE_OPEN ? beside_state::OPEN : beside_state::COMING;

	return beside_state::SHUT;

}

bool world::beside_live ( const world& in, uint64_t name ) {

	own_open_scene first;

	cells_resource ( in, in.types.open_scene, first );

	return name == 0 || first.name == name || beside_look ( in, name ) == beside_state::OPEN;

}

uint32_t world::beside_home ( const world& in, uint64_t name ) {

	own_open_scene first;

	cells_resource ( in, in.types.open_scene, first );

	return first.name == name ? 1u : beside_number ( name );

}

uint32_t world::beside_of ( const world& in, entity one ) {

	own_scene_made made;

	return cells_read ( in, one, in.types.scene_made, made ) ? made.scene : scene_of ( in, one );

}

void world::beside_belong ( world& in, entity made, uint64_t name ) {

	if ( name != 0 && beside_live ( in, name ) )
		beside_mark ( in, made, beside_home ( in, name ) );

}

void world::beside_mark ( world& in, entity made, uint32_t number ) {

	stock::list < entity > open;

	if ( number == 0 || !made.valid ( ) )
		return;

	open.push ( made );

	for ( int32_t at = 0; at < open.count ( ); at++ ) {

		const entity* below = nullptr;
		int32_t count = hierarchy_children ( in, open [ at ], below );

		for ( int32_t i = 0; i < count; i++ )
			open.push ( below [ i ] );

	}

	for ( entity one : open )
		cells_put ( in, one, in.types.scene_made, own_scene_made { number } );

}

bool world::beside_run ( const world& in, const query& of, uint32_t number, int32_t from, query_chunk& block ) {

	int32_t first = from;

	while ( first < block.count && beside_of ( in, block.ids [ first ] ) != number )
		first++;

	int32_t end = first;

	while ( end < block.count && beside_of ( in, block.ids [ end ] ) == number )
		end++;

	if ( first == end )
		return false;

	query_cut ( in, of, block, first, end - first );

	return true;

}

world::pattern_library* world::beside_library ( world& in, uint64_t name ) {

	for ( const scene_ready& one : in.scenes_ready )
		if ( one.name == name )
			return one.library;

	int32_t file = passage_find ( in, name );

	if ( file < 0 )
		return nullptr;

	const pattern_file& wanted = in.scene_files [ file ];
	pattern_library* made = stock::create < pattern_library > ( stock::memory_tag::WORLD );
	stock::text why;

	patterns_start ( *made, in, 1 );
	assets_share ( in, *made->store );

	if ( !patterns_add ( *made, wanted.name.get ( ), wanted.letters.get ( ), wanted.letters.size ( ), why ) ) {

		in.scene_problem = stock::writer ( ).add ( "the scene " ).add ( wanted.name ).add ( " does not read: " ).add ( why ).take ( );
		stock::destroy ( made );

		return nullptr;

	}

	patterns_gather ( *made );
	in.scenes_ready.push ( scene_ready { name, made } );

	return made;

}

void world::beside_forget ( world& in, uint64_t name ) {

	for ( int32_t i = in.scenes_ready.count ( ) - 1; i >= 0; i-- ) {

		if ( name != 0 && in.scenes_ready [ i ].name != name )
			continue;

		stock::destroy ( in.scenes_ready [ i ].library );
		in.scenes_ready.remove ( i );

	}

}

void world::beside_clear ( world& in ) {

	own_beside all;

	if ( cells_resource ( in, in.types.beside, all ) ) {

		own_beside none;

		none.changes = all.changes + 1;
		cells_resource_put ( in, in.types.beside, none );

	}

	beside_forget ( in, 0 );

}

bool world::beside_open ( world& in, int32_t file, int32_t pace ) {

	if ( file < 0 || file >= in.scene_files.count ( ) )
		return false;

	uint64_t name = stock::hash_of ( in.scene_files [ file ].name );
	own_beside all;
	int32_t slot = -1;

	cells_resource ( in, in.types.beside, all );

	for ( int32_t i = BESIDE_MOST - 1; i >= 0; i-- ) {

		if ( all.names [ i ] == name )
			return false;

		if ( all.names [ i ] == 0 )
			slot = i;

	}

	if ( slot < 0 ) {

		in.scene_problem = stock::writer ( ).add ( "the scene " ).add ( in.scene_files [ file ].name ).add ( " does not open: " ).number ( BESIDE_MOST ).add ( " scenes are open beside this one already" ).take ( );

		return false;

	}

	if ( !beside_library ( in, name ) )
		return false;

	all.names [ slot ] = name;
	all.placed [ slot ] = 0;
	all.pace [ slot ] = stock::max ( 0, pace );
	all.opened [ slot ] = ++all.changes;
	all.mirrored &= ~( 1u << slot );
	all.regions &= ~( 1u << slot );
	cells_resource_put ( in, in.types.beside, all );

	return true;

}

bool world::beside_follow ( world& in, const own_beside& told ) {

	own_beside now;

	cells_resource ( in, in.types.beside, now );

	for ( int32_t i = 0; i < BESIDE_MOST; i++ )
		if ( now.names [ i ] != 0 && ( now.names [ i ] != told.names [ i ] || now.opened [ i ] != told.opened [ i ] ) )
			beside_shut ( in, now.names [ i ], true );

	cells_resource ( in, in.types.beside, now );
	now.changes = told.changes;

	for ( int32_t i = 0; i < BESIDE_MOST; i++ ) {

		if ( told.names [ i ] == 0 || now.names [ i ] == told.names [ i ] )
			continue;

		if ( !beside_library ( in, told.names [ i ] ) )
			return false;

		now.names [ i ] = told.names [ i ];
		now.placed [ i ] = 0;
		now.pace [ i ] = stock::max ( 0, told.pace [ i ] );
		now.opened [ i ] = told.opened [ i ];
		now.mirrored |= 1u << i;

	}

	cells_resource_put ( in, in.types.beside, now );

	return true;

}

int32_t world::beside_coming ( const world& in ) {

	own_beside all;
	int32_t count = 0;

	cells_resource ( in, in.types.beside, all );

	for ( int32_t i = 0; i < BESIDE_MOST; i++ )
		count += all.names [ i ] != 0 && all.placed [ i ] != BESIDE_OPEN ? 1 : 0;

	return count;

}

bool world::beside_shut ( world& in, uint64_t name, bool mirrored ) {

	own_beside all;
	uint32_t number = beside_number ( name );
	stock::list < entity > staying;
	stock::list < entity > leaving;
	bool open = false;

	cells_resource ( in, in.types.beside, all );

	for ( int32_t i = 0; name != 0 && i < BESIDE_MOST; i++ ) {

		if ( all.names [ i ] != name )
			continue;

		all.names [ i ] = 0;
		all.placed [ i ] = 0;
		all.pace [ i ] = 0;
		all.opened [ i ] = 0;
		all.regions &= ~( 1u << i );
		open = true;

	}

	if ( !open )
		return false;

	all.changes++;
	cells_resource_put ( in, in.types.beside, all );
	beside_forget ( in, name );

	for ( int32_t index = 0; index < in.entities.slots.count ( ); index++ ) {

		entity one = entities_at ( in.entities, static_cast < uint32_t > ( index ) );

		if ( !one.valid ( ) )
			continue;

		uint32_t home = beside_of ( in, one );
		entity parent = hierarchy_parent ( in, one );

		if ( home == number && !passage_stays ( in, one, mirrored ) )
			leaving.push ( one );
		else if ( parent.valid ( ) && beside_of ( in, parent ) == number && ( home != SCENE_NONE || passage_stays ( in, one, mirrored ) ) && !passage_stays ( in, parent, mirrored ) )
			staying.push ( one );

	}

	for ( entity one : staying )
		transforms_attach ( in, one, entity ( ), true );

	for ( entity one : leaving )
		if ( entities_alive ( in.entities, one ) )
			hierarchy_destroy_tree ( in, one );

	return true;

}

void world::beside_step ( world& in ) {

	own_beside all;
	bool moved = false;

	if ( !cells_resource ( in, in.types.beside, all ) )
		return;

	for ( int32_t i = 0; i < BESIDE_MOST; i++ ) {

		if ( all.names [ i ] == 0 || all.placed [ i ] == BESIDE_OPEN )
			continue;

		pattern_library* library = beside_library ( in, all.names [ i ] );

		moved = true;

		if ( !library ) {

			all.names [ i ] = 0;

			continue;

		}

		const stock::list < pattern_part >& parts = library->entries [ 0 ].parts;
		uint32_t number = beside_number ( all.names [ i ] );
		int32_t end = all.pace [ i ] == 0 ? parts.count ( ) : stock::min ( parts.count ( ), all.placed [ i ] + all.pace [ i ] );
		stock::table < uint64_t, entity > known;

		scene_index ( in, known );

		for ( int32_t at = all.placed [ i ]; at < end; at++ )
			if ( !beside_held ( *library->store, parts [ at ].source, in, number, ( all.mirrored & ( 1u << i ) ) != 0, known ) )
				beside_place ( in, *library, parts [ at ], number );

		all.placed [ i ] = end;

		if ( end < parts.count ( ) )
			continue;

		beside_finish ( in, *library, number );
		all.placed [ i ] = BESIDE_OPEN;
		beside_forget ( in, all.names [ i ] );

	}

	if ( moved )
		cells_resource_put ( in, in.types.beside, all );

}

bool world::beside_held ( const world& from, entity source, const world& in, uint32_t number, bool mirrored, const stock::table < uint64_t, entity >& known ) {

	for ( entity at = source; at.valid ( ); at = hierarchy_parent ( from, at ) ) {

		if ( mirrored && world_has ( from, at, from.types.net_entity ) )
			return true;

		const entity* here = known.find ( scene_key ( from, at ) );

		if ( here && scene_of ( in, *here ) != number )
			return true;

	}

	return false;

}

void world::beside_place ( world& in, const pattern_library& library, const pattern_part& part, uint32_t number ) {

	const world& from = *library.store;
	stock::list < int32_t > types = part.types;
	stock::table < uint64_t, entity > links;
	own_scene_entry named;

	if ( types.find ( in.types.resting ) < 0 )
		types.push ( in.types.resting );

	entity fresh = world_create_with ( in, types.data ( ), types.count ( ) );

	for ( int32_t type : part.types ) {

		uint8_t* target = world_write ( in, fresh, type );
		const uint8_t* source = world_read ( from, part.source, type );

		if ( target && source )
			patterns_copy ( from, source, in, target, from.types.types [ type ], links );

	}

	cells_read ( from, part.source, from.types.scene_entry, named );
	named.scene = number;
	cells_put ( in, fresh, in.types.scene_entry, named );

}

void world::beside_finish ( world& in, const pattern_library& library, uint32_t number ) {

	const world& from = *library.store;
	const stock::list < pattern_part >& parts = library.entries [ 0 ].parts;
	stock::table < uint64_t, entity > known;
	stock::table < uint64_t, entity > links;
	stock::list < entity > made;

	scene_index ( in, known );

	for ( const pattern_part& part : parts )
		if ( const entity* here = known.find ( scene_key ( from, part.source ) ) )
			links.set ( patterns_entity_key ( part.source ), *here );

	for ( const pattern_part& part : parts ) {

		const entity* here = links.find ( patterns_entity_key ( part.source ) );

		if ( !here || scene_of ( in, *here ) != number )
			continue;

		made.push ( *here );

		for ( int32_t type : part.types ) {

			const type_record& record = from.types.types [ type ];

			if ( !beside_links ( from.types, record ) )
				continue;

			uint8_t* target = world_write ( in, *here, type );
			const uint8_t* source = world_read ( from, part.source, type );

			if ( target && source )
				patterns_copy ( from, source, in, target, record, links );

		}

	}

	patterns_relink ( in, made );

	for ( entity one : made ) {

		entity parent = hierarchy_parent ( in, one );

		if ( !parent.valid ( ) || scene_of ( in, parent ) != number )
			hierarchy_rest ( in, one );

	}

}

bool world::beside_links ( const type_registry& types, const type_record& record ) {

	for ( const field_record& field : record.fields ) {

		const type_record* nested = field.kind == field_kind::RECORD ? types_at ( types, field.record ) : types_at ( types, field.item_record );

		if ( field.kind == field_kind::ENTITY || field.item == field_kind::ENTITY || ( nested && beside_links ( types, *nested ) ) )
			return true;

	}

	return false;

}