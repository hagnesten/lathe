#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "world/world/world.h"

#define QUERY_TERMS_MOST 16
#define QUERY_LOOK_NONE -1

namespace world {

	enum class query_access : uint8_t {

		READ,
		WRITE,
		WITH,
		WITHOUT,
		CHANGED

	};

	struct query_term {

		int32_t type = TYPES_NONE;
		query_access access = query_access::READ;

	};

	struct query {

		stock::list < query_term > terms;
		stock::list < int32_t > tables;
		int32_t tables_seen = 0;
		uint64_t edition = 0;
		uint64_t last_run = 0;
		int32_t look = QUERY_LOOK_NONE;
		bool resting = false;

	};

	struct query_chunk {

		int32_t table_index = -1;
		int32_t chunk = -1;
		int32_t first = 0;
		int32_t count = 0;
		entity* ids = nullptr;
		uint8_t* arrays [ QUERY_TERMS_MOST ] = { };

	};

	struct query_walk {

		int32_t table_at = 0;
		int32_t chunk_at = 0;

	};

	bool query_add ( query& into, int32_t type, query_access access );

	void query_keep ( world& in, query& of, uint64_t key );

	bool query_matches ( const world& in, const table& rows, const query& of );

	void query_update ( const world& in, query& of );

	bool query_fresh ( const world& in, const query& of, const table& rows, const table_chunk& place );

	void query_fill ( world& in, const query& of, int32_t index, int32_t chunk, query_chunk& out );

	void query_cut ( const world& in, const query& of, query_chunk& block, int32_t first, int32_t count );

	bool query_next ( world& in, query& of, query_walk& walk, query_chunk& out );

	int32_t query_find ( world& in, const query& of, entity which, query_chunk& out );

	bool query_each ( world& in, int32_t type, query_walk& walk, query_chunk& out );

	void query_finish ( world& in, query& of );

	int32_t query_count ( world& in, query& of );

}