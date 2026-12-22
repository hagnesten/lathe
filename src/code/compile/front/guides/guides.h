#pragma once

#include "code/compile/front/declarations/declarators/declarators.h"
#include "code/compile/front/declarations/specifiers/specifiers.h"

namespace code {

	int32_t guides_named ( const translation& t );

	bool guides_declarator ( translation& t, specifiers& given, declarator& named );

	void guides_declaration ( translation& t );

	int32_t guides_add ( translation& t, const stock::list < template_parameter >& parameters, const token_span& needs );

	int32_t guides_class ( translation& t, int32_t type );

	void guides_aliases ( translation& t, int32_t class_template );

	void guides_scan ( translation& t, int32_t class_template );

	int32_t guides_built ( translation& t, int32_t template_index, int32_t class_template, const stock::list < operand >& arguments, int32_t place );

	int32_t guides_fields ( translation& t, int32_t class_template, const stock::list < operand >& arguments, int32_t place );

	int32_t guides_choose ( translation& t, int32_t type, const stock::list < operand >& arguments, bool braced, int32_t place );

	int32_t guides_ahead ( translation& t, int32_t type, int32_t place );

}