#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/containers/table/table.h"
#include "stock/strings/text/text.h"
#include "gpu/resources/resources.h"
#include "gpu/device/device.h"

#define PICTURES_SIDE 128
#define PICTURES_MOST 256
#define PICTURES_FULL_SIDE 8192
#define PICTURES_FILE_MOST 67108864ll

namespace graphics {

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

	};

	struct picture_cache {

		stock::list < picture_slot > slots;
		stock::table < stock::text, int32_t > named;
		stock::text named_root;
		int64_t resolved = 0;
		int64_t clock = 0;

	};

	typedef bool ( *picture_maker ) ( int32_t side, int32_t& width, int32_t& height, stock::list < uint8_t >& rgba );

	int32_t pictures_find ( picture_cache& cache, gpu::device on, const stock::text& path );

	int32_t pictures_named ( picture_cache& cache, gpu::device on, const stock::text& path, const stock::text& root );

	int32_t pictures_full ( picture_cache& cache, gpu::device on, const stock::text& path, const stock::text& root );

	int32_t pictures_made ( picture_cache& cache, gpu::device on, const stock::text& key, int32_t side, picture_maker maker );

	int32_t pictures_slot ( picture_cache& cache, gpu::device on, picture_slot& made );

	int32_t pictures_live ( picture_cache& cache, gpu::device on, const stock::text& key, int32_t width, int32_t height, const uint8_t* rgba, uint64_t version );

	int32_t pictures_reload ( picture_cache& cache, gpu::device on, const stock::text& path );

	bool pictures_load ( const stock::text& path, int32_t side, int32_t& width, int32_t& height, stock::list < uint8_t >& rgba );

	bool pictures_upload ( picture_cache& cache, gpu::device on, gpu::commands list );

	void pictures_stop ( picture_cache& cache, gpu::device on );

}