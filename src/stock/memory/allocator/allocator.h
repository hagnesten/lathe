#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/essentials/basics/basics.h"
#include "stock/threading/atomic/atomic.h"

#define MEMORY_SLOT_COUNT 40
#define MEMORY_SLOT_MOST 32768
#define MEMORY_HEADER_SIZE 16
#define MEMORY_CHUNK_SIZE 1048576
#define MEMORY_LARGE_STEP 65536
#define MEMORY_LARGE_SLOT 0xFFFFFFFFu
#define MEMORY_CACHE_BYTES 65536
#define MEMORY_CACHE_MOST 64
#define MEMORY_CACHE_LEAST 4
#define MEMORY_COUNT_FLUSH 65536

namespace os {

	struct thread_block;

}

namespace stock {

	enum class memory_tag : int32_t {

		GENERAL,
		LIST,
		TEXT,
		MAP,
		ARENA,
		POOL,
		FILES,
		JOBS,
		TESTS,
		DATA,
		MATH,
		WINDOW,
		INPUT,
		SOUND,
		NET,
		GPU,
		SHADE,
		WORLD,
		CODE,
		RENDER,
		ASSETS,
		EDITOR,
		PROFILER,
		COUNT

	};

	struct memory_use {

		int64_t bytes = 0;
		int64_t blocks = 0;
		int64_t most_bytes = 0;

	};

	struct memory_header {

		uint32_t slot;
		uint32_t tag;
		int64_t size;

	};

	struct memory_open {

		memory_open* next;
		memory_open* next_batch;

	};

	struct memory_cache {

		memory_open* open [ MEMORY_SLOT_COUNT ] = { };
		int32_t held [ MEMORY_SLOT_COUNT ] = { };
		int64_t taken = 0;
		memory_cache* next_cache = nullptr;
		memory_cache* previous_cache = nullptr;
		int64_t made = 0;
		atomic < int64_t > bytes [ static_cast < int32_t > ( memory_tag::COUNT ) ];
		atomic < int64_t > blocks [ static_cast < int32_t > ( memory_tag::COUNT ) ];

	};

	struct memory_state {

		spin slot_locks [ MEMORY_SLOT_COUNT ];
		memory_open* open [ MEMORY_SLOT_COUNT ] = { };
		spin fresh_lock;
		uint8_t* fresh = nullptr;
		int64_t fresh_left = 0;
		atomic < int32_t > hooked;
		atomic < int32_t > caches;
		spin cache_lock;
		memory_cache* cache_first = nullptr;
		atomic < int64_t > bytes [ static_cast < int32_t > ( memory_tag::COUNT ) ];
		atomic < int64_t > blocks [ static_cast < int32_t > ( memory_tag::COUNT ) ];
		atomic < int64_t > most [ static_cast < int32_t > ( memory_tag::COUNT ) ];

	};

	extern memory_state memory_now;

	int32_t memory_slot_for ( int64_t total );

	int64_t memory_slot_size ( int32_t slot );

	void memory_count ( memory_tag tag, int64_t bytes, int64_t blocks );

	void memory_count_in ( memory_cache* cache, memory_tag tag, int64_t bytes, int64_t blocks );

	void memory_count_shared ( int32_t tag, int64_t bytes, int64_t blocks );

	int64_t memory_pending_bytes ( int32_t tag );

	int64_t memory_pending_blocks ( int32_t tag );

	int32_t memory_cache_limit ( int32_t slot );

	memory_cache* memory_cache_here ( );

	void memory_cache_end ( os::thread_block& block );

	int32_t memory_cache_held ( int32_t slot );

	int64_t memory_cache_taken ( );

	int32_t memory_caches ( );

	int64_t memory_shared_blocks ( int32_t slot );

	memory_open* memory_batch_take ( int32_t slot, int32_t wanted );

	void memory_batch_give ( int32_t slot, memory_open* first );

	memory_open* memory_fresh_take ( int32_t slot, int32_t wanted );

	memory_open* memory_block_take ( int32_t slot );

	void memory_block_give ( int32_t slot, memory_open* block );

	void* allocate ( int64_t size, memory_tag tag = memory_tag::GENERAL );

	void* allocate_zeroed ( int64_t size, memory_tag tag = memory_tag::GENERAL );

	void* reallocate ( void* block, int64_t size, memory_tag tag = memory_tag::GENERAL );

	void release ( void* block );

	int64_t block_room ( const void* block );

	memory_use memory_used ( memory_tag tag );

	int64_t memory_blocks ( );

	int64_t memory_bytes ( );

	int64_t memory_made_here ( );

	const char* memory_tag_name ( memory_tag tag );

	template < typename type >
	type* create ( memory_tag tag = memory_tag::GENERAL ) {

		return construct < type > ( allocate ( sizeof ( type ), tag ) );

	}

	template < typename type >
	void destroy ( type* at ) {

		if ( !at )
			return;

		destruct ( at );
		release ( at );

	}

}