#pragma once

#include "code/compile/front/unit/unit.h"
#include "code/compile/front/declarations/specifiers/specifiers.h"

#define DECLARATIONS_CONSTRUCTOR "(constructor)"
#define DECLARATIONS_DESTRUCTOR "(destructor)"

namespace code {

	int32_t declarations_special ( translation& t, int32_t record_index, int32_t qualified_scope, bool destructor, specifiers& given );

	int32_t declarations_special_owner ( translation& t, bool& destructor, int32_t& name_at );

	bool declarations_special_words ( translation& t, specifiers& given );

	bool declarations_is_conversion ( const translation& t, int32_t at );

	int32_t declarations_conversion_type ( translation& t );

	int32_t declarations_conversion_name ( translation& t, int32_t type );

	int32_t declarations_conversion ( translation& t, int32_t record_index, int32_t qualified_scope, const specifiers& given );

	void declarations_skip_initializers ( translation& t );

}