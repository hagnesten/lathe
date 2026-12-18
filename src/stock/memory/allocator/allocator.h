#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/threading/atomic/atomic.h"

#define MEMORY_SLOT_COUNT 40
#define MEMORY_SLOT_MOST 32768
#define MEMORY_HEADER_SIZE 16
#define MEMORY_CHUNK_SIZE 1048576
#define MEMORY_LARGE_STEP 65536
#define MEMORY_LARGE_SLOT 0xFFFFFFFFu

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

	};

	struct memory_state {

		spin slot_locks [ MEMORY_SLOT_COUNT ];
		memory_open* open [ MEMORY_SLOT_COUNT ] = { };
		spin fresh_lock;
		uint8_t* fresh = nullptr;
		int64_t fresh_left = 0;
		atomic < int64_t > bytes [ static_cast < int32_t > ( memory_tag::COUNT ) ];
		atomic < int64_t > blocks [ static_cast < int32_t > ( memory_tag::COUNT ) ];
		atomic < int64_t > most [ static_cast < int32_t > ( memory_tag::COUNT ) ];

	};

	extern memory_state memory_now;

	int32_t memory_slot_for ( int64_t total );

	int64_t memory_slot_size ( int32_t slot );

	void memory_count ( memory_tag tag, int64_t bytes, int64_t blocks );

	void* allocate ( int64_t size, memory_tag tag = memory_tag::GENERAL );

	void* allocate_zeroed ( int64_t size, memory_tag tag = memory_tag::GENERAL );

	void* reallocate ( void* block, int64_t size, memory_tag tag = memory_tag::GENERAL );

	void release ( void* block );

	int64_t block_room ( const void* block );

	memory_use memory_used ( memory_tag tag );

	int64_t memory_blocks ( );

	int64_t memory_bytes ( );

	const char* memory_tag_name ( memory_tag tag );

}