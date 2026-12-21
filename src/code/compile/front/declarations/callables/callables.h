#pragma once

#include "code/compile/front/unit/unit.h"
#include "code/compile/front/declarations/declarators/declarators.h"
#include "code/compile/front/declarations/specifiers/specifiers.h"

namespace code {

	int32_t declarations_function ( translation& t, const specifiers& given, declarator& named, int32_t record_index );

	int32_t declarations_find_function ( translation& t, int32_t scope, int32_t name, int32_t type, bool member_const );

}