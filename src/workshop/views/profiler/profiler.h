#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "graphics/canvas/canvas.h"
#include "workshop/shell/shell.h"

#define PROFILER_CHART 92.0f
#define PROFILER_GUTTER 128.0f
#define PROFILER_RULER 22.0f
#define PROFILER_ROW 18.0f
#define PROFILER_LANE_PAD 3.0f
#define PROFILER_ROWS_MOST 16
#define PROFILER_SWATCH 10.0f
#define PROFILER_KIND_WIDTH 72.0f
#define PROFILER_CALLS_WIDTH 64.0f
#define PROFILER_TIME_WIDTH 92.0f
#define PROFILER_TABLE_SHARE 0.6f
#define PROFILER_ZOOM 0.8
#define PROFILER_PRESS_WORDS 128.0f
#define PROFILER_DRAG 3.0f
#define PROFILER_TICK_SPACING 90.0f
#define PROFILER_LANE_THREAD 0
#define PROFILER_LANE_GPU 1
#define PROFILER_LANE_LOADING 2
#define PROFILER_LANE_MEMORY 3
#define PROFILER_LANE_NETWORK 4
#define PROFILER_LANE_SOUND 5
#define PROFILER_LANE_PRESS 6
#define PROFILER_LANE_SHARED 6
#define PROFILER_SOUND_FLOOR -60.0f
#define PROFILER_SOUND_WORDS 180.0f
#define PROFILER_RINGS 5

namespace workshop {

	struct profiler_lane_box {

		int32_t kind = PROFILER_LANE_THREAD;
		int32_t lane = 0;
		int32_t rows = 1;
		float top = 0.0f;
		float height = 0.0f;

	};

	struct profiler_box {

		float x = 0.0f;
		float y = 0.0f;
		float width = 0.0f;
		float height = 0.0f;
		float left = 0.0f;
		float right = 0.0f;
		float lanes_top = 0.0f;
		float content = 0.0f;
		double from = 0.0;
		double span = 1.0;
		stock::list < profiler_lane_box > lanes;

	};

	extern const float profiler_colors [ static_cast < int32_t > ( tools::mark_group::COUNT ) + 1 ] [ 4 ];

	void views_profiler ( shell& made );

	void views_profiler_bar ( shell& made, const tools::profile_frame* frame );

	void views_profiler_details ( const shell& made, const tools::profile_frame* frame, stock::writer& out );

	void views_profiler_table ( shell& made, const tools::profile_frame* frame );

	void views_profiler_head ( shell& made, const char* words, int32_t column, float width );

	void views_profiler_chart_draw ( void* given, graphics::canvas& paint, float x, float y, float width, float height );

	void views_profiler_chart_input ( shell& made, float x, float y, float width, float height );

	float views_profiler_chart_scale ( const shell& made );

	void views_profiler_timeline_draw ( void* given, graphics::canvas& paint, float x, float y, float width, float height );

	void views_profiler_timeline_input ( shell& made, float x, float y, float width, float height );

	void views_profiler_layout ( const shell& made, const tools::profile_frame& frame, float x, float y, float width, float height, profiler_box& out );

	float views_profiler_x ( const profiler_box& box, double nanoseconds );

	double views_profiler_time ( const profiler_box& box, float px );

	bool views_profiler_hit ( const shell& made, const tools::profile_frame& frame, const profiler_box& box, float px, float py, int32_t& mark, int32_t& pass );

	void views_profiler_ruler ( const shell& made, const profiler_box& box, graphics::canvas& paint );

	void views_profiler_lane ( const shell& made, const tools::profile_frame& frame, const profiler_box& box, const profiler_lane_box& lane, graphics::canvas& paint );

	void views_profiler_press ( const shell& made, const tools::profile_frame& frame, const profiler_box& box, const profiler_lane_box& lane, graphics::canvas& paint );

	void views_profiler_memory ( const shell& made, const tools::profile_frame& frame, const profiler_box& box, const profiler_lane_box& lane, graphics::canvas& paint );

	void views_profiler_sound ( const shell& made, const tools::profile_frame& frame, const profiler_box& box, const profiler_lane_box& lane, graphics::canvas& paint );

	stock::text views_profiler_network ( const tools::profile_counts& counts );

	void views_profiler_bar_shape ( const shell& made, graphics::canvas& paint, const profiler_box& box, float top, double start, double length, const char* name, const float* fill, bool picked, bool lit );

	const float* views_profiler_color ( uint8_t group );

	float views_profiler_words ( const shell& made, graphics::canvas& paint, const char* words, float x, float y, const float* color, float room );

	float views_profiler_measure ( const shell& made, const char* words );

	double views_profiler_step ( double span, float width );

	stock::text views_profiler_tick ( double nanoseconds, double step );

}