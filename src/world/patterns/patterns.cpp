#include "world/patterns/patterns.h"
#include "world/cells/cells.h"
#include "world/layouts/own/own.h"
#include "world/assets/assets.h"
#include "world/lines/lines.h"
#include "world/links/hierarchy/hierarchy.h"
#include "world/nesting/nesting.h"
#include "world/keyed/keyed.h"
#include "stock/codecs/hashing/hashing.h"
#include "stock/containers/sorting/sorting.h"
#include "stock/memory/allocator/allocator.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/writer/writer.h"

world::pattern_library::~pattern_library ( ) {

	patterns_stop ( *this );

}

void world::patterns_start ( pattern_library& library, const world& like, uint64_t seed ) {

	patterns_stop ( library );
	library.store = stock::create < world > ( stock::memory_tag::WORLD );
	world_start ( *library.store );
	library.store->types = like.types;
	scenes_start ( library.set, seed );

}

void world::patterns_stop ( pattern_library& library ) {

	if ( library.store )
		stock::destroy ( library.store );

	library.store = nullptr;
	library.entries.clear ( );

}

bool world::patterns_add ( pattern_library& library, const char* name, const char* letters, int32_t size, stock::text& why ) {

	if ( !library.store || patterns_entry ( library, name ) ) {

		why = stock::text ( library.store ? "a pattern of that name is already in the library" : "the library is not started" );

		return false;

	}

	uint32_t scene = scenes_load ( *library.store, library.set, name, letters, size, why, stock::text ( name ).ends ( NESTING_EXTENSION ) );

	if ( scene == SCENE_NONE )
		return false;

	pattern_entry made;

	made.name = stock::text ( name );
	made.key = stock::hash_of ( made.name );
	made.scene = scene;
	library.entries.push ( stock::move ( made ) );

	return true;

}

bool world::patterns_save ( const pattern_library& library, const char* name, stock::lines_writer& out ) {

	const pattern_entry* entry = patterns_entry ( library, name );

	if ( !entry )
		return false;

	bool crowned = nesting_uncrown ( *library.store, entry->name );

	scenes_save ( *library.store, entry->scene, out );

	if ( crowned )
		nesting_crown ( *library.store, entry->scene, entry->name );

	return true;

}

const world::pattern_entry* world::patterns_entry ( const pattern_library& library, const char* name ) {

	for ( const pattern_entry& entry : library.entries )
		if ( entry.name == name )
			return &entry;

	return nullptr;

}

const world::pattern_entry* world::patterns_entry_key ( const pattern_library& library, uint64_t key ) {

	for ( const pattern_entry& entry : library.entries )
		if ( entry.key == key )
			return &entry;

	return nullptr;

}

world::entity world::patterns_root ( const pattern_library& library, const pattern_entry& entry ) {

	const world& in = *library.store;
	entity best;
	uint64_t best_key = 0;

	for ( int32_t index = 0; index < in.entities.slots.count ( ); index++ ) {

		entity one = entities_at ( in.entities, static_cast < uint32_t > ( index ) );

		if ( !one.valid ( ) || scene_of ( in, one ) != entry.scene )
			continue;

		entity parent = hierarchy_parent ( in, one );

		if ( parent.valid ( ) && scene_of ( in, parent ) == entry.scene )
			continue;

		uint64_t key = scene_key ( in, one );

		if ( !best.valid ( ) || key < best_key ) {

			best = one;
			best_key = key;

		}

	}

	return best;

}

world::entity world::patterns_place ( world& into, scene_set& set, uint32_t scene, const pattern_library& library, const char* name, stock::text& why ) {

	const pattern_entry* entry = patterns_entry ( library, name );

	if ( !entry || !library.store ) {

		why = stock::text ( "there is no pattern of that name" );

		return entity ( );

	}

	const world& from = *library.store;
	entity root = patterns_root ( library, *entry );
	stock::list < entity > sources;
	stock::list < entity > made;
	stock::table < uint64_t, entity > links;

	patterns_scene ( from, entry->scene, sources );
	scenes_fill ( into, set, scene, sources.count ( ), made );

	for ( int32_t i = 0; i < sources.count ( ); i++ )
		links.set ( patterns_entity_key ( sources [ i ] ), made [ i ] );

	const entity* placed_root = links.find ( patterns_entity_key ( root ) );
	uint64_t instance = placed_root ? scene_key ( into, *placed_root ) : 0;

	for ( int32_t i = 0; i < sources.count ( ); i++ ) {

		for ( int32_t type = 0; type < from.types.types.count ( ); type++ ) {

			if ( !patterns_copied ( type, from ) || !world_has ( from, sources [ i ], type ) )
				continue;

			uint8_t* target = world_has ( into, made [ i ], type ) ? world_write ( into, made [ i ], type ) : world_add ( into, made [ i ], type );
			const uint8_t* source = world_read ( from, sources [ i ], type );

			if ( target && source )
				patterns_copy ( from, source, into, target, from.types.types [ type ], links );

		}

		pattern_tag tag;

		tag.pattern = entry->key;
		tag.source = scene_key ( from, sources [ i ] );
		tag.instance = instance;
		patterns_tag_set ( into, made [ i ], tag );

	}

	patterns_relink ( into, made );

	for ( entity one : made )
		if ( entry->name.ends ( NESTING_EXTENSION ) && nesting_films ( into, one ) )
			nesting_dim ( into, one );

	return placed_root ? *placed_root : entity ( );

}

void world::patterns_file ( stock::list < pattern_file >& files, const stock::text& name, const stock::text& letters ) {

	pattern_file made;

	made.name = name;
	made.letters = letters;

	for ( pattern_file& file : files ) {

		if ( !( file.name == name ) )
			continue;

		file = stock::move ( made );

		return;

	}

	files.push ( stock::move ( made ) );

}

void world::patterns_offer ( world& into, const stock::text& name, const stock::text& letters ) {

	patterns_file ( into.pattern_files, name, letters );

}

void world::patterns_share ( const world& from, world& into ) {

	into.pattern_files = from.pattern_files;
	into.scene_files = from.scene_files;
	patterns_build ( into );

}

void world::patterns_build ( world& in ) {

	if ( in.patterns )
		stock::destroy ( in.patterns );

	in.patterns = nullptr;

	if ( in.pattern_files.empty ( ) )
		return;

	in.patterns = stock::create < pattern_library > ( stock::memory_tag::WORLD );
	patterns_start ( *in.patterns, in, 1 );
	assets_share ( in, *in.patterns->store );

	for ( pattern_file& file : in.pattern_files ) {

		file.problem = stock::text ( );
		patterns_add ( *in.patterns, file.name.get ( ), file.letters.get ( ), file.letters.size ( ), file.problem );

	}

	patterns_gather ( *in.patterns );

}

void world::patterns_gather ( pattern_library& library ) {

	const world& from = *library.store;

	for ( pattern_entry& entry : library.entries )
		entry.parts.clear ( );

	for ( int32_t index = 0; index < from.entities.slots.count ( ); index++ ) {

		pattern_part part;

		part.source = entities_at ( from.entities, static_cast < uint32_t > ( index ) );

		if ( !part.source.valid ( ) )
			continue;

		for ( int32_t type = 0; type < from.types.types.count ( ); type++ )
			if ( patterns_copied ( type, from ) && world_has ( from, part.source, type ) )
				part.types.push ( type );

		uint32_t scene = scene_of ( from, part.source );

		for ( pattern_entry& entry : library.entries )
			if ( entry.scene == scene )
				entry.parts.push ( stock::move ( part ) );

	}

	for ( pattern_entry& entry : library.entries ) {

		stock::sort_stable ( entry.parts, [ & ] ( const pattern_part& a, const pattern_part& b ) {

			return scene_key ( from, a.source ) < scene_key ( from, b.source );

		} );

		entity root = patterns_root ( library, entry );

		for ( int32_t i = 0; i < entry.parts.count ( ); i++ )
			if ( entry.parts [ i ].source == root )
				entry.root = i;

	}

}

const world::pattern_entry* world::patterns_ready ( const world& in, const char* name ) {

	const pattern_entry* entry = in.patterns && name ? patterns_entry_key ( *in.patterns, stock::hash_of ( stock::text ( name ) ) ) : nullptr;

	return entry && !entry->parts.empty ( ) ? entry : nullptr;

}

world::entity world::patterns_spawn ( world& into, uint64_t key ) {

	const pattern_entry* entry = into.patterns ? patterns_entry_key ( *into.patterns, key ) : nullptr;

	if ( !entry || entry->parts.empty ( ) )
		return entity ( );

	const world& from = *into.patterns->store;
	stock::list < entity > made;
	stock::table < uint64_t, entity > links;

	for ( const pattern_part& part : entry->parts ) {

		entity fresh = world_create_with ( into, part.types.data ( ), part.types.count ( ) );

		links.set ( patterns_entity_key ( part.source ), fresh );
		made.push ( fresh );

	}

	for ( int32_t i = 0; i < entry->parts.count ( ); i++ ) {

		for ( int32_t type : entry->parts [ i ].types ) {

			uint8_t* target = world_write ( into, made [ i ], type );
			const uint8_t* source = world_read ( from, entry->parts [ i ].source, type );

			if ( target && source )
				patterns_copy ( from, source, into, target, from.types.types [ type ], links );

		}

	}

	patterns_relink ( into, made );

	return made [ entry->root ];

}

bool world::patterns_tag ( const world& in, entity one, pattern_tag& out ) {

	own_pattern_member member;

	if ( !cells_read ( in, one, in.types.pattern_member, member ) )
		return false;

	out.pattern = member.pattern;
	out.source = member.source;
	out.instance = member.instance;
	out.overrides = stock::text ( cells_text ( in, member.overrides ) );

	return true;

}

void world::patterns_tag_set ( world& in, entity one, const pattern_tag& tag ) {

	own_pattern_member member;

	if ( !world_has ( in, one, in.types.pattern_member ) )
		world_add ( in, one, in.types.pattern_member );

	if ( !cells_read ( in, one, in.types.pattern_member, member ) )
		return;

	store_handle handle = cells_handle ( member.overrides );

	store_text_set ( in.data, handle, tag.overrides.get ( ) );
	member.pattern = tag.pattern;
	member.source = tag.source;
	member.instance = tag.instance;
	cells_hold ( member.overrides, handle );
	cells_write ( in, one, in.types.pattern_member, member );

}

void world::patterns_members ( const world& in, uint64_t pattern, uint64_t instance, stock::list < entity >& out ) {

	out.clear ( );

	for ( int32_t index = 0; index < in.entities.slots.count ( ); index++ ) {

		entity one = entities_at ( in.entities, static_cast < uint32_t > ( index ) );
		own_pattern_member member;

		if ( one.valid ( ) && cells_read ( in, one, in.types.pattern_member, member ) && member.pattern == pattern && member.instance == instance )
			out.push ( one );

	}

}

void world::patterns_instances ( const world& in, uint64_t pattern, stock::list < uint64_t >& out ) {

	stock::group < uint64_t > known;

	out.clear ( );

	for ( int32_t index = 0; index < in.entities.slots.count ( ); index++ ) {

		entity one = entities_at ( in.entities, static_cast < uint32_t > ( index ) );
		own_pattern_member member;

		if ( one.valid ( ) && cells_read ( in, one, in.types.pattern_member, member ) && member.pattern == pattern && known.add ( member.instance ) )
			out.push ( member.instance );

	}

}

world::entity world::patterns_member_for ( const world& in, uint64_t pattern, uint64_t instance, uint64_t source ) {

	for ( int32_t index = 0; index < in.entities.slots.count ( ); index++ ) {

		entity one = entities_at ( in.entities, static_cast < uint32_t > ( index ) );
		own_pattern_member member;

		if ( one.valid ( ) && cells_read ( in, one, in.types.pattern_member, member ) && member.pattern == pattern && member.instance == instance && member.source == source )
			return one;

	}

	return entity ( );

}

void world::patterns_scene ( const world& in, uint32_t scene, stock::list < entity >& out ) {

	out.clear ( );

	for ( int32_t index = 0; index < in.entities.slots.count ( ); index++ ) {

		entity one = entities_at ( in.entities, static_cast < uint32_t > ( index ) );

		if ( one.valid ( ) && scene_of ( in, one ) == scene )
			out.push ( one );

	}

	stock::sort_stable ( out, [ & ] ( entity a, entity b ) {

		return scene_key ( in, a ) < scene_key ( in, b );

	} );

}

void world::patterns_sources ( const world& from, const pattern_entry& entry, pattern_sources& out ) {

	out.places.clear ( );
	out.types.clear ( );
	out.nested = entry.name.ends ( NESTING_EXTENSION );
	patterns_scene ( from, entry.scene, out.order );

	for ( entity source : out.order )
		out.places.set ( scene_key ( from, source ), source );

	for ( int32_t type = 0; type < from.types.types.count ( ); type++ )
		if ( patterns_copied ( type, from ) )
			out.types.push ( type );

}

void world::patterns_copies ( const world& in, uint64_t pattern, stock::list < pattern_copy >& out ) {

	stock::table < uint64_t, int32_t > known;

	out.clear ( );

	for ( int32_t index = 0; index < in.entities.slots.count ( ); index++ ) {

		entity one = entities_at ( in.entities, static_cast < uint32_t > ( index ) );
		own_pattern_member member;

		if ( !one.valid ( ) || !cells_read ( in, one, in.types.pattern_member, member ) || member.pattern != pattern )
			continue;

		uint32_t scene = scene_of ( in, one );
		uint64_t key = stock::hash_fold ( member.instance ^ HASH_FIRST, scene ^ HASH_SECOND );
		const int32_t* found = known.find ( key );
		int32_t at = found ? *found : out.count ( );

		if ( !found ) {

			pattern_copy made;

			made.instance = member.instance;
			made.scene = scene;
			known.set ( key, at );
			out.push ( stock::move ( made ) );

		}

		pattern_copy& copy = out [ at ];

		copy.members.push ( one );
		copy.sources.push ( member.source );

		if ( !copy.places.has ( member.source ) )
			copy.places.set ( member.source, one );

		if ( scene_key ( in, one ) == member.instance )
			copy.root = one;

	}

}

void world::patterns_pairs ( const pattern_sources& sources, const pattern_copy& copy, bool back, stock::table < uint64_t, entity >& out ) {

	out.clear ( );

	for ( int32_t i = 0; i < copy.members.count ( ); i++ ) {

		const entity* source = sources.places.find ( copy.sources [ i ] );

		if ( !source )
			continue;

		if ( back )
			out.set ( patterns_entity_key ( copy.members [ i ] ), *source );
		else
			out.set ( patterns_entity_key ( *source ), copy.members [ i ] );

	}

}

bool world::patterns_partly ( const pattern_tag& tag, const stock::text& type ) {

	stock::text wanted = stock::writer ( ).letter ( ' ' ).add ( type ).letter ( '.' ).take ( );

	return !tag.overrides.empty ( ) && stock::writer ( ).letter ( ' ' ).add ( tag.overrides ).take ( ).find ( wanted.get ( ) ) >= 0;

}

bool world::patterns_overridden ( const pattern_tag& tag, const char* path ) {

	stock::text wanted ( path );
	int32_t start = 0;

	for ( int32_t at = 0; at <= tag.overrides.size ( ); at++ ) {

		if ( at < tag.overrides.size ( ) && tag.overrides [ at ] != ' ' )
			continue;

		if ( at > start && tag.overrides.part ( start, at - start ) == wanted )
			return true;

		start = at + 1;

	}

	return false;

}

void world::patterns_mark ( pattern_tag& tag, const char* path ) {

	if ( patterns_overridden ( tag, path ) )
		return;

	stock::writer joined;

	joined.add ( tag.overrides );

	if ( !tag.overrides.empty ( ) )
		joined.letter ( ' ' );

	joined.add ( path );
	tag.overrides = stock::text ( joined.get ( ), joined.size ( ) );

}

bool world::patterns_unmark ( pattern_tag& tag, const char* path ) {

	stock::text wanted ( path );
	stock::writer kept;
	int32_t start = 0;
	bool found = false;

	for ( int32_t at = 0; at <= tag.overrides.size ( ); at++ ) {

		if ( at < tag.overrides.size ( ) && tag.overrides [ at ] != ' ' )
			continue;

		if ( at > start ) {

			stock::text one = tag.overrides.part ( start, at - start );

			if ( one == wanted ) {

				found = true;

			} else {

				if ( kept.size ( ) > 0 )
					kept.letter ( ' ' );

				kept.add ( one );

			}

		}

		start = at + 1;

	}

	tag.overrides = stock::text ( kept.get ( ), kept.size ( ) );

	return found;

}

int32_t world::patterns_detect ( world& in, const pattern_library& library, uint64_t pattern ) {

	const pattern_entry* entry = patterns_entry_key ( library, pattern );
	stock::list < pattern_copy > copies;
	pattern_sources sources;
	int32_t marked = 0;

	if ( !entry || !library.store )
		return 0;

	const world& from = *library.store;

	patterns_copies ( in, pattern, copies );

	if ( copies.empty ( ) )
		return 0;

	patterns_sources ( from, *entry, sources );

	for ( const pattern_copy& copy : copies ) {

		stock::table < uint64_t, entity > links;

		patterns_pairs ( sources, copy, false, links );

		for ( int32_t i = 0; i < copy.members.count ( ); i++ ) {

			entity member = copy.members [ i ];
			const entity* source = sources.places.find ( copy.sources [ i ] );
			pattern_tag tag;

			patterns_tag ( in, member, tag );

			int32_t before = tag.overrides.size ( );

			if ( !source )
				continue;

			for ( int32_t type : sources.types ) {

				const type_record& record = from.types.types [ type ];
				bool in_source = world_has ( from, *source, type );
				bool in_member = world_has ( in, member, type );

				if ( in_source != in_member ) {

					patterns_mark ( tag, record.name.get ( ) );

					continue;

				}

				if ( !in_source || patterns_overridden ( tag, record.name.get ( ) ) )
					continue;

				const uint8_t* a = world_read ( from, *source, type );
				const uint8_t* b = world_read ( in, member, type );

				for ( const field_record& field : record.fields ) {

					if ( patterns_same ( from, a + field.offset, in, b + field.offset, field, links ) )
						continue;

					stock::writer path;

					path.add ( record.name ).letter ( '.' ).add ( field.name );
					patterns_mark ( tag, path.get ( ) );

				}

			}

			if ( tag.overrides.size ( ) != before ) {

				patterns_tag_set ( in, member, tag );
				marked++;

			}

		}

	}

	return marked;

}

void world::patterns_sync ( world& in, scene_set&, const pattern_library& library, uint64_t pattern ) {

	const pattern_entry* entry = patterns_entry_key ( library, pattern );
	stock::list < pattern_copy > copies;
	pattern_sources sources;
	pattern_ids ids;

	if ( !entry || !library.store )
		return;

	patterns_copies ( in, pattern, copies );

	if ( copies.empty ( ) )
		return;

	patterns_sources ( *library.store, *entry, sources );

	for ( pattern_copy& copy : copies )
		if ( copy.root.valid ( ) )
			patterns_sync_copy ( in, *library.store, pattern, sources, copy, ids );

}

void world::patterns_fill ( world& in, uint32_t among, const world& from, const stock::list < entity >& missing, const pattern_copy& copy, pattern_ids& ids, stock::list < entity >& out ) {

	if ( missing.empty ( ) )
		return;

	if ( !ids.ready || ids.among != among ) {

		ids.known.clear ( );
		ids.among = among;
		ids.ready = true;

		for ( int32_t index = 0; index < in.entities.slots.count ( ); index++ ) {

			entity one = entities_at ( in.entities, static_cast < uint32_t > ( index ) );

			if ( one.valid ( ) && scene_within ( in, one, among ) )
				ids.known.add ( scene_key ( in, one ) );

		}

	}

	for ( entity source : missing ) {

		uint64_t id = stock::hash_fold ( copy.instance ^ HASH_FIRST, scene_key ( from, source ) ^ HASH_SECOND );

		while ( id == 0 || !ids.known.add ( id ) )
			id = stock::hash_of ( id + 1 );

		entity made = world_create ( in );

		cells_put ( in, made, in.types.scene_entry, own_scene_entry { id, copy.scene } );
		out.push ( made );

	}

}

stock::text world::patterns_gone ( uint64_t source ) {

	return stock::writer ( ).add ( PATTERNS_GONE ).natural ( source ).take ( );

}

bool world::patterns_dropped ( const world& from, entity source, const pattern_tag& crown ) {

	if ( crown.overrides.find ( PATTERNS_GONE ) < 0 )
		return false;

	for ( entity at = source; at.valid ( ); at = hierarchy_parent ( from, at ) )
		if ( patterns_overridden ( crown, patterns_gone ( scene_key ( from, at ) ).get ( ) ) )
			return true;

	return false;

}

void world::patterns_tidy ( world& in, const pattern_sources& sources, const pattern_copy& copy, pattern_tag& crown ) {

	stock::list < stock::text > stale;
	int32_t start = 0;

	if ( crown.overrides.find ( PATTERNS_GONE ) < 0 )
		return;

	for ( int32_t at = 0; at <= crown.overrides.size ( ); at++ ) {

		if ( at < crown.overrides.size ( ) && crown.overrides [ at ] != ' ' )
			continue;

		stock::text one = crown.overrides.part ( start, at - start );
		uint64_t source = 0;

		for ( int32_t i = static_cast < int32_t > ( sizeof ( PATTERNS_GONE ) ) - 1; one.starts ( PATTERNS_GONE ) && i < one.size ( ); i++ )
			source = source * 10 + static_cast < uint64_t > ( one [ i ] - '0' );

		if ( one.starts ( PATTERNS_GONE ) && ( !sources.places.has ( source ) || copy.places.has ( source ) ) )
			stale.push ( one );

		start = at + 1;

	}

	for ( const stock::text& one : stale )
		patterns_unmark ( crown, one.get ( ) );

	if ( !stale.empty ( ) )
		patterns_tag_set ( in, copy.root, crown );

}

void world::patterns_sync_copy ( world& in, const world& from, uint64_t pattern, const pattern_sources& sources, pattern_copy& copy, pattern_ids& ids ) {

	stock::list < entity > missing;
	stock::list < entity > made;
	stock::list < entity > moved;
	stock::table < uint64_t, entity > links;
	pattern_tag crown;

	for ( int32_t i = copy.members.count ( ) - 1; i >= 0; i-- ) {

		entity member = copy.members [ i ];

		if ( sources.places.has ( copy.sources [ i ] ) )
			continue;

		if ( hierarchy_parent ( in, member ).valid ( ) )
			hierarchy_unlist ( in, hierarchy_parent ( in, member ), member );

		world_destroy ( in, member );
		copy.members.remove ( i );
		copy.sources.remove ( i );

	}

	patterns_tag ( in, copy.root, crown );
	patterns_tidy ( in, sources, copy, crown );

	for ( entity source : sources.order )
		if ( !copy.places.has ( scene_key ( from, source ) ) && !patterns_dropped ( from, source, crown ) )
			missing.push ( source );

	patterns_fill ( in, &in == &from ? copy.scene : SCENE_EVERY, from, missing, copy, ids, made );

	for ( int32_t i = 0; i < made.count ( ); i++ ) {

		pattern_tag tag;

		tag.pattern = pattern;
		tag.source = scene_key ( from, missing [ i ] );
		tag.instance = copy.instance;
		patterns_tag_set ( in, made [ i ], tag );
		copy.members.push ( made [ i ] );
		copy.sources.push ( tag.source );
		copy.places.set ( tag.source, made [ i ] );

	}

	patterns_pairs ( sources, copy, false, links );

	for ( entity source : sources.order ) {

		const entity* here = copy.places.find ( scene_key ( from, source ) );

		if ( !here )
			continue;

		entity member = *here;
		entity above = hierarchy_parent ( in, member );
		int32_t order = hierarchy_order ( in, member );
		bool rested = world_has ( in, member, in.types.switched_off );
		bool filmed = nesting_films ( in, member );
		pattern_tag tag;

		patterns_tag ( in, member, tag );

		for ( int32_t type : sources.types )
			patterns_sync_type ( in, member, tag, from, source, type, links );

		entity under = hierarchy_parent ( in, member );

		if ( under != above || ( under.valid ( ) && hierarchy_order ( in, member ) != order ) ) {

			if ( above.valid ( ) )
				hierarchy_unlist ( in, above, member );

			moved.push ( member );

		}

		if ( sources.nested && !filmed && nesting_films ( in, member ) )
			nesting_dim ( in, member );
		else if ( rested != world_has ( in, member, in.types.switched_off ) || ( above.valid ( ) && !under.valid ( ) ) )
			hierarchy_rest ( in, member );

	}

	patterns_relink ( in, moved );

}

void world::patterns_sync_type ( world& in, entity member, const pattern_tag& tag, const world& from, entity source, int32_t type, const stock::table < uint64_t, entity >& links ) {

	const type_record& record = from.types.types [ type ];
	bool in_source = world_has ( from, source, type );
	bool in_member = world_has ( in, member, type );

	if ( ( !in_source && !in_member ) || patterns_overridden ( tag, record.name.get ( ) ) )
		return;

	if ( !in_source ) {

		world_remove ( in, member, type );

		return;

	}

	if ( !in_member )
		world_add ( in, member, type );

	const uint8_t* a = world_read ( from, source, type );
	uint8_t* b = world_write ( in, member, type );

	if ( !a || !b )
		return;

	if ( !patterns_partly ( tag, record.name ) ) {

		patterns_copy ( from, a, in, b, record, links );

		return;

	}

	for ( const field_record& field : record.fields ) {

		stock::writer path;

		path.add ( record.name ).letter ( '.' ).add ( field.name );

		if ( patterns_overridden ( tag, path.get ( ) ) )
			continue;

		type_record single;

		single.fields.push ( field );
		patterns_copy ( from, a, in, b, single, links );

	}

}

bool world::patterns_update ( world& in, scene_set& set, pattern_library& library, const char* name, const char* letters, int32_t size, stock::text& why ) {

	const pattern_entry* found = patterns_entry ( library, name );

	if ( !found || !library.store ) {

		why = stock::text ( "there is no pattern of that name" );

		return false;

	}

	uint64_t key = found->key;
	stock::list < uint64_t > chain;
	stock::lines_writer before;

	chain.push ( key );
	patterns_dependents ( library, key, chain );

	for ( uint64_t one : chain ) {

		patterns_detect ( *library.store, library, one );
		patterns_detect ( in, library, one );

	}

	patterns_save ( library, name, before );

	pattern_entry* entry = nullptr;

	for ( pattern_entry& one : library.entries )
		if ( one.key == key )
			entry = &one;

	scenes_unload ( *library.store, library.set, entry->scene );

	uint32_t scene = scenes_load ( *library.store, library.set, name, letters, size, why, stock::text ( name ).ends ( NESTING_EXTENSION ) );

	if ( scene == SCENE_NONE ) {

		stock::text ignored;

		entry->scene = scenes_load ( *library.store, library.set, name, before.out.get ( ), before.out.size ( ), ignored, entry->name.ends ( NESTING_EXTENSION ) );
		nesting_crown ( *library.store, entry->scene, entry->name );

		return false;

	}

	entry->scene = scene;
	nesting_crown ( *library.store, scene, entry->name );

	for ( uint64_t one : chain )
		patterns_sync ( *library.store, library.set, library, one );

	for ( uint64_t one : chain )
		patterns_sync ( in, set, library, one );

	return true;

}

bool world::patterns_revert ( world& in, const pattern_library& library, entity one, const char* path ) {

	pattern_tag tag;

	if ( !library.store || !patterns_tag ( in, one, tag ) )
		return false;

	if ( path ) {

		if ( !patterns_unmark ( tag, path ) )
			return false;

		stock::text whole ( path );
		int32_t dot = whole.find ( "." );

		if ( dot >= 0 )
			patterns_unmark ( tag, whole.part ( 0, dot ).get ( ) );

	} else {

		tag.overrides = stock::text ( );

	}

	patterns_tag_set ( in, one, tag );

	const world& from = *library.store;
	const pattern_entry* entry = patterns_entry_key ( library, tag.pattern );
	stock::list < pattern_copy > copies;
	pattern_sources sources;
	entity source;
	stock::table < uint64_t, entity > links;
	stock::text only_type;
	stock::text only_field;

	if ( !entry )
		return false;

	patterns_sources ( from, *entry, sources );
	patterns_copies ( in, tag.pattern, copies );

	const entity* found = sources.places.find ( tag.source );

	if ( !found )
		return false;

	source = *found;

	if ( path ) {

		stock::text whole ( path );
		int32_t dot = whole.find ( "." );

		only_type = dot >= 0 ? whole.part ( 0, dot ) : whole;
		only_field = dot >= 0 ? whole.part ( dot + 1, whole.size ( ) - dot - 1 ) : stock::text ( );

	}

	for ( const pattern_copy& copy : copies )
		if ( copy.instance == tag.instance && copy.scene == scene_of ( in, one ) )
			patterns_pairs ( sources, copy, false, links );

	for ( int32_t type = 0; type < from.types.types.count ( ); type++ ) {

		const type_record& record = from.types.types [ type ];

		if ( !patterns_copied ( type, from ) || ( path && !( record.name == only_type ) ) || patterns_overridden ( tag, record.name.get ( ) ) )
			continue;

		if ( !world_has ( from, source, type ) ) {

			if ( world_has ( in, one, type ) && only_field.empty ( ) )
				world_remove ( in, one, type );

			continue;

		}

		if ( !world_has ( in, one, type ) )
			world_add ( in, one, type );

		if ( type == in.types.parent && hierarchy_parent ( in, one ).valid ( ) )
			hierarchy_unlist ( in, hierarchy_parent ( in, one ), one );

		for ( const field_record& field : record.fields ) {

			stock::writer place;

			place.add ( record.name ).letter ( '.' ).add ( field.name );

			if ( ( !only_field.empty ( ) && !( field.name == only_field ) ) || patterns_overridden ( tag, place.get ( ) ) )
				continue;

			type_record single;

			single.fields.push ( field );
			patterns_copy ( from, world_read ( from, source, type ), in, world_write ( in, one, type ), single, links );

		}

	}

	stock::list < entity > moved;

	moved.push ( one );
	patterns_relink ( in, moved );
	hierarchy_rest ( in, one );

	return true;

}

bool world::patterns_apply ( world& in, scene_set& set, pattern_library& library, entity one, stock::text& why ) {

	pattern_tag tag;

	if ( !library.store || !patterns_tag ( in, one, tag ) ) {

		why = stock::text ( "the entity is not part of a placed pattern" );

		return false;

	}

	const pattern_entry* entry = patterns_entry_key ( library, tag.pattern );

	if ( !entry ) {

		why = stock::text ( "the entity's pattern is not in the library" );

		return false;

	}

	uint64_t key = entry->key;
	uint32_t scene = entry->scene;
	stock::text name = entry->name;
	stock::list < uint64_t > chain;

	chain.push ( key );
	patterns_dependents ( library, key, chain );

	for ( uint64_t each : chain ) {

		patterns_detect ( *library.store, library, each );
		patterns_detect ( in, library, each );

	}

	world& to = *library.store;
	stock::list < pattern_copy > copies;
	pattern_sources sources;
	int32_t at = -1;

	patterns_copies ( in, key, copies );

	for ( int32_t i = 0; i < copies.count ( ); i++ )
		if ( copies [ i ].instance == tag.instance && copies [ i ].scene == scene_of ( in, one ) )
			at = i;

	if ( at < 0 || !copies [ at ].root.valid ( ) ) {

		why = stock::text ( "the copy's top entity is gone" );

		return false;

	}

	pattern_copy& copy = copies [ at ];

	patterns_sources ( to, *entry, sources );

	for ( int32_t i = 0; i < copy.members.count ( ); i++ ) {

		if ( sources.places.has ( copy.sources [ i ] ) )
			continue;

		entity fresh = scenes_create ( to, library.set, scene );
		pattern_tag own;

		patterns_tag ( in, copy.members [ i ], own );
		own.source = scene_key ( to, fresh );
		patterns_tag_set ( in, copy.members [ i ], own );
		copy.sources [ i ] = own.source;
		copy.places.set ( own.source, copy.members [ i ] );
		sources.places.set ( own.source, fresh );

	}

	for ( entity source : sources.order ) {

		if ( copy.places.has ( scene_key ( to, source ) ) )
			continue;

		if ( hierarchy_parent ( to, source ).valid ( ) )
			hierarchy_unlist ( to, hierarchy_parent ( to, source ), source );

		world_destroy ( to, source );

	}

	stock::table < uint64_t, entity > back;
	stock::list < entity > changed;

	patterns_pairs ( sources, copy, true, back );

	for ( int32_t i = 0; i < copy.members.count ( ); i++ ) {

		entity member = copy.members [ i ];
		entity source = *sources.places.find ( copy.sources [ i ] );
		bool dimmed = sources.nested && nesting_films ( in, member );
		pattern_tag own;

		if ( nesting_crowned ( to, source, name ) )
			continue;

		patterns_tag ( in, member, own );
		changed.push ( source );

		for ( int32_t type : sources.types ) {

			bool in_member = world_has ( in, member, type );
			bool in_source = world_has ( to, source, type );

			if ( dimmed && type == in.types.switched_off )
				continue;

			if ( type == to.types.parent && hierarchy_parent ( to, source ).valid ( ) )
				hierarchy_unlist ( to, hierarchy_parent ( to, source ), source );

			if ( !in_member ) {

				if ( in_source )
					world_remove ( to, source, type );

				continue;

			}

			uint8_t* target = in_source ? world_write ( to, source, type ) : world_add ( to, source, type );
			const uint8_t* from = world_read ( in, member, type );

			if ( target && from )
				patterns_copy ( in, from, to, target, in.types.types [ type ], back );

		}

		own.overrides = stock::text ( );

		if ( dimmed )
			patterns_mark ( own, in.types.types [ in.types.switched_off ].name.get ( ) );

		patterns_tag_set ( in, member, own );

	}

	patterns_relink ( to, changed );

	for ( uint64_t each : chain )
		patterns_sync ( to, library.set, library, each );

	for ( uint64_t each : chain )
		patterns_sync ( in, set, library, each );

	return true;

}

world::entity world::patterns_nest ( pattern_library& library, const char* outer, const char* inner, stock::text& why ) {

	const pattern_entry* holder = patterns_entry ( library, outer );

	if ( !holder || !patterns_entry ( library, inner ) ) {

		why = stock::text ( "both patterns must be in the library" );

		return entity ( );

	}

	entity parent = patterns_root ( library, *holder );
	entity placed = patterns_place ( *library.store, library.set, holder->scene, library, inner, why );

	if ( placed.valid ( ) && parent.valid ( ) )
		hierarchy_set_parent ( *library.store, placed, parent, 0 );

	return placed;

}

bool world::patterns_variant ( pattern_library& library, const char* base, const char* name, stock::text& why ) {

	if ( !patterns_entry ( library, base ) || patterns_entry ( library, name ) ) {

		why = stock::text ( "the base must be in the library and the variant's name free" );

		return false;

	}

	uint32_t scene = scenes_open ( library.set, name );
	entity placed = patterns_place ( *library.store, library.set, scene, library, base, why );

	if ( !placed.valid ( ) )
		return false;

	pattern_entry made;

	made.name = stock::text ( name );
	made.key = stock::hash_of ( made.name );
	made.scene = scene;
	library.entries.push ( stock::move ( made ) );

	return true;

}

bool world::patterns_copied ( int32_t type, const world& in ) {

	return scene_saved ( in, type ) && type != in.types.pattern_member;

}

void world::patterns_copy ( const world& from, const uint8_t* source, world& to, uint8_t* target, const type_record& record, const stock::table < uint64_t, entity >& links ) {

	for ( const field_record& field : record.fields ) {

		const type_record* nested = field.kind == field_kind::RECORD ? types_at ( from.types, field.record ) : nullptr;
		int32_t step = nested ? nested->size : field_size ( field.kind );

		for ( int32_t i = 0; i < field.count; i++ ) {

			const uint8_t* a = source + field.offset + i * step;
			uint8_t* b = target + field.offset + i * step;

			switch ( field.kind ) {

				case field_kind::RECORD: {

					if ( !nested )
						break;

					type_record shifted = *nested;

					patterns_copy ( from, a, to, b, shifted, links );

					break;

				}

				case field_kind::ENTITY: {

					entity link;
					entity mapped;

					stock::bytes_copy ( &link, a, 8 );

					if ( entities_alive ( from.entities, link ) ) {

						const entity* found = links.find ( patterns_entity_key ( link ) );

						if ( found )
							mapped = *found;

					}

					stock::bytes_copy ( b, &mapped, 8 );

					break;

				}

				case field_kind::ASSET: {

					uint64_t key = 0;

					stock::bytes_copy ( &key, a, 8 );

					stock::text path ( assets_path ( from, key ) );
					const stock::text* id = from.asset_ids.find ( path );

					if ( id )
						assets_learn ( to, path, stock::text ( *id ) );
					else if ( !path.empty ( ) )
						to.asset_paths.set ( key, path );

					stock::bytes_copy ( b, &key, 8 );

					break;

				}

				case field_kind::TEXT: {

					store_handle was;
					store_handle now;

					stock::bytes_copy ( &was, a, 8 );
					stock::bytes_copy ( &now, b, 8 );
					store_text_set ( to.data, now, store_text ( from.data, was ) );
					stock::bytes_copy ( b, &now, 8 );

					break;

				}

				case field_kind::BUFFER: {

					store_handle was;
					store_handle now;

					stock::bytes_copy ( &was, a, 8 );
					stock::bytes_copy ( &now, b, 8 );
					store_free ( to.data, now );

					int32_t size = store_size ( from.data, was );

					now = store_make ( to.data, size );

					if ( size > 0 )
						stock::bytes_copy ( store_bytes ( to.data, now ), store_bytes ( from.data, was ), size );

					if ( field_lists ( field ) && size > 0 ) {

						type_record listed;

						listed.fields.push ( field_items ( from.types, field, size ) );
						patterns_copy ( from, store_bytes ( from.data, was ), to, store_bytes ( to.data, now ), listed, links );

						if ( field.keyed )
							keyed_settle ( to, field, now, false );

					}

					stock::bytes_copy ( b, &now, 8 );

					break;

				}

				default:

					stock::bytes_copy ( b, a, step );

					break;

			}

		}

	}

}

bool world::patterns_same_map ( const world& from, store_handle source, const world& to, store_handle target, const field_record& field, const stock::table < uint64_t, entity >& links ) {

	const type_record* entry = types_at ( from.types, field.item_record );
	int32_t step = field_item_size ( from.types, field );
	int32_t size = store_size ( from.data, source );
	int32_t found = store_size ( to.data, target );
	int32_t met = 0;

	if ( !entry || step <= 0 )
		return size == found;

	const uint8_t* a = store_bytes ( from.data, source );
	const uint8_t* b = store_bytes ( to.data, target );

	for ( int32_t at = 0; at + step <= size; at += step ) {

		uint8_t key [ 8 ] = { };
		bool known = false;

		stock::bytes_copy ( key, a + at, field_size ( entry->fields [ 0 ].kind ) );

		if ( entry->fields [ 0 ].kind == field_kind::ENTITY ) {

			entity link;

			stock::bytes_copy ( &link, key, 8 );

			const entity* mapped = entities_alive ( from.entities, link ) ? links.find ( patterns_entity_key ( link ) ) : nullptr;

			if ( !mapped )
				continue;

			stock::bytes_copy ( key, mapped, 8 );

		}

		int32_t place = keyed_place ( to.types, field, b, found, key, known );

		if ( !known )
			return false;

		for ( int32_t i = 1; i < entry->fields.count ( ); i++ )
			if ( !patterns_same ( from, a + at + entry->fields [ i ].offset, to, b + place * step + entry->fields [ i ].offset, entry->fields [ i ], links ) )
				return false;

		met += step;

	}

	return met == found;

}

bool world::patterns_same ( const world& from, const uint8_t* source, const world& to, const uint8_t* target, const field_record& field, const stock::table < uint64_t, entity >& links ) {

	const type_record* nested = field.kind == field_kind::RECORD ? types_at ( from.types, field.record ) : nullptr;
	int32_t step = nested ? nested->size : field_size ( field.kind );

	for ( int32_t i = 0; i < field.count; i++ ) {

		const uint8_t* a = source + i * step;
		const uint8_t* b = target + i * step;

		switch ( field.kind ) {

			case field_kind::RECORD: {

				if ( !nested )
					break;

				for ( const field_record& inner : nested->fields )
					if ( !patterns_same ( from, a + inner.offset, to, b + inner.offset, inner, links ) )
						return false;

				break;

			}

			case field_kind::ENTITY: {

				entity link;
				entity mapped;
				entity held;

				stock::bytes_copy ( &link, a, 8 );
				stock::bytes_copy ( &held, b, 8 );

				if ( entities_alive ( from.entities, link ) ) {

					const entity* found = links.find ( patterns_entity_key ( link ) );

					if ( found )
						mapped = *found;

				}

				if ( !entities_alive ( to.entities, held ) )
					held = entity ( );

				if ( !( mapped == held ) )
					return false;

				break;

			}

			case field_kind::TEXT: {

				store_handle x;
				store_handle y;

				stock::bytes_copy ( &x, a, 8 );
				stock::bytes_copy ( &y, b, 8 );

				if ( !stock::equal ( store_text ( from.data, x ), store_text ( to.data, y ) ) )
					return false;

				break;

			}

			case field_kind::BUFFER: {

				store_handle x;
				store_handle y;

				stock::bytes_copy ( &x, a, 8 );
				stock::bytes_copy ( &y, b, 8 );

				int32_t size = store_size ( from.data, x );

				if ( field.keyed ) {

					if ( !patterns_same_map ( from, x, to, y, field, links ) )
						return false;

					break;

				}

				if ( size != store_size ( to.data, y ) )
					return false;

				if ( size > 0 && field_lists ( field ) ? !patterns_same ( from, store_bytes ( from.data, x ), to, store_bytes ( to.data, y ), field_items ( from.types, field, size ), links ) : size > 0 && !stock::bytes_equal ( store_bytes ( from.data, x ), store_bytes ( to.data, y ), size ) )
					return false;

				break;

			}

			default:

				if ( !stock::bytes_equal ( a, b, step ) )
					return false;

				break;

		}

	}

	return true;

}

void world::patterns_links ( const world& from, const world& to, uint64_t pattern, uint64_t instance, stock::table < uint64_t, entity >& out ) {

	stock::list < entity > members;

	out.clear ( );
	patterns_members ( to, pattern, instance, members );

	for ( entity member : members ) {

		pattern_tag tag;

		patterns_tag ( to, member, tag );

		entity source = scenes_find ( from, tag.source );

		if ( source.valid ( ) )
			out.set ( patterns_entity_key ( source ), member );

	}

}

void world::patterns_links_back ( const world& from, const world& to, uint64_t pattern, uint64_t instance, stock::table < uint64_t, entity >& out ) {

	stock::list < entity > members;

	out.clear ( );
	patterns_members ( from, pattern, instance, members );

	for ( entity member : members ) {

		pattern_tag tag;

		patterns_tag ( from, member, tag );

		entity source = scenes_find ( to, tag.source );

		if ( source.valid ( ) )
			out.set ( patterns_entity_key ( member ), source );

	}

}

uint64_t world::patterns_entity_key ( entity one ) {

	return static_cast < uint64_t > ( one.index ) << 32 | one.generation;

}

void world::patterns_dependents ( const pattern_library& library, uint64_t changed, stock::list < uint64_t >& out ) {

	stock::list < stock::list < int32_t > > uses;
	stock::list < int32_t > order;
	stock::list < bool > follows;

	patterns_uses ( library, uses );
	patterns_order ( uses, order );
	follows.fill ( uses.count ( ), false );

	for ( int32_t round = 0; round < uses.count ( ); round++ ) {

		bool found = false;

		for ( int32_t at : order ) {

			for ( int32_t inner : uses [ at ] ) {

				if ( follows [ at ] || !( library.entries [ inner ].key == changed || follows [ inner ] ) )
					continue;

				follows [ at ] = true;
				found = true;

			}

		}

		if ( !found )
			break;

	}

	for ( int32_t at : order )
		if ( follows [ at ] && library.entries [ at ].key != changed && !out.has ( library.entries [ at ].key ) )
			out.push ( library.entries [ at ].key );

}

void world::patterns_uses ( const pattern_library& library, stock::list < stock::list < int32_t > >& out ) {

	stock::table < uint64_t, int32_t > keys;
	stock::table < uint32_t, int32_t > scenes;

	out.clear ( );
	out.resize ( library.entries.count ( ) );

	if ( !library.store )
		return;

	const world& in = *library.store;

	for ( int32_t i = 0; i < library.entries.count ( ); i++ ) {

		keys.set ( library.entries [ i ].key, i );
		scenes.set ( library.entries [ i ].scene, i );

	}

	for ( int32_t index = 0; index < in.entities.slots.count ( ); index++ ) {

		entity one = entities_at ( in.entities, static_cast < uint32_t > ( index ) );
		own_pattern_member member;

		if ( !one.valid ( ) || !cells_read ( in, one, in.types.pattern_member, member ) )
			continue;

		const int32_t* inner = keys.find ( member.pattern );
		const int32_t* outer = scenes.find ( scene_of ( in, one ) );

		if ( inner && outer && !out [ *outer ].has ( *inner ) )
			out [ *outer ].push ( *inner );

	}

}

void world::patterns_order ( const stock::list < stock::list < int32_t > >& uses, stock::list < int32_t >& out ) {

	stock::list < int32_t > next;
	stock::list < int32_t > path;

	out.clear ( );
	next.fill ( uses.count ( ), -1 );

	for ( int32_t i = 0; i < uses.count ( ); i++ ) {

		if ( next [ i ] >= 0 )
			continue;

		path.push ( i );
		next [ i ] = 0;

		while ( !path.empty ( ) ) {

			int32_t at = path.back ( );

			if ( next [ at ] == uses [ at ].count ( ) ) {

				out.push ( at );
				path.pop ( );

				continue;

			}

			int32_t inner = uses [ at ] [ next [ at ]++ ];

			if ( next [ inner ] >= 0 )
				continue;

			next [ inner ] = 0;
			path.push ( inner );

		}

	}

}

bool world::patterns_looped ( const stock::list < stock::list < int32_t > >& uses, int32_t which ) {

	stock::list < int32_t > reached = uses [ which ];

	for ( int32_t i = 0; i < reached.count ( ); i++ ) {

		if ( reached [ i ] == which )
			return true;

		for ( int32_t inner : uses [ reached [ i ] ] )
			if ( !reached.has ( inner ) )
				reached.push ( inner );

	}

	return false;

}

void world::patterns_relink ( world& in, const stock::list < entity >& made ) {

	hierarchy_gather ( in, made );

}