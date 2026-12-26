#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "tools/profiler/frames/frames.h"

#define SUMMARY_NAME 0
#define SUMMARY_CALLS 1
#define SUMMARY_SELF 2
#define SUMMARY_TOTAL 3
#define SUMMARY_COLUMNS 4
#define SUMMARY_ALL_LANES -1
#define SUMMARY_TOP 3

namespace tools {

	struct summary_row {

		int32_t name = 0;
		uint8_t group = 0;
		int32_t calls = 0;
		int64_t self = 0;
		int64_t total = 0;

	};

	struct summary_order {

		const profile_capture* of = nullptr;
		int32_t column = SUMMARY_TOTAL;
		bool down = true;

		bool operator ( ) ( const summary_row& a, const summary_row& b ) const;

	};

	struct summary_frames {

		int32_t frames = 0;
		double frame_ms = 0.0;
		double slowest_ms = 0.0;
		double fps = 0.0;
		double tick_ms = 0.0;
		double ticks = 0.0;
		double gpu_ms = 0.0;
		bool gpu_seen = false;
		double draws = 0.0;
		double triangles = 0.0;
		double left [ static_cast < int32_t > ( profile_left::COUNT ) ] = { };
		int32_t entities = 0;
		int64_t memory = 0;
		stock::list < summary_row > systems;

	};

	void summary_rows ( const profile_frame& frame, int32_t lane, stock::list < summary_row >& out );

	void summary_add ( stock::list < summary_row >& rows, const profile_mark& mark );

	void summary_sort ( const profile_capture& of, stock::list < summary_row >& rows, int32_t column, bool down );

	void summary_recent ( const profile_capture& of, int32_t last, int32_t frames, summary_frames& out );

	int64_t summary_group_time ( const profile_frame& frame, mark_group group );

	int64_t summary_memory ( const profile_capture& of, const profile_frame& frame );

	const char* summary_column_name ( int32_t column );

	bool summary_column_find ( const char* name, int32_t& column );

}