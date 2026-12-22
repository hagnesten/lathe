#pragma once
#include "code/compile/front/unit/unit.h"

namespace code {

	bool bitfields_width ( translation& t, int32_t type, bool named, int32_t place, int32_t& width );

	ir_type bitfields_unit ( const bit_span& bits );

	int32_t bitfields_read ( translation& t, int32_t value, int32_t type, const bit_span& bits );

	void bitfields_store ( translation& t, const operand& target, int32_t value );

	int64_t bitfields_number ( int64_t unit, const bit_span& bits, bool is_signed );

	void bitfields_write_constant ( uint8_t* bytes, const bit_span& bits, int64_t number );

	operand bitfields_promoted ( translation& t, const operand& from );

}