#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/strings/text/text.h"
#include "stock/threading/atomic/atomic.h"
#include "graphics/paints/paints.h"
#include "models/wires/kinds/kinds.h"
#include "os/threading/threads/threads.h"

namespace workshop {

	struct compile_ask {

		stock::text root;
		graphics::paint_ask paint;
		stock::text moving;
		models::wire_use use = models::wire_use::MATERIAL;

	};

	struct compile_bench {

		bool apart = false;
		bool busy = false;
		bool waiting = false;
		compile_ask wanted;
		compile_ask given;
		graphics::paint_program made;
		stock::atomic < int32_t > ready;
		os::thread thread;

	};

	void compiling_make ( const compile_ask& ask, graphics::paint_program& out );

	void compiling_work ( void* given );

	void compiling_ask ( compile_bench& bench, const compile_ask& ask );

	void compiling_drop ( compile_bench& bench );

	bool compiling_take ( compile_bench& bench, graphics::paint_program& out );

	void compiling_stop ( compile_bench& bench );

}