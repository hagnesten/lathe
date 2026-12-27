#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/containers/table/table.h"
#include "stock/strings/text/text.h"
#include "stock/memory/allocator/allocator.h"
#include "tools/profiler/marks/marks.h"

#define FRAMES_RING 300
#define FRAMES_RING_MOST 4000
#define FRAMES_TAGS 32
#define FRAMES_GPU_LANE -2
#define FRAMES_PRESS_STAGES 7
#define FRAMES_BEGAN_BEFORE 0x01u
#define FRAMES_ENDS_AFTER 0x02u

namespace tools {

	struct profile_mark {

		int64_t start = 0;
		int64_t length = 0;
		int64_t self = 0;
		int32_t name = 0;
		int16_t lane = 0;
		uint8_t depth = 0;
		uint8_t group = 0;
		uint32_t value = 0;
		uint32_t flags = 0;

	};

	struct profile_pass {

		int64_t start = 0;
		int64_t length = 0;
		int32_t name = 0;
		int32_t depth = 0;

	};

	struct profile_level {

		int32_t name = 0;
		float decibels = 0.0f;

	};

	enum class profile_left : int32_t {

		WEIGHED,
		VIEW,
		SMALL,
		BEHIND,
		SPARED,
		CASTERS,
		CASTERS_LEFT,
		LAMPS,
		LAMPS_LEFT,
		TILES,
		PICTURES,
		PICTURES_LEFT,
		MODELS,
		MODELS_LEFT,
		SHADOWS,
		SHADOWS_KEPT,
		FLAKES,
		FLAKES_LEFT,
		CROWDED,
		FAR,
		FAR_SPARED,
		ROWS,
		ROWS_SENT,
		COUNT

	};

	struct profile_counts {

		int64_t draws = 0;
		int64_t triangles = 0;
		int32_t entities = 0;
		int32_t ticks = 0;
		int64_t sent = 0;
		int64_t received = 0;
		uint64_t gpu_frame = 0;
		int32_t links = 0;
		int32_t rtt = 0;
		int32_t loss = 0;
		int32_t snapshot = 0;
		int32_t corrections = 0;
		int32_t voices = 0;
		int32_t silent_voices = 0;
		stock::list < profile_level > levels;
		int32_t press [ FRAMES_PRESS_STAGES ] = { };
		int64_t left [ static_cast < int32_t > ( profile_left::COUNT ) ] = { };

	};

	struct profile_frame {

		uint64_t number = 0;
		int64_t start = 0;
		int64_t length = 0;
		profile_counts counts;
		bool gpu_done = false;
		int64_t gpu_length = 0;
		int64_t memory [ FRAMES_TAGS ] = { };
		int64_t blocks [ FRAMES_TAGS ] = { };
		stock::list < profile_mark > marks;
		stock::list < profile_pass > passes;

	};

	struct capture_open {

		int64_t start = 0;
		int64_t children = 0;
		int32_t name = 0;
		uint32_t value = 0;
		uint8_t group = 0;

	};

	struct capture_lane {

		stock::text name;
		uint32_t thread = 0;
		int32_t source = -1;
		stock::list < capture_open > open;

	};

	struct gpu_pass_in {

		const char* name = "";
		int64_t start = 0;
		int64_t length = 0;
		int32_t depth = 0;

	};

	struct profile_capture {

		stock::list < profile_frame > frames;
		int32_t room = FRAMES_RING;
		int32_t first = 0;
		int32_t used = 0;
		uint64_t numbered = 0;
		stock::list < stock::text > names;
		stock::table < stock::text, int32_t > named;
		stock::table < uint64_t, int32_t > pointers;
		uint32_t pointers_generation = 0;
		stock::list < capture_lane > lanes;
		int32_t tags = 0;
		stock::list < stock::text > tag_names;
		int64_t frame_start = -1;
		uint32_t main_thread = 0;
		bool recording = false;
		bool owns_marks = false;
		bool opened_file = false;
		stock::text gpu_note;
		stock::text network_note;
		int64_t dropped = 0;
		stock::list < mark_event > taken;

	};

	bool capture_start ( profile_capture& into, int32_t room );

	void capture_stop ( profile_capture& into );

	void capture_pause ( profile_capture& into );

	bool capture_resume ( profile_capture& into );

	void capture_clear ( profile_capture& into );

	void capture_reset ( profile_capture& into, int32_t room );

	int32_t capture_name ( profile_capture& into, const char* text );

	int32_t capture_name_of ( profile_capture& into, const char* pointer );

	int32_t capture_lane_of ( profile_capture& into, int32_t source );

	profile_frame& capture_push ( profile_capture& into );

	bool capture_frame ( profile_capture& into, const profile_counts& counts );

	void capture_lane_take ( profile_capture& into, int32_t lane, profile_frame& frame, int64_t start, int64_t end );

	void capture_close_mark ( profile_capture& into, profile_frame& frame, int32_t lane, const capture_open& open, int32_t depth, int64_t start, int64_t end, uint32_t flags );

	bool capture_gpu ( profile_capture& into, uint64_t gpu_frame, const gpu_pass_in* passes, int32_t count );

	void capture_memory ( profile_capture& into, profile_frame& frame );

	int32_t capture_count ( const profile_capture& of );

	const profile_frame* capture_at ( const profile_capture& of, int32_t index );

	profile_frame* capture_at ( profile_capture& of, int32_t index );

	int32_t capture_find ( const profile_capture& of, uint64_t number );

	const char* capture_name_text ( const profile_capture& of, int32_t name );

	const char* capture_lane_name ( const profile_capture& of, int32_t lane );

}