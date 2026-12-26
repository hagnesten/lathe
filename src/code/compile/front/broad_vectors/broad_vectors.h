#pragma once

#include "code/compile/front/supplied/supplied.h"
#include "code/compile/front/unit/unit.h"

#define BROAD_VECTORS_LEAST 32
#define BROAD_VECTORS_MOST 64
#define BROAD_VECTORS_LANES 64

namespace code {

	int32_t broad_vectors_of ( translation& t, int32_t element, int32_t bytes );

	int32_t broad_vectors_part ( const translation& t, int32_t type );

	bool broad_vectors_is ( const translation& t, int32_t type );

	bool broad_vectors_as_value ( const translation& t, int32_t type );

	bool broad_vectors_any ( const translation& t, int32_t type );

	int32_t broad_vectors_element ( const translation& t, int32_t type );

	int32_t broad_vectors_count ( const translation& t, int32_t type );

	type_entry broad_vectors_shape ( const translation& t, int32_t type );

	int32_t broad_vectors_like ( translation& t, int32_t part, int32_t bytes );

	bool broad_vectors_match ( translation& t, int32_t from, int32_t to, bool cast );

	operand broad_vectors_piece ( translation& t, const operand& whole, int32_t part, int32_t at );

	operand broad_vectors_binary ( translation& t, uint32_t mark, const operand& left, const operand& right, bool compare, int32_t place );

	operand broad_vectors_unary ( translation& t, uint32_t mark, const operand& value, int32_t place );

	operand broad_vectors_shuffle ( translation& t, const operand& a, const operand& b, const int64_t* lanes, int32_t count, int32_t place );

	operand broad_vectors_lanes ( translation& t, supplied_kind kind, const operand& value, int32_t type, int32_t place );

	operand broad_vectors_choose ( translation& t, const operand& mask, const operand& yes, const operand& no, int32_t place );

}