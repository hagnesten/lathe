#include "world/nesting/nesting.h"
#include "world/cells/cells.h"
#include "world/layouts/own/own.h"
#include "world/lines/lines.h"
#include "world/links/hierarchy/hierarchy.h"
#include "world/store/store.h"
#include "stock/codecs/hashing/hashing.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

uint64_t world::nesting_key ( const stock::text& path ) {

	stock::writer folded;

	for ( int32_t i = 0; i < path.size ( ); i++ )
		folded.letter ( stock::lower ( path [ i ] ) );

	return stock::hash_of ( stock::hash_of ( folded.take ( ) ) ) | 1;

}

bool world::nesting_alike ( const stock::text& a, const stock::text& b ) {

	return stock::equal_folded ( a.get ( ), b.get ( ) );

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
		cells_put ( in, tops [ i ], in.types.parent, parent_link { crown, i, 0 } );

	hierarchy_gather ( in, tops );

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

	bool sorted = true;

	for ( int32_t i = 1; i < tops.count ( ); i++ )
		sorted = sorted && scene_before ( in, tops [ i - 1 ], tops [ i ] );

	for ( int32_t i = 0; i < tops.count ( ); i++ ) {

		hierarchy_set_parent ( in, tops [ i ], entity ( ), 0 );

		if ( !sorted )
			scene_set_order ( in, tops [ i ], i + 1 );

	}

	world_destroy ( in, crown );

	return true;

}

bool world::nesting_crowned ( const world& in, entity one, const stock::text& path ) {

	return path.ends ( NESTING_EXTENSION ) && scene_key ( in, one ) == nesting_key ( path );

}

const world::pattern_entry* world::nesting_entry ( const pattern_library& library, const stock::text& path ) {

	return path.ends ( NESTING_EXTENSION ) ? patterns_entry_key ( library, nesting_key ( path ) ) : patterns_entry ( library, path.get ( ) );

}

bool world::nesting_reaches ( const pattern_library& library, const stock::text& from, const stock::text& path ) {

	stock::list < stock::text > reached;

	reached.push ( from );

	for ( int32_t i = 0; i < reached.count ( ); i++ ) {

		if ( nesting_alike ( reached [ i ], path ) )
			return true;

		const pattern_entry* entry = nesting_entry ( library, reached [ i ] );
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

	stock::list < entity > crowns;
	int32_t moved = 0;

	for ( int32_t index = 0; index < in.entities.slots.count ( ); index++ ) {

		entity one = entities_at ( in.entities, static_cast < uint32_t > ( index ) );
		pattern_tag tag;

		if ( !one.valid ( ) || !world_has ( in, one, in.types.nested_scene ) || !patterns_tag ( in, one, tag ) || tag.instance != scene_key ( in, one ) || tag.source != tag.pattern )
			continue;

		stock::text path = nesting_file ( in, one );

		if ( path.ends ( NESTING_EXTENSION ) && nesting_key ( path ) != tag.pattern )
			crowns.push ( one );

	}

	for ( entity crown : crowns ) {

		stock::list < entity > members;
		uint64_t now = nesting_key ( nesting_file ( in, crown ) );
		pattern_tag top;

		patterns_tag ( in, crown, top );
		patterns_members ( in, top.pattern, top.instance, members );

		for ( entity member : members ) {

			pattern_tag tag;

			if ( scene_of ( in, member ) != scene_of ( in, crown ) )
				continue;

			patterns_tag ( in, member, tag );
			tag.pattern = now;

			if ( tag.source == top.pattern )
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

void world::nesting_dim ( world& in, entity camera ) {

	pattern_tag tag;

	if ( patterns_tag ( in, camera, tag ) ) {

		patterns_mark ( tag, in.types.types [ in.types.switched_off ].name.get ( ) );
		patterns_tag_set ( in, camera, tag );

	}

	if ( !world_has ( in, camera, in.types.switched_off ) )
		world_add ( in, camera, in.types.switched_off );

	hierarchy_rest ( in, camera );

}

bool world::nesting_under ( const world& in, entity one ) {

	for ( int32_t steps = 0; one.valid ( ) && steps < in.entities.slots.count ( ); steps++ ) {

		if ( world_has ( in, one, in.types.nested_scene ) )
			return true;

		one = hierarchy_parent ( in, one );

	}

	return false;

}