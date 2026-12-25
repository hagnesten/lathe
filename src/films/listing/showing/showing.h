#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "stock/threading/atomic/atomic.h"
#include "films/files/coded/coded.h"
#include "films/frame/frame.h"
#include "films/listing/following/following.h"
#include "films/listing/sides/sides.h"
#include "jobs/pool/pool.h"
#include "sound/sources/supply/supply.h"

#define SHOWING_BACK 64
#define SHOWING_REST 2000000000ll
#define SHOWING_RATE_LEAST 1.0
#define SHOWING_RATE_MOST 240.0
#define SHOWING_FRAMES_MOST 16777216

namespace films {

	struct showing {

		listing list;
		stock::atomic < int32_t > leaving;
		following pictures;
		following sounds;
		coded_reader show;
		track picture;
		track heard;
		stock::list < track_packet > packets;
		int32_t side = -1;
		int32_t piece = -1;
		int32_t next = 0;
		int32_t last = -1;
		int32_t turns = 0;
		int32_t heard_piece = -1;
		int32_t missed = -1;
		int32_t switches = 0;
		int64_t missed_at = 0;
		double speed = 0.0;
		double rate = 0.0;
		int32_t frames = 0;
		bool finest = false;

		showing ( ) = default;

		showing ( const showing& ) = delete;

		showing& operator = ( const showing& ) = delete;

	};

	bool showing_is ( const char* letters, int32_t size );

	showing* showing_open ( const stock::text& address, const stock::list < uint8_t >& letters, const stock::atomic < int32_t >* stop, jobs::pool& on, frame_shape& shape, stock::text& why );

	bool showing_start ( showing& of, const stock::atomic < int32_t >* stop, jobs::pool& on, stock::text& why );

	bool showing_hear ( showing& of, const stock::atomic < int32_t >* stop, stock::text& why );

	void showing_close ( showing* of );

	void showing_leave ( showing& of );

	void showing_finest ( showing& of );

	double showing_rate ( const showing& of );

	void showing_take_track ( const track& from, track& to );

	bool showing_aim ( showing& of, int32_t side, stock::text& why );

	bool showing_load ( showing& of, int32_t which, stock::list < track_packet >& out, stock::text& why );

	bool showing_turn ( showing& of, double time, jobs::pool& on, stock::text& why );

	bool showing_step ( showing& of, double wanted, jobs::pool& on, stock::text& why );

	bool showing_make ( showing& of, const raw_picture& from );

	int32_t showing_at ( const showing& of, double time );

	bool showing_read ( showing& of, int32_t which, jobs::pool& on, frame& out, stock::text& why );

	bool showing_more ( void* given );

	void showing_jump ( void* given, double time );

}