#include "world/passage/passage.h"
#include "world/assets/assets.h"
#include "world/beside/beside.h"
#include "world/cells/cells.h"
#include "world/layouts/own/own.h"
#include "world/lines/lines.h"
#include "world/links/hierarchy/hierarchy.h"
#include "world/links/transforms/transforms.h"
#include "world/patterns/patterns.h"
#include "stock/codecs/hashing/hashing.h"
#include "stock/strings/writer/writer.h"

void world::passage_offer ( world& into, const stock::text& name, const stock::text& letters ) {

	patterns_file ( into.scene_files, name, letters );

}

int32_t world::passage_find ( const world& in, const char* name ) {

	for ( int32_t i = 0; name && i < in.scene_files.count ( ); i++ )
		if ( in.scene_files [ i ].name == name )
			return i;

	return -1;

}

int32_t world::passage_find ( const world& in, uint64_t hash ) {

	for ( int32_t i = 0; i < in.scene_files.count ( ); i++ )
		if ( stock::hash_of ( in.scene_files [ i ].name ) == hash )
			return i;

	return -1;

}

uint32_t world::passage_changes ( const world& in, uint64_t& hash ) {

	own_open_scene now;

	cells_resource ( in, in.types.open_scene, now );
	hash = now.name;

	return now.changes;

}

void world::passage_first ( world& in, const stock::text& name ) {

	own_open_scene now;

	cells_resource ( in, in.types.open_scene, now );
	now.name = name.empty ( ) ? 0 : stock::hash_of ( name );
	cells_resource_put ( in, in.types.open_scene, now );

}

bool world::passage_stays ( const world& in, entity one, bool mirrored ) {

	for ( entity at = one; at.valid ( ); at = hierarchy_parent ( in, at ) )
		if ( world_has ( in, at, in.types.stays ) || ( mirrored && ( world_has ( in, at, in.types.net_entity ) || world_has ( in, at, in.types.net_part ) ) ) )
			return true;

	return false;

}

void world::passage_leave ( world& in, bool mirrored ) {

	stock::list < entity > staying;
	stock::list < entity > leaving;

	for ( int32_t index = 0; index < in.entities.slots.count ( ); index++ ) {

		entity one = entities_at ( in.entities, static_cast < uint32_t > ( index ) );

		if ( !one.valid ( ) )
			continue;

		entity parent = hierarchy_parent ( in, one );

		if ( !passage_stays ( in, one, mirrored ) )
			leaving.push ( one );
		else if ( parent.valid ( ) && !passage_stays ( in, parent, mirrored ) )
			staying.push ( one );

	}

	for ( entity one : staying )
		transforms_attach ( in, one, entity ( ), true );

	for ( entity one : leaving )
		if ( entities_alive ( in.entities, one ) )
			hierarchy_destroy_tree ( in, one );

}

void world::passage_enter ( world& into, const pattern_library& library ) {

	const world& from = *library.store;
	const pattern_entry& entry = library.entries [ 0 ];
	stock::table < uint64_t, entity > known;
	stock::table < uint64_t, entity > links;
	stock::list < entity > placed;
	stock::list < entity > made;

	scene_index ( into, known );

	for ( const pattern_part& part : entry.parts ) {

		bool here = false;

		for ( entity at = part.source; at.valid ( ) && !here; at = hierarchy_parent ( from, at ) )
			here = known.find ( scene_key ( from, at ) ) != nullptr;

		if ( here ) {

			const entity* kept = known.find ( scene_key ( from, part.source ) );

			if ( kept )
				links.set ( patterns_entity_key ( part.source ), *kept );

			placed.push ( entity ( ) );

			continue;

		}

		entity fresh = world_create_with ( into, part.types.data ( ), part.types.count ( ) );

		links.set ( patterns_entity_key ( part.source ), fresh );
		placed.push ( fresh );
		made.push ( fresh );

	}

	for ( int32_t i = 0; i < entry.parts.count ( ); i++ ) {

		if ( !placed [ i ].valid ( ) )
			continue;

		for ( int32_t type : entry.parts [ i ].types ) {

			uint8_t* target = world_write ( into, placed [ i ], type );
			const uint8_t* source = world_read ( from, entry.parts [ i ].source, type );

			if ( target && source )
				patterns_copy ( from, source, into, target, from.types.types [ type ], links );

		}

	}

	for ( int32_t i = 0; i < entry.parts.count ( ); i++ ) {

		own_scene_entry named;

		if ( placed [ i ].valid ( ) && cells_read ( from, entry.parts [ i ].source, from.types.scene_entry, named ) )
			cells_put ( into, placed [ i ], into.types.scene_entry, named );

	}

	patterns_relink ( into, made );

}

bool world::passage_open ( world& in, int32_t file, bool mirrored ) {

	if ( file < 0 || file >= in.scene_files.count ( ) )
		return false;

	const pattern_file& wanted = in.scene_files [ file ];
	pattern_library library;
	stock::text why;

	patterns_start ( library, in, 1 );
	assets_share ( in, *library.store );

	if ( !patterns_add ( library, wanted.name.get ( ), wanted.letters.get ( ), wanted.letters.size ( ), why ) ) {

		in.scene_problem = stock::writer ( ).add ( "the scene " ).add ( wanted.name ).add ( " does not read: " ).add ( why ).take ( );

		return false;

	}

	patterns_gather ( library );
	passage_leave ( in, mirrored );
	beside_clear ( in );
	passage_enter ( in, library );

	own_open_scene now;

	cells_resource ( in, in.types.open_scene, now );
	now.name = stock::hash_of ( wanted.name );
	now.changes++;
	cells_resource_put ( in, in.types.open_scene, now );

	return true;

}