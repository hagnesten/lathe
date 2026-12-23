#pragma once

#include "code/compile/front/unit/unit.h"
#include "code/compile/front/declarations/specifiers/specifiers.h"

namespace code {

	int32_t declarations_enum ( translation& t, specifiers& given );

	void declarations_enum_range ( translation& t, int32_t index, int64_t lowest, uint64_t highest );

	void declarations_enum_packed ( translation& t, int32_t index, int64_t lowest, uint64_t highest );

}