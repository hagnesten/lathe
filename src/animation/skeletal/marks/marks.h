#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "animation/skeletal/machines/machines.h"
#include "animation/skeletal/shelf/shelf.h"

#define MARKS_SHORTEST 0.000001f

namespace animation {

	struct mark_line {

		int32_t count = 0;
		float at [ MACHINES_MARKS_MOST ] = { };
		uint32_t keys [ MACHINES_MARKS_MOST ] = { };

	};

	struct mark_follower {

		mark_line own;
		float seconds = 0.0f;
		bool fits = false;
		int32_t first = 0;
		int32_t loops = 1;

	};

	struct mark_table {

		mark_follower points [ MACHINES_POINTS_MOST ];
		int32_t count = 0;
		int32_t lead = -1;
		bool loop = true;

	};

	struct mark_span {

		float from = 0.0f;
		float to = 0.0f;
		bool wrapped = false;

	};

	void marks_line ( const machine& made, const machine_point& point, float length, mark_line& out );

	bool marks_wanted ( const machine& made, const machine_state& state );

	void marks_table ( const shelf_model& model, const machine& made, const machine_state& state, mark_table& out );

	void marks_fit ( const mark_line& lead, bool loop, mark_follower& into );

	float marks_at ( const mark_line& line, int32_t index, bool loop );

	int32_t marks_segment ( const mark_line& line, float phase );

	float marks_turns ( const mark_table& table, int32_t point, float phase );

	float marks_share ( const mark_table& table, int32_t point, float phase );

	void marks_shares ( const shelf_model& model, const machine& made, const machine_state& state, float phase, float* out );

	mark_span marks_span ( const mark_table& table, int32_t point, float from, float to, bool wrapped );

	void marks_spans ( const shelf_model& model, const machine& made, const machine_state& state, const mark_span& moved, mark_span* out );

	float marks_seconds ( const mark_table& table, const float* weights, float phase );

	float marks_phase ( const mark_table& table, const float* weights, float seconds );

	void marks_phases ( const mark_table& table, int32_t point, float share, stock::list < float >& out );

	float marks_carry ( const mark_table& from, float phase, const mark_table& to );

}