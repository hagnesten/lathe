#pragma once

#include "stock/essentials/integers/integers.h"
#include "shade/processor/state/state.h"
#include "shade/processor/pictures/pictures.h"

namespace shade {

	void processor_fail ( processor_run& run, const char* message, uint32_t code );

	int32_t processor_extract_at ( const processor_module& module, uint32_t type, const uint32_t* indices, int32_t count, uint32_t& part );

	void processor_jump ( processor_run& run, processor_lane& lane, uint32_t label );

	void processor_return ( processor_run& run, processor_lane& lane, const uint32_t* value, int32_t words );

	float processor_slope ( processor_run& run, int32_t lane, uint32_t id, int32_t component, bool across, bool coarse );

	bool processor_image_operands ( processor_run& run, processor_lane& lane, const uint32_t* operand, int32_t count, int32_t from, processor_sample_request& asked, int32_t& mip );

	void processor_image_step ( processor_run& run, int32_t lane_index, const processor_instruction& at );

	void processor_glsl_step ( processor_run& run, processor_lane& lane, const processor_instruction& at );

	void processor_matrix_step ( processor_run& run, processor_lane& lane, const processor_instruction& at );

	void processor_step ( processor_run& run, int32_t lane_index );

}