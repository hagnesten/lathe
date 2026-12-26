#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/containers/table/table.h"
#include "stock/threading/atomic/atomic.h"
#include "world/types/types.h"
#include "world/entities/entities.h"
#include "world/tables/tables.h"
#include "world/store/store.h"
#include "world/stamps/stamps.h"
#include "world/leftovers/leftovers.h"

#define WORLD_TYPES_MOST 256

namespace world {

	typedef void* ( *companion_make ) ( );

	typedef void ( *companion_release ) ( void* state );

	struct world_companion {

		void* state = nullptr;
		companion_release release = nullptr;

	};

	struct world_resource {

		int32_t type = TYPES_NONE;
		stock::list < uint8_t > bytes;
		uint64_t written = 0;

	};

	struct event_wait {

		int64_t due = 0;
		entity who;

	};

	struct event_queue {

		int32_t type = TYPES_NONE;
		int32_t size = 0;
		bool told = false;
		bool waits = false;
		stock::list < uint8_t > next;
		stock::list < uint8_t > now;
		stock::list < event_wait > due;
		stock::list < uint8_t > later;

	};

	struct look {

		uint64_t key = 0;
		uint64_t tick = 0;

	};

	struct smoothing;

	struct roster;

	struct world;

	typedef bool ( *entity_shown ) ( const void* given, const world& in, entity one );

	struct pattern_library;

	struct pattern_file {

		stock::text name;
		stock::text letters;
		stock::text problem;

	};

	struct scene_ready {

		uint64_t name = 0;
		pattern_library* library = nullptr;

	};

	struct world {

		type_registry types;
		entity_table entities;
		stock::list < table > tables;
		stock::table < uint64_t, int32_t > signatures;
		stock::list < world_resource > resources;
		stock::table < int32_t, int32_t > resource_index;
		stock::list < event_queue > events;
		stock::table < int32_t, int32_t > event_index;
		bool telling = false;
		store data;
		stock::list < look > looks;
		uint64_t tick = 1;
		uint64_t edition = 0;
		world_stamps stamps;
		stock::list < world_companion > companions;
		const smoothing* smooth = nullptr;
		const smoothing* last = nullptr;
		entity_shown shown = nullptr;
		const void* shown_given = nullptr;
		int32_t quality_shown = -1;
		stock::table < stock::text, stock::text > asset_ids;
		stock::table < uint64_t, stock::text > asset_paths;
		stock::list < roster* > rosters;
		stock::list < int32_t > roster_places;
		stock::list < pattern_file > pattern_files;
		pattern_library* patterns = nullptr;
		stock::list < pattern_file > scene_files;
		stock::text scene_problem;
		stock::list < scene_ready > scenes_ready;
		stock::list < uint64_t > scenes_missed;
		leftover_store leftovers;

		world ( ) = default;

		world ( const world& ) = delete;

		world& operator = ( const world& ) = delete;

		~world ( );

	};

	extern stock::atomic < uint64_t > world_editions;

	void world_start ( world& into );

	void world_replaced ( world& into );

	void world_looks_take ( world& into, const stock::list < look >& from );

	void world_release ( world& of );

	int32_t world_table_for ( world& into, const int32_t* types, int32_t count );

	void world_tables_cut ( world& of, int32_t count );

	entity world_create ( world& into );

	entity world_create_with ( world& into, const int32_t* types, int32_t count );

	bool world_destroy ( world& from, entity which );

	bool world_move ( world& in, entity which, int32_t table_index );

	uint8_t* world_add ( world& in, entity which, int32_t type );

	bool world_remove ( world& in, entity which, int32_t type );

	bool world_has ( const world& in, entity which, int32_t type );

	bool world_rests ( const world& in, const table& rows );

	const uint8_t* world_read ( const world& in, entity which, int32_t type );

	uint8_t* world_write ( world& in, entity which, int32_t type );

	int32_t world_count ( const world& in );

	void world_release_handles ( world& in, int32_t type, uint8_t* cell );

	void world_release_field ( world& in, const field_record& field, uint8_t* cell );

	bool world_shown ( const world& in, entity one );

	void world_touch_chunk ( world& in, table& rows, int32_t chunk );

	void* world_companion_of ( world& in, companion_make make, companion_release release );

}