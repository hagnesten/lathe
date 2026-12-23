#pragma once

#include "code/compile/front/unit/unit.h"

namespace code {

	int32_t concepts_find ( const translation& t, int32_t at, int32_t& after );

	int32_t concepts_skip_constraint ( translation& t, int32_t from );

	void concepts_define ( translation& t, const stock::list < template_parameter >& parameters );

	bool concepts_complete ( translation& t, const template_argument* arguments, int32_t count );

	bool concepts_satisfied ( translation& t, int32_t concept_index, const template_argument* arguments, int32_t count );

	bool concepts_any ( translation& t, int32_t end );

	bool concepts_all ( translation& t, int32_t end );

	bool concepts_one ( translation& t, int32_t end );

	bool concepts_check ( translation& t, const token_span& needs, int32_t bindings, int32_t parameters_first );

	bool concepts_template_holds ( translation& t, int32_t template_index, const template_argument* arguments, int32_t count, int32_t place );

	bool concepts_same ( const translation& t, const token_span& a, const token_span& b );

	bool concepts_function_holds ( translation& t, int32_t function_index );

	operand concepts_requires ( translation& t );

	bool concepts_type_holds ( translation& t, int32_t type );

	bool concepts_requirement ( translation& t, int32_t end );

}