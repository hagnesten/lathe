#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "stock/strings/writer/writer.h"
#include "gpu/handles/handles.h"
#include "tools/profiler/frames/frames.h"
#include "tools/profiler/summary/summary.h"
#include "workshop/actions/actions.h"
#include "play/delays/delays.h"

#define PROFILING_OVERLAY_FRAMES 30
#define PROFILING_REPORT_ROWS 12
#define PROFILING_SPAN_LEAST 1000.0
#define PROFILING_SPAN_MOST 10000000000.0

namespace workshop {

	struct profiling_state {

		tools::profile_capture capture;
		bool paused = false;
		bool overlay_scene = false;
		uint64_t picked = 0;
		int32_t picked_mark = -1;
		int32_t picked_pass = -1;
		int32_t picked_name = -1;
		float lanes_scroll = 0.0f;
		bool browsing = false;
		double view_from = 0.0;
		double view_span = 0.0;
		int32_t sort_column = SUMMARY_TOTAL;
		bool sort_down = true;
		stock::text file;
		stock::text gpu_note;
		bool gpu_on = false;
		bool panning = false;
		bool pressing = false;
		bool picking = false;
		float pan_x = 0.0f;
		float pan_y = 0.0f;
		double pan_from = 0.0;
		double pan_span = 0.0;

		~profiling_state ( );

	};

	void profiling_register ( action_registry& registry );

	bool profiling_record ( action_context& at, const action_values& given, action_result& out );

	bool profiling_pause ( action_context& at, const action_values& given, action_result& out );

	bool profiling_clear ( action_context& at, const action_values& given, action_result& out );

	bool profiling_save ( action_context& at, const action_values& given, action_result& out );

	bool profiling_open ( action_context& at, const action_values& given, action_result& out );

	bool profiling_pick ( action_context& at, const action_values& given, action_result& out );

	bool profiling_view ( action_context& at, const action_values& given, action_result& out );

	bool profiling_sort ( action_context& at, const action_values& given, action_result& out );

	bool profiling_report ( action_context& at, const action_values& given, action_result& out );

	bool profiling_scene_stats ( action_context& at, const action_values& given, action_result& out );

	bool profiling_here ( action_context& at, action_result& out );

	stock::text profiling_file ( const action_context& at, const char* given );

	bool profiling_start ( profiling_state& state, int32_t frames );

	bool profiling_wanted ( const profiling_state& state, bool overlays );

	void profiling_keep ( profiling_state& state, bool overlays );

	bool profiling_frame ( profiling_state& state, const tools::profile_counts& counts );

	void profiling_gpu ( profiling_state& state, gpu::device on );

	int32_t profiling_index ( const profiling_state& state );

	const tools::profile_frame* profiling_picked ( const profiling_state& state );

	int32_t profiling_slowest ( const tools::profile_capture& of );

	bool profiling_find_frame ( const profiling_state& state, const char* wanted, uint64_t& number, stock::text& why );

	void profiling_left ( const tools::profile_counts& counts, stock::writer& out );

	void profiling_describe ( const profiling_state& state, const tools::profile_frame& frame, stock::writer& out );

	void profiling_press ( const tools::profile_counts& counts, stock::writer& out );

	void profiling_time ( stock::writer& out, int64_t nanoseconds );

	void profiling_bytes ( stock::writer& out, int64_t bytes );

}