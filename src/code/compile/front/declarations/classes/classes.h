#pragma once

#include "code/compile/front/unit/unit.h"
#include "code/compile/front/declarations/declarators/declarators.h"
#include "code/compile/front/declarations/specifiers/specifiers.h"

#define DECLARATIONS_NAMELESS "(nameless)"

namespace code {

	int32_t declarations_record ( translation& t, specifiers& given );

	void declarations_record_body ( translation& t, int32_t record_index );

	int32_t declarations_record_whole ( translation& t, specifiers& given, int32_t record_index, int32_t marks_first );

	void declarations_record_later ( translation& t, int32_t record_index, int32_t marks_first );

	int32_t declarations_record_outside ( translation& t, specifiers& given, int32_t record_index, int32_t marks_first );

	int32_t declarations_lambda_record ( translation& t, int32_t owner );

}