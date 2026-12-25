#pragma once

#include "graphics/baked/baking/baking.h"
#include "os/threading/threads/threads.h"
#include "stock/essentials/integers/integers.h"
#include "stock/strings/text/text.h"
#include "stock/threading/atomic/atomic.h"

namespace graphics {

	struct bake_job {

		bake_order order;
		baked_light made;
		stock::text why;
		os::thread worker;
		stock::atomic < int32_t > finished;
		bool busy = false;
		bool fine = false;

	};

	void working_clear ( bake_job& job );

	void working_begin ( bake_job& job );

	void working_run ( void* given );

	bool working_take ( bake_job& job );

	void working_drop ( bake_job& job );

	int32_t working_percent ( const bake_job& job );

}