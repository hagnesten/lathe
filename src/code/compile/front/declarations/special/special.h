#pragma once

#include "code/compile/front/unit/unit.h"
#include "code/compile/front/declarations/declarators/declarators.h"
#include "code/compile/front/declarations/specifiers/specifiers.h"

#define DECLARATIONS_CONSTRUCTOR "(constructor)"
#define DECLARATIONS_DESTRUCTOR "(destructor)"

namespace code {

	void declarations_special ( translation& t, uint32_t kind, int32_t record_index, int32_t scope, specifiers& given );

	uint32_t declarations_special_find ( translation& t, specifiers& given, int32_t& record_index, int32_t& scope );

	bool declarations_special_declarator ( translation& t, uint32_t kind, int32_t scope, declarator& named );

	bool declarations_signature ( translation& t, specifiers& given, declarator& named );

	int32_t declarations_special_owner ( translation& t, bool& destructor, int32_t& name_at );

	bool declarations_special_words ( translation& t, specifiers& given );

	bool declarations_is_conversion ( const translation& t, int32_t at );

	int32_t declarations_conversion_type ( translation& t );

	int32_t declarations_conversion_name ( translation& t, int32_t type );

	void declarations_skip_initializers ( translation& t );

}