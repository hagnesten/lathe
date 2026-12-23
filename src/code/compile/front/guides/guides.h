#pragma once

#include "code/compile/front/declarations/declarators/declarators.h"
#include "code/compile/front/declarations/specifiers/specifiers.h"

namespace code {

	enum class guides_form : uint8_t {

		VALUES,
		BRACED,
		LIST

	};

	struct guides_wanted {

		int32_t class_template = -1;
		int32_t alias = -1;
		stock::list < template_argument > pattern;

	};

	int32_t guides_named ( const translation& t );

	bool guides_from_constructor ( const translation& t, int32_t class_template, int32_t at );

	bool guides_declarator ( translation& t, specifiers& given, declarator& named );

	void guides_declaration ( translation& t );

	int32_t guides_add ( translation& t, const stock::list < template_parameter >& parameters, const token_span& needs );

	int32_t guides_class ( translation& t, int32_t type );

	void guides_aliases ( translation& t, int32_t class_template );

	void guides_scan ( translation& t, int32_t class_template );

	void guides_arguments ( const translation& t, int32_t type, int32_t& class_template, stock::list < template_argument >& out );

	int32_t guides_aliased ( translation& t, int32_t alias, stock::list < template_argument >& pattern );

	int32_t guides_through ( translation& t, int32_t alias, const stock::list < template_argument >& pattern, const stock::list < template_argument >& bound, const stock::list < uint8_t >& known, int32_t place );

	int32_t guides_whole ( translation& t, const guides_wanted& wanted, stock::list < template_argument >& bound, stock::list < uint8_t >& known, int32_t place );

	int32_t guides_built ( translation& t, int32_t template_index, const guides_wanted& wanted, const stock::list < operand >& arguments, int32_t place );

	bool guides_bases ( translation& t, int32_t first, const stock::list < operand >& arguments, int32_t& next, stock::list < template_argument >& bound, stock::list < uint8_t >& known );

	int32_t guides_fields ( translation& t, const guides_wanted& wanted, const stock::list < operand >& arguments, int32_t place );

	bool guides_copies ( translation& t, int32_t class_template, const stock::list < operand >& arguments );

	int32_t guides_result ( translation& t, const guides_wanted& wanted, int32_t type, int32_t place );

	int32_t guides_choose ( translation& t, int32_t type, const stock::list < operand >& arguments, guides_form form, int32_t place );

	int32_t guides_ahead ( translation& t, int32_t type, int32_t place );

}