#pragma once

#include "stock/containers/list/list.h"
#include "stock/containers/table/table.h"
#include "stock/essentials/integers/integers.h"
#include "stock/strings/text/text.h"
#include "stock/threading/atomic/atomic.h"
#include "world/world/world.h"

namespace world {

	struct roster {

		stock::atomic < int32_t > holders;
		stock::text type;
		stock::text path;
		uint64_t layout = 0;
		void* block = nullptr;
		uint8_t* first = nullptr;
		int32_t size = 0;
		int32_t count = 0;
		stock::list < stock::text > keys;
		stock::table < stock::text, int32_t > places;
		stock::list < char > letters;

		roster ( ) = default;

		roster ( const roster& ) = delete;

		roster& operator = ( const roster& ) = delete;

		~roster ( );

	};

	bool rosters_make ( const type_record& record, int32_t count, roster& out );

	void rosters_put ( world& into, roster* one );

	void rosters_link ( world& into, int32_t type );

	void rosters_drop ( world& of );

	void rosters_share ( const world& from, world& into );

	const roster* rosters_at ( const world& in, int32_t type );

	int32_t rosters_find ( const roster& of, const char* key );

	int32_t rosters_held ( const roster& of, const stock::text& path );

}