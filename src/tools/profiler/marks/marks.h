#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/threading/atomic/atomic.h"
#include "stock/containers/list/list.h"
#include "stock/containers/table/table.h"
#include "stock/strings/text/text.h"

#define MARKS_LANES_MOST 128
#define MARKS_LANE_ROOM 16384
#define MARKS_NAME_ROOM 40
#define MARKS_NAME_MOST 200
#define MARKS_BEGIN 1
#define MARKS_END 2

namespace tools {

	enum class mark_group : uint8_t {

		CODE,
		EDITOR,
		TICK,
		PHASE,
		SYSTEM,
		PASS,
		LOAD,
		WAIT,
		COUNT

	};

	struct mark_event {

		int64_t at = 0;
		const char* name = nullptr;
		uint32_t value = 0;
		uint8_t kind = 0;
		uint8_t group = 0;
		uint16_t spare = 0;

	};

	struct mark_lane {

		mark_event* events = nullptr;
		stock::atomic < int64_t > head;
		stock::atomic < int64_t > tail;
		stock::atomic < int64_t > dropped;
		int32_t depth = 0;
		int32_t dropping = -1;
		uint32_t thread = 0;
		int32_t index = 0;
		char name [ MARKS_NAME_ROOM ] = { };

	};

	struct mark_names {

		stock::table < stock::text, int32_t > known;

	};

	struct marks_state {

		stock::atomic < int32_t > recording;
		stock::atomic < uint32_t > generation;
		stock::atomic < int32_t > lane_count;
		stock::atomic < int64_t > lost;
		stock::spin lanes_lock;
		stock::spin names_lock;
		mark_lane* lanes [ MARKS_LANES_MOST ] = { };
		mark_names* names = nullptr;
		bool started = false;

	};

	extern marks_state marks_now;

	inline bool marks_on ( ) {

		return marks_now.recording.load_relaxed ( ) != 0;

	}

	void marks_begin ( const char* name, mark_group group, uint32_t value = 0 );

	void marks_end ( );

	struct mark_scope {

		bool live = false;

		explicit mark_scope ( const char* name, mark_group group = mark_group::CODE, uint32_t value = 0 ) {

			if ( !marks_on ( ) )
				return;

			live = true;
			marks_begin ( name, group, value );

		}

		~mark_scope ( ) {

			if ( live )
				marks_end ( );

		}

		mark_scope ( const mark_scope& ) = delete;

		mark_scope& operator = ( const mark_scope& ) = delete;

	};

	bool marks_start ( );

	void marks_stop ( );

	void marks_record ( bool on );

	bool marks_started ( );

	uint32_t marks_generation ( );

	mark_lane* marks_lane ( );

	mark_lane* marks_lane_make ( uint32_t generation );

	bool marks_room ( const mark_lane& lane, int32_t wanted );

	void marks_put ( mark_lane& lane, int64_t at, const char* name, uint8_t kind, uint8_t group, uint32_t value );

	const char* marks_name ( const char* text, int32_t size );

	const char* marks_name_cached ( const stock::text& text, const char*& cached, uint32_t& generation );

	const char* marks_text ( const stock::text& text );

	int32_t marks_lanes ( );

	const mark_lane* marks_lane_at ( int32_t index );

	int32_t marks_take ( int32_t index, int64_t before, stock::list < mark_event >& out );

	void marks_skip ( );

	int64_t marks_dropped ( );

	const char* marks_group_name ( mark_group group );

}