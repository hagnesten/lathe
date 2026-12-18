#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/essentials/basics/basics.h"
#include "stock/memory/allocator/allocator.h"

#define ARENA_BLOCK_BYTES 65536
#define ARENA_HEAD_BYTES 32

namespace stock {

	struct arena_block {

		arena_block* previous = nullptr;
		int64_t size = 0;
		int64_t used = 0;
		int64_t spare = 0;

	};

	struct arena_mark {

		arena_block* block = nullptr;
		int64_t used = 0;

	};

	struct arena {

		arena_block* top = nullptr;
		int64_t block_bytes = ARENA_BLOCK_BYTES;
		memory_tag tag = memory_tag::GENERAL;

		arena ( ) = default;

		arena ( const arena& ) = delete;

		arena& operator = ( const arena& ) = delete;

		~arena ( );

	};

	void* arena_take ( arena& from, int64_t size, int64_t align = 16 );

	arena_mark arena_save ( const arena& from );

	void arena_rewind ( arena& from, arena_mark mark );

	void arena_reset ( arena& from );

	void arena_release ( arena& from );

	int64_t arena_used ( const arena& from );

	int32_t arena_blocks ( const arena& from );

	template < typename type, typename... parts >
	type* arena_make ( arena& from, parts&&... given ) {

		static_assert ( __is_trivially_destructible ( type ), "arenas never run destructors" );

		void* at = arena_take ( from, sizeof ( type ), alignof ( type ) );

		return at ? construct < type > ( at, forward < parts > ( given )... ) : nullptr;

	}

	template < typename type >
	type* arena_array ( arena& from, int32_t count ) {

		static_assert ( __is_trivially_copyable ( type ), "arena arrays hold plain data" );

		return count > 0 ? static_cast < type* > ( arena_take ( from, static_cast < int64_t > ( count ) * sizeof ( type ), alignof ( type ) ) ) : nullptr;

	}

}