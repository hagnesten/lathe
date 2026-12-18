#pragma once

#include "stock/essentials/integers/integers.h"
#include "shade/processor/state/state.h"

namespace shade {

	const uint32_t* processor_value ( const processor_run& run, const processor_lane& lane, uint32_t id );

	uint32_t* processor_result ( processor_run& run, processor_lane& lane, uint32_t id );

	int32_t processor_whole ( const processor_run& run, const processor_lane& lane, uint32_t id );

	bool processor_space_bytes ( processor_run& run, uint32_t space, uint8_t*& bytes, int64_t& size, bool& writable );

	uint32_t processor_read_word ( const uint8_t* bytes, int64_t size, int64_t offset );

	void processor_write_word ( uint8_t* bytes, int64_t size, int64_t offset, uint32_t value );

	void processor_read_laid ( const processor_module& module, uint32_t type, const uint8_t* bytes, int64_t size, int64_t offset, int32_t matrix_stride, uint32_t flags, uint32_t* out );

	void processor_write_laid ( const processor_module& module, uint32_t type, uint8_t* bytes, int64_t size, int64_t offset, int32_t matrix_stride, uint32_t flags, const uint32_t* in );

	void processor_fetch ( processor_run& run, processor_lane& lane, const uint32_t* pointer, uint32_t* out );

	void processor_place ( processor_run& run, processor_lane& lane, const uint32_t* pointer, const uint32_t* in );

	void processor_chain ( processor_run& run, processor_lane& lane, const uint32_t* base, const uint32_t* indices, int32_t count, uint32_t* out );

	uint32_t processor_array_length ( processor_run& run, const uint32_t* pointer, int32_t member );

}