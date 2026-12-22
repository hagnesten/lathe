#pragma once
#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "films/files/reading/reading.h"
#include "films/frame/frame.h"
#include "jobs/pool/pool.h"
#include "os/threading/events/events.h"
#include "os/threading/locks/locks.h"
#include "os/threading/threads/threads.h"

#define ROLLING_FRAMES 6
#define ROLLING_AHEAD 5
#define ROLLING_WORKERS_MOST 4
#define ROLLING_WAIT_STEP 20000000ll
#define ROLLING_FIRST_WAIT 100000000ll
#define ROLLING_PATIENCE 10000000000ll
#define ROLLING_ROWS 64

namespace films {

	struct roll_frame {

		int32_t which = -1;
		bool ready = false;
		bool failed = false;
		stock::list < stock::list < uint8_t > > levels;

	};

	struct roll {

		reader from;
		frame read;
		jobs::pool on;
		os::thread worker;
		os::lock lock;
		os::auto_event wake;
		os::auto_event done;
		roll_frame frames [ ROLLING_FRAMES ];
		int32_t wanted = 0;
		double moment = 0.0;
		int32_t held = -1;
		bool looping = false;
		bool levels = false;
		bool stopping = false;
		stock::text problem;

		roll ( ) = default;
		roll ( const roll& ) = delete;
		roll& operator = ( const roll& ) = delete;
		~roll ( );

	};

	bool rolling_start ( roll& state, const stock::text& path, double rate, stock::text& why );

	void rolling_stop ( roll& state );

	void rolling_run ( void* given );

	int32_t rolling_ahead ( const roll& state, int32_t which );

	int32_t rolling_next ( roll& state, int32_t& into );

	bool rolling_short ( const roll& state );

	int32_t rolling_best ( const roll& state );

	void rolling_paint ( roll& state, roll_frame& into );

	void rolling_halve ( const uint8_t* from, int32_t width, int32_t height, stock::list < uint8_t >& out );

	const roll_frame* rolling_show ( roll& state, double time, bool looping, int64_t patience );

}