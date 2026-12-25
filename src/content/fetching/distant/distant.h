#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "stock/threading/atomic/atomic.h"
#include "content/fetching/web/web.h"
#include "os/files/files/files.h"
#include "os/threading/events/events.h"
#include "os/threading/locks/locks.h"
#include "os/threading/threads/threads.h"

#define DISTANT_BLOCK 262144
#define DISTANT_BLOCKS_MOST 256
#define DISTANT_AHEAD 32
#define DISTANT_NEAR 4
#define DISTANT_TELLING 65536
#define DISTANT_TRIES 4
#define DISTANT_REST 250000000ll
#define DISTANT_LOOK 20000000ll
#define DISTANT_PATIENCE 30000000000ll
#define DISTANT_IDLE 10000000000ll

namespace content {

	struct distant_block {

		int64_t which = -1;
		int64_t used = 0;
		stock::list < uint8_t > bytes;

	};

	struct distant_file {

		stock::text address;
		os::lock lock;
		os::signal arrived;
		os::auto_event wake;
		os::thread thread;
		stock::atomic < int32_t > stop;
		stock::atomic < int32_t > finished;
		stock::list < distant_block > blocks;
		distant_block coming;
		int64_t size = -1;
		int64_t wanted = 0;
		int64_t at = 0;
		int64_t asked = 0;
		bool ranges = true;
		int64_t uses = 0;
		int32_t holders = 0;
		int32_t tries = 0;
		int64_t left = 0;
		int64_t came = 0;
		int64_t spent = 0;
		int64_t beat = 0;
		bool unsized = false;
		bool failed = false;
		stock::text why;

		distant_file ( ) = default;

		distant_file ( const distant_file& ) = delete;

		distant_file& operator = ( const distant_file& ) = delete;

	};

	struct distant_hold {

		distant_file* of = nullptr;
		const stock::atomic < int32_t >* stop = nullptr;
		stock::atomic < int32_t > leaving;

	};

	struct distant_files {

		os::lock lock;
		stock::list < distant_file* >* list = nullptr;

	};

	extern distant_files distant_now;

	distant_hold* distant_open ( const stock::text& address, const stock::atomic < int32_t >* stop, int64_t& size, stock::text& why );

	distant_hold* distant_begin ( const stock::text& address, const stock::atomic < int32_t >* stop, stock::text& why );

	bool distant_wait ( distant_hold& of, int64_t& size, stock::text& why );

	double distant_speed ( distant_hold& of );

	os::file_error distant_read ( void* given, int64_t offset, void* into, int64_t size, int64_t& got );

	void distant_leave ( distant_hold& of );

	void distant_drop ( void* given );

	void distant_sweep ( int64_t now );

	void distant_clear ( );

	void distant_end ( distant_file* of );

	void distant_run ( void* given );

	bool distant_start ( void* given, int64_t from, int64_t size );

	bool distant_take ( void* given, const uint8_t* bytes, int32_t size );

	bool distant_pour ( distant_file& of, const uint8_t* bytes, int32_t size );

	void distant_whole ( distant_file& of );

	bool distant_far ( const distant_file& of );

	bool distant_keep ( distant_file& of );

	int64_t distant_next ( const distant_file& of );

	distant_block* distant_find ( distant_file& of, int64_t which );

}