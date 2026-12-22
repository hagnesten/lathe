#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/containers/table/table.h"
#include "stock/strings/text/text.h"
#include "gpu/resources/resources.h"
#include "gpu/device/device.h"
#include "os/threading/threads/threads.h"
#include "stock/threading/atomic/atomic.h"

#define PICTURES_SIDE 128
#define PICTURES_MOST 1024
#define PICTURES_BATCH 64
#define PICTURES_TAKEN_A_FRAME 16
#define PICTURES_FULL_SIDE 8192
#define PICTURES_FILE_MOST 67108864ll

namespace graphics {

	struct picture_load {

		stock::text path;
		int32_t width = 0;
		int32_t height = 0;
		stock::list < uint8_t > pixels;
		bool fine = false;

	};

	struct picture_loader {

		os::thread worker;
		stock::atomic < int32_t > finished;
		stock::list < picture_load > batch;

	};

	struct picture_slot {

		stock::text path;
		gpu::texture texture;
		int32_t width = 0;
		int32_t height = 0;
		stock::list < uint8_t > pixels;
		bool failed = false;
		bool waiting = false;
		int64_t used = 0;
		uint64_t version = 0;
		bool loading = false;

	};

	struct picture_cache {

		stock::list < picture_slot > slots;
		stock::table < stock::text, int32_t > named;
		stock::text named_root;
		int64_t resolved = 0;
		int64_t given_away = 0;
		stock::table < stock::text, int32_t > places;
		stock::list < stock::text > wanted;
		picture_loader* loader = nullptr;
		int64_t clock = 0;
		int64_t shown = 0;
		int64_t shown_before = 0;
		bool background = false;

	};

	typedef bool ( *picture_maker ) ( int32_t side, int32_t& width, int32_t& height, stock::list < uint8_t >& rgba );

	int32_t pictures_find ( picture_cache& cache, gpu::device on, const stock::text& path );

	int32_t pictures_named ( picture_cache& cache, gpu::device on, const stock::text& path, const stock::text& root );

	int32_t pictures_full ( picture_cache& cache, gpu::device on, const stock::text& path, const stock::text& root );

	int32_t pictures_made ( picture_cache& cache, gpu::device on, const stock::text& key, int32_t side, picture_maker maker );

	int32_t pictures_known ( picture_cache& cache, const stock::text& key );

	void pictures_batch ( picture_cache& cache, gpu::device on );

	void pictures_batch_run ( void* given );

	void pictures_batch_take ( picture_cache& cache, gpu::device on );

	int32_t pictures_room ( picture_cache& cache, gpu::device on, const stock::text& key );

	bool pictures_texture ( gpu::device on, picture_slot& slot );

	bool pictures_fill ( gpu::device on, picture_slot& slot, int32_t width, int32_t height, stock::list < uint8_t >&& pixels );

	int32_t pictures_live ( picture_cache& cache, gpu::device on, const stock::text& key, int32_t width, int32_t height, const uint8_t* rgba, uint64_t version );

	int32_t pictures_reload ( picture_cache& cache, gpu::device on, const stock::text& path );

	bool pictures_load ( const stock::text& path, int32_t side, int32_t& width, int32_t& height, stock::list < uint8_t >& rgba );

	bool pictures_upload ( picture_cache& cache, gpu::device on, gpu::commands list );

	void pictures_stop ( picture_cache& cache, gpu::device on );

}