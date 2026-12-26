#pragma once

#include "code/compile/front/unit/unit.h"

#define SUFFIXES_OPERATOR "operator\"\""
#define SUFFIXES_REAL_COUNT 7

namespace code {

	struct suffix_kind {

		const char* suffix = "";
		type_kind kind = type_kind::NONE;

	};

	stock::text suffixes_of ( const piece& literal );

	int32_t suffixes_operator_name ( translation& t );

	bool suffixes_takes ( const translation& t, int32_t symbol, type_kind kind );

	bool suffixes_takes_text ( translation& t, int32_t symbol, const template_argument& text, int32_t place );

	operand suffixes_overloads ( translation& t, const stock::text& suffix, int32_t place );

	type_kind suffixes_real ( const translation& t, const stock::text& suffix );

	operand suffixes_number ( translation& t, const piece& literal, const number_form& form, int32_t place );

	operand suffixes_string ( translation& t );

	operand suffixes_character ( translation& t );

}