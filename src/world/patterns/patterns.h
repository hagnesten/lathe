#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/containers/table/table.h"
#include "stock/strings/text/text.h"
#include "world/world/world.h"
#include "world/scenes/scenes.h"

#define PATTERNS_GONE "gone."
#define PATTERNS_NONE -1
#define PATTERNS_EXTENSION ".pattern"

namespace world {

	struct pattern_part {

		entity source;
		stock::list < int32_t > types;

	};

	struct pattern_entry {

		stock::text name;
		uint64_t key = 0;
		uint32_t scene = 0;
		stock::list < pattern_part > parts;
		int32_t root = 0;

	};

	struct pattern_library {

		world* store = nullptr;
		scene_set set;
		stock::list < pattern_entry > entries;

		pattern_library ( ) = default;

		pattern_library ( const pattern_library& ) = delete;

		pattern_library& operator = ( const pattern_library& ) = delete;

		~pattern_library ( );

	};

	struct pattern_tag {

		uint64_t pattern = 0;
		uint64_t source = 0;
		uint64_t instance = 0;
		stock::text overrides;

	};

	struct pattern_sources {

		stock::list < entity > order;
		stock::table < uint64_t, entity > places;
		stock::list < int32_t > types;
		bool nested = false;

	};

	struct pattern_ids {

		stock::group < uint64_t > known;
		uint32_t among = 0;
		bool ready = false;

	};

	struct pattern_copy {

		uint64_t instance = 0;
		uint32_t scene = 0;
		entity root;
		stock::list < entity > members;
		stock::list < uint64_t > sources;
		stock::table < uint64_t, entity > places;

	};

	void patterns_start ( pattern_library& library, const world& like, uint64_t seed );

	void patterns_stop ( pattern_library& library );

	bool patterns_add ( pattern_library& library, const char* name, const char* letters, int32_t size, stock::text& why );

	bool patterns_save ( const pattern_library& library, const char* name, stock::lines_writer& out );

	const pattern_entry* patterns_entry ( const pattern_library& library, const char* name );

	const pattern_entry* patterns_entry_key ( const pattern_library& library, uint64_t key );

	entity patterns_root ( const pattern_library& library, const pattern_entry& entry );

	entity patterns_place ( world& into, scene_set& set, uint32_t scene, const pattern_library& library, const char* name, stock::text& why );

	void patterns_file ( stock::list < pattern_file >& files, const stock::text& name, const stock::text& letters );

	void patterns_offer ( world& into, const stock::text& name, const stock::text& letters );

	void patterns_share ( const world& from, world& into );

	void patterns_build ( world& in );

	void patterns_gather ( pattern_library& library );

	const pattern_entry* patterns_ready ( const world& in, const char* name );

	entity patterns_spawn ( world& into, uint64_t key );

	bool patterns_tag ( const world& in, entity one, pattern_tag& out );

	void patterns_tag_set ( world& in, entity one, const pattern_tag& tag );

	void patterns_members ( const world& in, uint64_t pattern, uint64_t instance, stock::list < entity >& out );

	void patterns_instances ( const world& in, uint64_t pattern, stock::list < uint64_t >& out );

	entity patterns_member_for ( const world& in, uint64_t pattern, uint64_t instance, uint64_t source );

	void patterns_scene ( const world& in, uint32_t scene, stock::list < entity >& out );

	void patterns_sources ( const world& from, const pattern_entry& entry, pattern_sources& out );

	void patterns_copies ( const world& in, uint64_t pattern, stock::list < pattern_copy >& out );

	void patterns_pairs ( const pattern_sources& sources, const pattern_copy& copy, bool back, stock::table < uint64_t, entity >& out );

	bool patterns_partly ( const pattern_tag& tag, const stock::text& type );

	bool patterns_overridden ( const pattern_tag& tag, const char* path );

	void patterns_mark ( pattern_tag& tag, const char* path );

	bool patterns_unmark ( pattern_tag& tag, const char* path );

	int32_t patterns_detect ( world& in, const pattern_library& library, uint64_t pattern );

	void patterns_sync ( world& in, scene_set& set, const pattern_library& library, uint64_t pattern );

	void patterns_fill ( world& in, uint32_t among, const world& from, const stock::list < entity >& missing, const pattern_copy& copy, pattern_ids& ids, stock::list < entity >& out );

	void patterns_sync_copy ( world& in, const world& from, uint64_t pattern, const pattern_sources& sources, pattern_copy& copy, pattern_ids& ids );

	stock::text patterns_gone ( uint64_t source );

	bool patterns_dropped ( const world& from, entity source, const pattern_tag& crown );

	void patterns_tidy ( world& in, const pattern_sources& sources, const pattern_copy& copy, pattern_tag& crown );

	void patterns_sync_type ( world& in, entity member, const pattern_tag& tag, const world& from, entity source, int32_t type, const stock::table < uint64_t, entity >& links );

	bool patterns_update ( world& in, scene_set& set, pattern_library& library, const char* name, const char* letters, int32_t size, stock::text& why );

	bool patterns_revert ( world& in, const pattern_library& library, entity one, const char* path );

	bool patterns_apply ( world& in, scene_set& set, pattern_library& library, entity one, stock::text& why );

	entity patterns_nest ( pattern_library& library, const char* outer, const char* inner, stock::text& why );

	bool patterns_variant ( pattern_library& library, const char* base, const char* name, stock::text& why );

	bool patterns_copied ( int32_t type, const world& in );

	void patterns_copy ( const world& from, const uint8_t* source, world& to, uint8_t* target, const type_record& record, const stock::table < uint64_t, entity >& links );

	bool patterns_same_map ( const world& from, store_handle source, const world& to, store_handle target, const field_record& field, const stock::table < uint64_t, entity >& links );

	bool patterns_same ( const world& from, const uint8_t* source, const world& to, const uint8_t* target, const field_record& field, const stock::table < uint64_t, entity >& links );

	void patterns_links ( const world& from, const world& to, uint64_t pattern, uint64_t instance, stock::table < uint64_t, entity >& out );

	void patterns_links_back ( const world& from, const world& to, uint64_t pattern, uint64_t instance, stock::table < uint64_t, entity >& out );

	uint64_t patterns_entity_key ( entity one );

	void patterns_dependents ( const pattern_library& library, uint64_t changed, stock::list < uint64_t >& out );

	void patterns_uses ( const pattern_library& library, stock::list < stock::list < int32_t > >& out );

	void patterns_order ( const stock::list < stock::list < int32_t > >& uses, stock::list < int32_t >& out );

	bool patterns_looped ( const stock::list < stock::list < int32_t > >& uses, int32_t which );

	void patterns_relink ( world& in, const stock::list < entity >& made );

}