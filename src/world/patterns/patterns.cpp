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

	uint32_t scene = scenes_load ( *library.store, library.set, name, letters, size, why );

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

	for ( int32_t index = 0; index < from.entities.slots.count ( ); index++ ) {

		entity one = entities_at ( from.entities, static_cast < uint32_t > ( index ) );

		if ( one.valid ( ) && scene_of ( from, one ) == entry->scene )
			sources.push ( one );

	}

	stock::sort_stable ( sources, [ & ] ( entity a, entity b ) {

		return scene_key ( from, a ) < scene_key ( from, b );

	} );

	for ( entity source : sources ) {

		entity fresh = scenes_create ( into, set, scene );

		links.set ( patterns_entity_key ( source ), fresh );
		made.push ( fresh );

	}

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
		pattern_tag tag;

		if ( one.valid ( ) && patterns_tag ( in, one, tag ) && tag.pattern == pattern && tag.instance == instance )
			out.push ( one );

	}

}

void world::patterns_instances ( const world& in, uint64_t pattern, stock::list < uint64_t >& out ) {

	out.clear ( );

	for ( int32_t index = 0; index < in.entities.slots.count ( ); index++ ) {

		entity one = entities_at ( in.entities, static_cast < uint32_t > ( index ) );
		pattern_tag tag;

		if ( one.valid ( ) && patterns_tag ( in, one, tag ) && tag.pattern == pattern && !out.has ( tag.instance ) )
			out.push ( tag.instance );

	}

}

world::entity world::patterns_member_for ( const world& in, uint64_t pattern, uint64_t instance, uint64_t source ) {

	for ( int32_t index = 0; index < in.entities.slots.count ( ); index++ ) {

		entity one = entities_at ( in.entities, static_cast < uint32_t > ( index ) );
		pattern_tag tag;

		if ( one.valid ( ) && patterns_tag ( in, one, tag ) && tag.pattern == pattern && tag.instance == instance && tag.source == source )
			return one;

	}

	return entity ( );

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

	const world& from = *library.store;
	stock::list < uint64_t > instances;
	int32_t marked = 0;

	patterns_instances ( in, pattern, instances );

	for ( uint64_t instance : instances ) {

		stock::table < uint64_t, entity > links;
		stock::list < entity > members;

		patterns_links ( from, in, pattern, instance, links );
		patterns_members ( in, pattern, instance, members );

		for ( entity member : members ) {

			pattern_tag tag;

			patterns_tag ( in, member, tag );

			entity source = scenes_find ( from, tag.source );
			int32_t before = tag.overrides.size ( );

			if ( !source.valid ( ) )
				continue;

			for ( int32_t type = 0; type < from.types.types.count ( ); type++ ) {

				if ( !patterns_copied ( type, from ) )
					continue;

				const type_record& record = from.types.types [ type ];
				bool in_source = world_has ( from, source, type );
				bool in_member = world_has ( in, member, type );

				if ( in_source != in_member ) {

					patterns_mark ( tag, record.name.get ( ) );

					continue;

				}

				if ( !in_source || patterns_overridden ( tag, record.name.get ( ) ) )
					continue;

				const uint8_t* a = world_read ( from, source, type );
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

void world::patterns_sync ( world& in, scene_set& set, const pattern_library& library, uint64_t pattern ) {

	const pattern_entry* entry = patterns_entry_key ( library, pattern );

	if ( !entry || !library.store )
		return;

	const world& from = *library.store;
	stock::list < entity > sources;
	stock::list < uint64_t > instances;

	for ( int32_t index = 0; index < from.entities.slots.count ( ); index++ ) {

		entity one = entities_at ( from.entities, static_cast < uint32_t > ( index ) );

		if ( one.valid ( ) && scene_of ( from, one ) == entry->scene )
			sources.push ( one );

	}

	stock::sort_stable ( sources, [ & ] ( entity a, entity b ) {

		return scene_key ( from, a ) < scene_key ( from, b );

	} );

	patterns_instances ( in, pattern, instances );

	for ( uint64_t instance : instances ) {

		stock::list < entity > members;
		stock::list < entity > made;
		entity root = scenes_find ( in, instance );
		uint32_t scene = root.valid ( ) ? scene_of ( in, root ) : SCENE_NONE;

		patterns_members ( in, pattern, instance, members );

		for ( entity member : members ) {

			pattern_tag tag;

			patterns_tag ( in, member, tag );

			if ( scenes_find ( from, tag.source ).valid ( ) )
				continue;

			if ( hierarchy_parent ( in, member ).valid ( ) )
				hierarchy_unlist ( in, hierarchy_parent ( in, member ), member );

			world_destroy ( in, member );

		}

		for ( entity source : sources ) {

			uint64_t id = scene_key ( from, source );

			if ( patterns_member_for ( in, pattern, instance, id ).valid ( ) )
				continue;

			entity fresh = scenes_create ( in, set, scene );
			pattern_tag tag;

			tag.pattern = pattern;
			tag.source = id;
			tag.instance = instance;
			patterns_tag_set ( in, fresh, tag );
			made.push ( fresh );

		}

		stock::table < uint64_t, entity > links;

		patterns_links ( from, in, pattern, instance, links );

		for ( entity source : sources ) {

			entity member = patterns_member_for ( in, pattern, instance, scene_key ( from, source ) );
			pattern_tag tag;

			if ( !member.valid ( ) || !patterns_tag ( in, member, tag ) )
				continue;

			for ( int32_t type = 0; type < from.types.types.count ( ); type++ ) {

				if ( !patterns_copied ( type, from ) )
					continue;

				const type_record& record = from.types.types [ type ];
				bool in_source = world_has ( from, source, type );
				bool in_member = world_has ( in, member, type );

				if ( patterns_overridden ( tag, record.name.get ( ) ) )
					continue;

				if ( !in_source ) {

					if ( in_member )
						world_remove ( in, member, type );

					continue;

				}

				if ( !in_member )
					world_add ( in, member, type );

				if ( type == in.types.parent && hierarchy_parent ( in, member ).valid ( ) )
					hierarchy_unlist ( in, hierarchy_parent ( in, member ), member );

				for ( const field_record& field : record.fields ) {

					stock::writer path;

					path.add ( record.name ).letter ( '.' ).add ( field.name );

					if ( patterns_overridden ( tag, path.get ( ) ) )
						continue;

					type_record single;

					single.fields.push ( field );

					const uint8_t* a = world_read ( from, source, type );
					uint8_t* b = world_write ( in, member, type );

					if ( a && b )
						patterns_copy ( from, a, in, b, single, links );

				}

			}

		}

		stock::list < entity > everyone;

		patterns_members ( in, pattern, instance, everyone );
		patterns_relink ( in, everyone );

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

	uint32_t scene = scenes_load ( *library.store, library.set, name, letters, size, why );

	if ( scene == SCENE_NONE ) {

		stock::text ignored;

		entry->scene = scenes_load ( *library.store, library.set, name, before.out.get ( ), before.out.size ( ), ignored );

		return false;

	}

	entry->scene = scene;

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
	entity source = scenes_find ( from, tag.source );
	stock::table < uint64_t, entity > links;
	stock::text only_type;
	stock::text only_field;

	if ( !source.valid ( ) )
		return false;

	if ( path ) {

		stock::text whole ( path );
		int32_t dot = whole.find ( "." );

		only_type = dot >= 0 ? whole.part ( 0, dot ) : whole;
		only_field = dot >= 0 ? whole.part ( dot + 1, whole.size ( ) - dot - 1 ) : stock::text ( );

	}

	patterns_links ( from, in, tag.pattern, tag.instance, links );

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

	stock::list < entity > everyone;

	patterns_members ( in, tag.pattern, tag.instance, everyone );
	patterns_relink ( in, everyone );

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
	stock::list < entity > members;

	patterns_members ( in, key, tag.instance, members );

	for ( entity member : members ) {

		pattern_tag own;

		patterns_tag ( in, member, own );

		if ( scenes_find ( to, own.source ).valid ( ) )
			continue;

		entity fresh = scenes_create ( to, library.set, scene );

		own.source = scene_key ( to, fresh );
		patterns_tag_set ( in, member, own );

	}

	for ( int32_t index = 0; index < to.entities.slots.count ( ); index++ ) {

		entity source = entities_at ( to.entities, static_cast < uint32_t > ( index ) );

		if ( !source.valid ( ) || scene_of ( to, source ) != scene )
			continue;

		if ( !patterns_member_for ( in, key, tag.instance, scene_key ( to, source ) ).valid ( ) )
			world_destroy ( to, source );

	}

	stock::table < uint64_t, entity > back;
	stock::list < entity > changed;

	patterns_links_back ( in, to, key, tag.instance, back );

	for ( entity member : members ) {

		pattern_tag own;

		patterns_tag ( in, member, own );

		entity source = scenes_find ( to, own.source );

		if ( !source.valid ( ) || nesting_crowned ( to, source, name ) )
			continue;

		changed.push ( source );

		for ( int32_t type = 0; type < in.types.types.count ( ); type++ ) {

			if ( !patterns_copied ( type, in ) )
				continue;

			bool in_member = world_has ( in, member, type );
			bool in_source = world_has ( to, source, type );

			if ( !in_member ) {

				if ( in_source )
					world_remove ( to, source, type );

				continue;

			}

			if ( type == to.types.parent && hierarchy_parent ( to, source ).valid ( ) )
				hierarchy_unlist ( to, hierarchy_parent ( to, source ), source );

			uint8_t* target = in_source ? world_write ( to, source, type ) : world_add ( to, source, type );
			const uint8_t* from = world_read ( in, member, type );

			if ( target && from )
				patterns_copy ( in, from, to, target, in.types.types [ type ], back );

		}

		own.overrides = stock::text ( );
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

	if ( !library.store )
		return;

	const world& in = *library.store;

	for ( int32_t index = 0; index < in.entities.slots.count ( ); index++ ) {

		entity one = entities_at ( in.entities, static_cast < uint32_t > ( index ) );
		pattern_tag tag;

		if ( !one.valid ( ) || !patterns_tag ( in, one, tag ) || tag.pattern != changed )
			continue;

		uint32_t scene = scene_of ( in, one );

		for ( const pattern_entry& entry : library.entries ) {

			if ( entry.scene != scene || out.has ( entry.key ) )
				continue;

			out.push ( entry.key );
			patterns_dependents ( library, entry.key, out );

		}

	}

}

void world::patterns_relink ( world& in, const stock::list < entity >& made ) {

	for ( entity child : made ) {

		if ( !entities_alive ( in.entities, child ) || !world_has ( in, child, in.types.parent ) )
			continue;

		entity parent = hierarchy_parent ( in, child );
		int32_t order = hierarchy_order ( in, child );

		if ( !parent.valid ( ) )
			continue;

		hierarchy_unlist ( in, parent, child );
		hierarchy_list ( in, parent, child, order );

	}

}