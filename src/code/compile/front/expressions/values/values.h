#pragma once

#include "code/compile/front/unit/unit.h"
#include "code/compile/front/literals/literals.h"

namespace code {

	operand expressions_real ( translation& t, const piece& literal, const number_form& form, type_kind kind, int32_t place );

	operand expressions_number ( translation& t );

	operand expressions_plain_number ( translation& t, const piece& literal, int32_t place );

	type_kind expressions_kind_of_width ( int32_t width, bool is_unsigned );

	type_kind expressions_letter_kind ( const translation& t, literal_encoding encoding );

	operand expressions_character ( translation& t );

	operand expressions_string ( translation& t );

	operand expressions_text ( translation& t, const char* bytes, int32_t size, type_kind kind, int32_t place );

	int32_t expressions_string_symbol ( translation& t, const char* bytes, int32_t size, int32_t align );

	operand expressions_wide_string ( translation& t, literal_encoding encoding, int32_t place );

}