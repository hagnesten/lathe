#pragma once

#include "shade/processor/state/state.h"

namespace shade {

	enum class ray_query_word : int32_t {

		SCENE = 0,
		FLAGS = 1,
		FROM = 2,
		NEAR = 5,
		WAY = 6,
		FAR = 9,
		ITEM = 10,
		TRIANGLE = 11,
		AWAY = 12,
		U = 13,
		V = 14

	};

	uint32_t* processor_query_word ( uint32_t* query, ray_query_word which );

	void processor_query_begin ( processor_run& run, processor_lane& lane, const uint32_t* operand, uint32_t* query );

	void processor_query_trace ( processor_run& run, uint32_t* query );

	void processor_ray_step ( processor_run& run, processor_lane& lane, const processor_instruction& at );

}