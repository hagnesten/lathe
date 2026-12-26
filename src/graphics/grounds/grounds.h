#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"

#define GROUNDS_KEPT 4
#define GROUNDS_EVENTS_MOST 4096

namespace graphics {

	struct mesh_drawer;
	struct shadow_kept;
	struct solid_batch;
	struct solid_cut;
	struct stay_sum;

	struct ground_row {

		double place [ 3 ] = { };
		float radius = 0.0f;
		int32_t material = 0;
		uint32_t layers = 0;
		uint64_t key = 0;
		int64_t since = 0;
		bool settled = false;

	};

	struct ground_block {

		stock::list < ground_row > rows;
		uint64_t change = 0;
		int32_t movers = 0;
		int32_t swayers = 0;

	};

	struct ground_spot {

		int32_t block = 0;
		int32_t row = 0;

	};

	struct ground_event {

		double place [ 3 ] = { };
		float radius = 0.0f;

	};

	struct ground_state {

		stock::list < ground_block > blocks;
		stock::list < ground_spot > movers;
		stock::list < ground_spot > swayers;
		stock::list < ground_event > events;
		stock::list < float > reaches;
		uint64_t batch = 0;
		uint64_t change = 0;
		uint64_t passed = 1;
		uint64_t looks = 0;
		int64_t turn = -1;
		bool settled = false;

	};

	struct ground_part {

		const ground_state* of = nullptr;
		bool moving = false;
		bool whole = false;
		float texel = 0.0f;
		float least = 0.0f;

	};

	uint64_t grounds_key ( const solid_batch& of, int32_t block, int32_t row );

	void grounds_tell ( ground_state& state, const ground_row& row );

	bool grounds_block ( ground_state& state, const solid_batch& of, int32_t block, bool fresh );

	void grounds_sort ( ground_state& state );

	ground_state* grounds_turn ( mesh_drawer& drawer, const solid_batch* of );

	float grounds_reach ( const ground_state& state, int32_t material );

	bool grounds_here ( const ground_part& part, int32_t block, int32_t row );

	bool grounds_block_here ( const ground_part& part, int32_t block );

	uint64_t grounds_touched ( const ground_state& state, const solid_cut& cut, const double* origin, shadow_kept& held );

	void grounds_moving ( const ground_state& state, const solid_cut& cut, const double* origin, uint32_t casters, float texel, float least, uint64_t blowing, stay_sum& sum );

}