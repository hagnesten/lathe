#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/codecs/sha/sha.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "stock/threading/atomic/atomic.h"
#include "content/fetching/web/web.h"
#include "os/files/files/files.h"
#include "os/threading/threads/threads.h"

#define DOWNLOADS_SUM 32
#define DOWNLOADS_ENDING ".coming"
#define DOWNLOADS_TRIES 6
#define DOWNLOADS_REST 500000000ll
#define DOWNLOADS_REST_MOST 30000000000ll
#define DOWNLOADS_LOOK 50000000ll

namespace content {

	enum class download_stage : int32_t {

		WAITING,
		COMING,
		READY,
		FAILED,
		STOPPED

	};

	struct wanted_file {

		stock::text address;
		stock::text path;
		int64_t size = 0;
		uint8_t sum [ DOWNLOADS_SUM ] = { };

	};

	struct download {

		wanted_file wanted;
		int64_t rest = DOWNLOADS_REST;
		stock::atomic < int32_t > stage;
		stock::atomic < int64_t > got;
		stock::atomic < int32_t > stop;
		stock::text why;
		os::thread thread;
		os::file file;
		stock::sha256 sum;

		download ( ) = default;
		download ( const download& ) = delete;
		download& operator = ( const download& ) = delete;
		~download ( );

	};

	bool download_begin ( download& of, const wanted_file& wanted );

	void download_end ( download& of );

	void download_work ( void* given );

	bool download_run ( download& of );

	bool download_resume ( download& of );

	bool download_start ( void* given, int64_t from, int64_t size );

	bool download_take ( void* given, const uint8_t* bytes, int32_t size );

	bool download_finish ( download& of );

	bool download_rest ( download& of, int64_t nanoseconds );

	bool download_sum ( const stock::text& path, uint8_t* out, int64_t& size );

	stock::text download_sum_text ( const uint8_t* sum );

	bool download_sum_read ( const stock::text& from, uint8_t* out );

}