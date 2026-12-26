#pragma once
#include "code/compile/front/declarations/declarators/declarators.h"
#include "code/compile/front/declarations/specifiers/specifiers.h"

namespace code {

	void declarations_field ( translation& t, const specifiers& given, declarator& named, int32_t record_index );

	void declarations_friend ( translation& t, specifiers& given );

	void declarations_anonymous ( translation& t, int32_t record_index, int32_t type, int32_t place );

	void declarations_anonymous_local ( translation& t, int32_t type );

	bool declarations_is_anonymous ( translation& t, const specifiers& given );

	void declarations_anonymous_static ( translation& t, const specifiers& given, void ( *declare ) ( translation& t, const specifiers& given, declarator& named ) );

	void declarations_twice ( translation& t, int32_t name, int32_t place );

	bool declarations_unsure ( const translation& t, int32_t first, int32_t end );

	bool declarations_base ( translation& t, int32_t record_index );

	bool declarations_each ( translation& t, int32_t holder, bool ( *read_one ) ( translation& t, int32_t holder ) );

}