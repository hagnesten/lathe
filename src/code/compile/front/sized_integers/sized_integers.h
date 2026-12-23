#pragma once

#include "code/compile/front/unit/unit.h"

#define SIZED_MOST_BITS 128

namespace code {

	bool sized_is ( const translation& t, int32_t type );

	int32_t sized_type ( translation& t, int64_t bits, bool is_unsigned, int32_t place );

	int32_t sized_literal ( translation& t, uint64_t value, bool is_unsigned );

	bool sized_read ( translation& t, int64_t& bits );

	int32_t sized_bits ( const translation& t, int32_t type );

	int32_t sized_holder ( const translation& t, int32_t type );

	int32_t sized_work ( const translation& t, int32_t type );

	operand sized_open ( translation& t, const operand& value );

	operand sized_close ( translation& t, const operand& value, int32_t type );

	operand sized_settled ( translation& t, const operand& value );

	int32_t sized_common ( translation& t, int32_t a, int32_t b );

	void sized_write ( const translation& t, int32_t type, stock::writer& out );

}