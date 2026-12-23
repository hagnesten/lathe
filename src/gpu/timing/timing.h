#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "gpu/handles/handles.h"

#define GPU_TIMINGS_MOST 128
#define GPU_TIMING_NAME 48
#define GPU_TIMING_DEPTH 16
#define GPU_TIMING_SLOTS 2

namespace gpu {

	struct device_record;

	struct commands_record;

	struct timing_entry {

		char name [ GPU_TIMING_NAME ] = { };
		int32_t begin = -1;
		int32_t end = -1;
		int32_t depth = 0;

	};

	struct timing_slot {

		stock::list < timing_entry > entries;
		uint64_t frame = 0;

	};

	struct timing_pass {

		char name [ GPU_TIMING_NAME ] = { };
		int64_t start = 0;
		int64_t length = 0;
		int32_t depth = 0;

	};

	struct timing_frame {

		uint64_t frame = 0;
		stock::list < timing_pass > passes;

	};

	enum class timing_asker : uint32_t {

		PROFILER = 1,
		SCALING = 2

	};

	struct timing_state {

		uint32_t askers = 0;
		bool wanted = false;
		bool usable = false;
		stock::text note;
		timing_slot slots [ GPU_TIMING_SLOTS ];
		timing_frame done;
		bool fresh = false;
		int64_t draws = 0;
		int64_t triangles = 0;
		int64_t ended_draws = 0;
		int64_t ended_triangles = 0;
		uint64_t ended_frame = 0;
		stock::list < uint64_t > stamps;

	};

	bool timing_want ( device on, bool wanted, stock::text& why, timing_asker by = timing_asker::PROFILER );

	bool timing_wanted ( device on );

	void timing_begin ( commands list, const char* name );

	void timing_end ( commands list );

	bool timing_take ( device on, timing_frame& out );

	const timing_frame* timing_last ( device on );

	bool timing_flush ( device on, timing_frame& out );

	void timing_settle ( device_record& record, int32_t slot );

	void timing_resolve ( device_record& record, int32_t slot );

	void timing_counted ( device_record& record );

	void timing_draw ( device_record& record, const commands_record& found, int64_t vertices, int64_t instances );

	bool frame_counts ( device on, uint64_t& frame, int64_t& draws, int64_t& triangles );

}