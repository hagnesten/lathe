#pragma once

#include "code/compile/front/unit/unit.h"

#define SUFFIXES_OPERATOR "operator\"\""

namespace code {

	stock::text suffixes_of ( const piece& literal );

	int32_t suffixes_operator_name ( translation& t );

	bool suffixes_takes ( const translation& t, int32_t symbol, type_kind kind );

	bool suffixes_takes_text ( translation& t, int32_t symbol, const template_argument& text, int32_t place );

	operand suffixes_overloads ( translation& t, const stock::text& suffix, int32_t place );

	operand suffixes_number ( translation& t, const piece& literal, const number_form& form, int32_t place );

	operand suffixes_string ( translation& t );

	operand suffixes_character ( translation& t );

}