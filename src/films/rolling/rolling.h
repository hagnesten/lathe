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
#define ROLLING_SIDE_MOST 8192
#define ROLLING_SMALL 1024
#define ROLLING_UNSEEN 1024.0
#define ROLLING_PATIENT 4096.0
#define ROLLING_FILL_MOST 48

namespace films {

	struct roll_view {

		double left = 0.0;
		double top = 0.0;
		double right = 1.0;
		double bottom = 1.0;
		double across = ROLLING_UNSEEN;

	};

	struct roll_piece {

		int32_t x = 0;
		int32_t y = 0;
		int32_t width = 0;
		int32_t height = 0;
		stock::list < stock::list < uint8_t > > levels;

	};

	struct roll_frame {

		int32_t which = -1;
		int64_t made = 0;
		reel_part part;
		int32_t width = 0;
		int32_t height = 0;
		int32_t small_width = 0;
		int32_t small_height = 0;
		stock::list < uint8_t > small;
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
		roll_view view;
		int64_t made = 0;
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

	void rolling_feed ( roll& state );

	int32_t rolling_ahead ( const roll& state, int32_t which );

	int32_t rolling_next ( roll& state, int32_t& into );

	bool rolling_short ( const roll& state );

	int32_t rolling_best ( const roll& state );

	void rolling_look ( roll& state, const roll_view& view );

	reel_part rolling_part ( const roll& state, int32_t beside );

	bool rolling_covers ( const roll& state, const roll_frame& one );

	int32_t rolling_small ( const roll& state );

	bool rolling_read ( roll& state, roll_frame& into, stock::text& why );

	void rolling_paint ( roll& state, roll_frame& into );

	void rolling_halves ( stock::list < stock::list < uint8_t > >& levels, int32_t width, int32_t height, int32_t count );

	bool rolling_fill ( const roll& state, const roll_frame& from, stock::list < roll_piece >& out );

	void rolling_stretch ( const roll_frame& from, const frame_shape& whole, roll_piece& into );

	void rolling_halve ( const uint8_t* from, int32_t width, int32_t height, stock::list < uint8_t >& out );

	const roll_frame* rolling_show ( roll& state, double time, bool looping, int64_t patience );

}