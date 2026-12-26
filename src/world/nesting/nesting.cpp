#include "world/nesting/nesting.h"
#include "world/cells/cells.h"
#include "world/layouts/own/own.h"
#include "world/lines/lines.h"
#include "world/links/hierarchy/hierarchy.h"
#include "world/store/store.h"
#include "stock/codecs/hashing/hashing.h"
#include "stock/strings/paths/paths.h"

uint64_t world::nesting_key ( const stock::text& path ) {

	return stock::hash_of ( stock::hash_of ( path ) ) | 1;

}

stock::text world::nesting_file ( const world& in, entity one ) {

	lathe::nested_scene nested;

	if ( !cells_read ( in, one, in.types.nested_scene, nested ) )
		return stock::text ( );

	return stock::text ( cells_text ( in, nested.file ) );

}

void world::nesting_files ( const world& in, uint32_t scene, stock::list < stock::text >& out ) {

	for ( int32_t index = 0; index < in.entities.slots.count ( ); index++ ) {

		entity one = entities_at ( in.entities, static_cast < uint32_t > ( index ) );

		if ( !one.valid ( ) || !world_has ( in, one, in.types.nested_scene ) || !scene_within ( in, one, scene ) )
			continue;

		stock::text path = nesting_file ( in, one );

		if ( !path.empty ( ) && !out.has ( path ) )
			out.push ( path );

	}

}

bool world::nesting_crown ( world& in, uint32_t scene, const stock::text& path ) {

	uint64_t key = nesting_key ( path );
	stock::list < entity > tops;
	bool flat = false;
	bool deep = false;

	if ( !path.ends ( NESTING_EXTENSION ) || scenes_find ( in, key ).valid ( ) )
		return false;

	scene_tops ( in, scene, tops );

	for ( entity top : tops ) {

		flat = flat || world_has ( in, top, in.types.position_2d );
		deep = deep || world_has ( in, top, in.types.position );

	}

	entity crown = world_create ( in );
	lathe::nested_scene nested;
	own_name called;
	store_handle letters;
	store_handle file;

	store_text_set ( in.data, file, path.get ( ) );
	cells_hold ( nested.file, file );
	store_text_set ( in.data, letters, stock::path_stem ( path ).get ( ) );
	cells_hold ( called.value, letters );
	cells_put ( in, crown, in.types.scene_entry, own_scene_entry { key, scene } );
	cells_put ( in, crown, in.types.nested_scene, nested );
	cells_put ( in, crown, in.types.name, called );
	world_add ( in, crown, flat && !deep ? in.types.position_2d : in.types.position );

	for ( int32_t i = 0; i < tops.count ( ); i++ )
		hierarchy_set_parent ( in, tops [ i ], crown, i );

	return true;

}

bool world::nesting_uncrown ( world& in, const stock::text& path ) {

	entity crown = path.ends ( NESTING_EXTENSION ) ? scenes_find ( in, nesting_key ( path ) ) : entity ( );
	const entity* children = nullptr;
	stock::list < entity > tops;

	if ( !crown.valid ( ) )
		return false;

	int32_t count = hierarchy_children ( in, crown, children );

	for ( int32_t i = 0; i < count; i++ )
		tops.push ( children [ i ] );

	for ( entity top : tops )
		hierarchy_set_parent ( in, top, entity ( ), 0 );

	world_destroy ( in, crown );

	return true;

}

bool world::nesting_crowned ( const world& in, entity one, const stock::text& path ) {

	return path.ends ( NESTING_EXTENSION ) && scene_key ( in, one ) == nesting_key ( path );

}

bool world::nesting_reaches ( const pattern_library& library, const stock::text& from, const stock::text& path ) {

	stock::list < stock::text > reached;

	reached.push ( from );

	for ( int32_t i = 0; i < reached.count ( ); i++ ) {

		if ( reached [ i ] == path )
			return true;

		const pattern_entry* entry = patterns_entry ( library, reached [ i ].get ( ) );
		stock::list < stock::text > inner;

		if ( !entry || !library.store )
			continue;

		nesting_files ( *library.store, entry->scene, inner );

		for ( const stock::text& one : inner )
			if ( !reached.has ( one ) )
				reached.push ( one );

	}

	return false;

}

int32_t world::nesting_follow ( world& in ) {

	int32_t moved = 0;

	for ( int32_t index = 0; index < in.entities.slots.count ( ); index++ ) {

		entity one = entities_at ( in.entities, static_cast < uint32_t > ( index ) );
		pattern_tag tag;

		if ( !one.valid ( ) || !world_has ( in, one, in.types.nested_scene ) || !patterns_tag ( in, one, tag ) || tag.instance != scene_key ( in, one ) )
			continue;

		stock::text path = nesting_file ( in, one );
		uint64_t was = tag.pattern;
		uint64_t now = nesting_key ( path );
		stock::list < entity > members;

		if ( path.empty ( ) || was == now || tag.source != was )
			continue;

		patterns_members ( in, was, tag.instance, members );

		for ( entity member : members ) {

			patterns_tag ( in, member, tag );
			tag.pattern = now;

			if ( tag.source == was )
				tag.source = now;

			patterns_tag_set ( in, member, tag );

		}

		moved++;

	}

	return moved;

}

bool world::nesting_films ( const world& in, entity one ) {

	return world_has ( in, one, in.types.camera_3d ) || world_has ( in, one, in.types.camera_2d );

}

void world::nesting_quiet ( world& in, uint64_t instance, const stock::list < uint64_t >& known ) {

	pattern_tag top;
	stock::list < entity > members;

	if ( !patterns_tag ( in, scenes_find ( in, instance ), top ) )
		return;

	patterns_members ( in, top.pattern, instance, members );

	for ( entity member : members ) {

		pattern_tag tag;

		if ( !nesting_films ( in, member ) || known.has ( scene_key ( in, member ) ) )
			continue;

		patterns_tag ( in, member, tag );
		patterns_mark ( tag, in.types.types [ in.types.switched_off ].name.get ( ) );
		patterns_tag_set ( in, member, tag );

		if ( !world_has ( in, member, in.types.switched_off ) )
			world_add ( in, member, in.types.switched_off );

		hierarchy_rest ( in, member );

	}

}