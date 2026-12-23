#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "stock/threading/atomic/atomic.h"
#include "ink/drawing/drawing.h"
#include "gpu/device/device.h"
#include "os/threading/threads/threads.h"

#define INKING_LEAST 32
#define INKING_MOST 4096
#define INKING_SHRINK 3
#define INKING_AGAIN 2

namespace graphics {

	struct picture_cache;

	struct picture_slot;

	struct ink_order {

		stock::text key;
		stock::text file;
		uint64_t version = 0;
		int32_t side = 0;
		int32_t width = 0;
		int32_t height = 0;
		stock::list < uint8_t > pixels;
		bool fine = false;

	};

	struct ink_desk {

		os::thread worker;
		stock::atomic < uint32_t > turn;
		stock::atomic < int32_t > finished;
		stock::atomic < int32_t > stopping;
		ink_order order;
		stock::text held_file;
		uint64_t held_version = 0;
		ink::drawing held;
		bool busy = false;
		bool alone = false;

	};

	bool inking_fits ( const stock::text& path );

	int32_t inking_side ( float asked, int32_t have );

	void inking_ask ( picture_slot& slot, float width, float height, const float* window );

	void inking_ask_mesh ( picture_slot& slot, const float* points, const float* corners, int32_t count, float scale );

	void inking_run ( void* given );

	void inking_draw ( ink_desk& desk );

	void inking_start ( picture_cache& cache, picture_slot& slot, int32_t side );

	void inking_take ( picture_cache& cache, gpu::device on );

	void inking_follow ( picture_cache& cache, gpu::device on );

	bool inking_wanting ( const picture_cache& cache );

	void inking_stop ( picture_cache& cache );

}