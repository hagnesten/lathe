#pragma once

#include "code/compile/front/unit/unit.h"
#include "code/compile/front/reader/reader.h"

namespace code {

	struct specifiers {

		int32_t type = 0;
		uint8_t qualifiers = 0;
		int32_t alias_align = 0;

		attribute_set marks;

		bool is_typedef = false;
		bool is_inline = false;
		bool is_constexpr = false;
		bool is_consteval = false;
		bool is_constinit = false;
		bool is_static = false;
		bool is_extern = false;
		bool is_extern_c = false;
		bool is_friend = false;
		int32_t friend_scope = -1;
		bool is_mutable = false;
		bool is_virtual = false;
		bool is_explicit = false;
		bool is_member = false;
		bool is_thread_local = false;
		bool defined_type = false;
		int32_t place = 0;

	};

	bool declarations_explicit ( translation& t, specifiers& out );

	bool declarations_specifiers ( translation& t, specifiers& out );

}