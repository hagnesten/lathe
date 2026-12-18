#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/containers/table/table.h"
#include "world/types/types.h"
#include "world/entities/entities.h"
#include "world/tables/tables.h"

#define WORLD_TYPES_MOST 256

namespace world {

	struct world {

		type_registry types;
		entity_table entities;
		stock::list < table > tables;
		stock::table < uint64_t, int32_t > signatures;
		uint64_t tick = 1;

		world ( ) = default;

		world ( const world& ) = delete;

		world& operator = ( const world& ) = delete;

		~world ( );

	};

	void world_start ( world& into );

	void world_release ( world& of );

	int32_t world_table_for ( world& into, const int32_t* types, int32_t count );

	entity world_create ( world& into );

	entity world_create_with ( world& into, const int32_t* types, int32_t count );

	bool world_destroy ( world& from, entity which );

	bool world_move ( world& in, entity which, int32_t table_index );

	uint8_t* world_add ( world& in, entity which, int32_t type );

	bool world_remove ( world& in, entity which, int32_t type );

	bool world_has ( const world& in, entity which, int32_t type );

	const uint8_t* world_read ( const world& in, entity which, int32_t type );

	uint8_t* world_write ( world& in, entity which, int32_t type );

	int32_t world_count ( const world& in );

}