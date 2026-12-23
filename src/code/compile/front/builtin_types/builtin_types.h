#pragma once

#include "code/compile/front/unit/unit.h"

#define BUILTIN_TYPES_LONGEST 1048576

namespace code {

	bool builtin_types_changes ( const translation& t );

	bool builtin_types_named ( const translation& t );

	int32_t builtin_types_read ( translation& t );

	int32_t builtin_types_typeof ( translation& t );

	int32_t builtin_types_changed ( translation& t );

	int32_t builtin_types_decayed ( translation& t, int32_t type );

	int32_t builtin_types_referring ( translation& t, int32_t type, bool rvalue );

	bool builtin_types_plain_function ( const translation& t, int32_t type );

	int32_t builtin_types_underlying ( translation& t );

	int32_t builtin_types_element ( translation& t, const stock::list < template_argument >& given, int32_t place );

	int32_t builtin_types_sequence ( translation& t, const stock::list < template_argument >& given, int32_t place );

}