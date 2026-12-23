#pragma once
#include "stock/essentials/integers/integers.h"
#include "stock/strings/text/text.h"
#include "stock/threading/atomic/atomic.h"
#include "films/files/reading/reading.h"
#include "os/threading/threads/threads.h"
#include "sound/sources/clip/clip.h"

#define MAKING_QUALITY 80
#define MAKING_SOUND_MOST 1000000000ll

namespace films {

	struct making_order {

		stock::text from;
		stock::text to;
		stock::text sound;
		int32_t quality = MAKING_QUALITY;
		int32_t width = 0;
		int32_t height = 0;
		double rate = 0.0;
		bool sharp = false;
		bool tiled = false;
		bool silent = false;

	};

	struct making_state {

		stock::atomic < int32_t > done;
		stock::atomic < int32_t > total;
		stock::atomic < int32_t > stop;

	};

	struct making_facts {

		frame_shape shape;
		int32_t frames = 0;
		double length = 0.0;
		int64_t before = 0;
		int64_t after = 0;
		int32_t channels = 0;
		stock::text unheard;

	};

	struct making_job {

		making_order order;
		making_state state;
		making_facts facts;
		os::thread worker;
		stock::atomic < int32_t > finished;
		bool busy = false;
		bool fine = false;
		stock::text why;

	};

	void making_begin ( making_job& job, const making_order& order );

	void making_work ( void* given );

	bool making_take ( making_job& job );

	void making_drop ( making_job& job );

	bool making_run ( const making_order& order, making_state& state, making_facts& facts, stock::text& why );

	bool making_shape ( const making_order& order, const frame_shape& from, frame_shape& out, stock::text& why );

	bool making_resize ( const frame& from, frame& out, stock::text& why );

	bool making_sound ( reader& from, const stock::text& beside, stock::list < uint8_t >& out, int32_t& channels, stock::text& why );

	void making_rate ( double rate, uint32_t& top, uint32_t& bottom );

}