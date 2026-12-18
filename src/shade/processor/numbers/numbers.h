#pragma once

#include "stock/essentials/integers/integers.h"
#include "shade/processor/module/module.h"

namespace shade {

	float processor_real ( uint32_t bits );

	uint32_t processor_bits ( float value );

	uint32_t processor_bits_of ( double value );

	bool processor_is_binary ( uint32_t code );

	bool processor_is_unary ( uint32_t code );

	bool processor_binary ( uint32_t code, uint32_t a, uint32_t b, uint32_t& out );

	bool processor_unary ( uint32_t code, uint32_t a, uint32_t& out );

	bool processor_glsl_each ( uint32_t instruction, uint32_t a, uint32_t b, uint32_t c, uint32_t& out );

	bool processor_glsl_whole ( uint32_t instruction, int32_t rows, const uint32_t* a, const uint32_t* b, const uint32_t* c, uint32_t* out );

	double processor_determinant ( const double* matrix, int32_t size );

	bool processor_inverse ( const uint32_t* matrix, int32_t size, uint32_t* out );

	int32_t processor_float_to_int ( float value );

	uint32_t processor_float_to_uint ( float value );

}