#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "shade/processor/module/module.h"
#include "shade/processor/state/state.h"

#define PROCESSOR_GATHERED_MOST 64

namespace shade {

	void processor_find_fixed ( const processor_module& module, const stock::list < int32_t >& constants, stock::list < uint8_t >& fixed );

	int32_t processor_place_of ( const processor_module& module, uint32_t id );

	bool processor_decode_gather ( processor_module& into, const processor_instruction& at, processor_decoded& made );

	void processor_decode_each ( const processor_module& module, const processor_instruction& at, processor_decoded& made );

	void processor_decode_pointer ( const processor_module& module, uint32_t id, int32_t words, const stock::list < uint8_t >& fixed, processor_quick local, processor_quick other, processor_decoded& made, int32_t& place );

	void processor_decode_one ( processor_module& into, const processor_instruction& at, const stock::list < uint8_t >& fixed, processor_decoded& made );

	bool processor_writes_out ( const processor_module& module, const processor_instruction& at );

	void processor_decode (processor_module& into, const stock::list < uint8_t >& fixed );

	void processor_enter ( processor_run& run, int32_t function );

	bool processor_run_quick ( processor_run& run, const int32_t* group, int32_t members );

}