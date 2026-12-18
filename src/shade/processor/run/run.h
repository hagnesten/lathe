#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/strings/text/text.h"
#include "shade/processor/state/state.h"

namespace shade {

	bool processor_prepare ( processor_run& run, const processor_module& module, processor_bindings& bound );

	bool processor_position_before ( const processor_lane& a, const processor_lane& b );

	bool processor_position_same ( const processor_lane& a, const processor_lane& b );

	void processor_inputs ( processor_run& run, processor_lane& lane );

	void processor_outputs ( processor_run& run, processor_lane& lane );

	bool processor_invoke ( processor_run& run, processor_stage_values* lanes, int32_t count );

	bool processor_dispatch ( const processor_module& module, processor_bindings& bound, int32_t x, int32_t y, int32_t z, stock::text& why );

}