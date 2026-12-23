#pragma once

#include "code/compile/front/unit/unit.h"
#include "code/compile/front/declarations/declarators/declarators.h"
#include "code/compile/front/declarations/specifiers/specifiers.h"

namespace code {

	int32_t declarations_constant_type ( translation& t, int32_t type );

	int32_t declarations_deduce ( translation& t, int32_t declared, bool constant );

	bool declarations_same_but_length ( const translation& t, int32_t before, int32_t now );

	void declarations_learn ( translation& t, int32_t variable_index, bool constant );

	void declarations_alias_align ( translation& t, int32_t symbol, const specifiers& given, const declarator& named );

	void declarations_mark ( translation& t, int32_t symbol, const specifiers& given, const declarator& named );

	void declarations_global ( translation& t, const specifiers& given, declarator& named );

}