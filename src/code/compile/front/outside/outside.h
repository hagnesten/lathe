#pragma once

#include "code/compile/front/unit/unit.h"

namespace code {

	struct outside_owner {

		int32_t template_index = -1;
		int32_t pattern_first = -1;
		int32_t pattern_end = -1;
		int32_t nested = -1;

	};

	int32_t outside_name ( const translation& t, int32_t from );

	int32_t outside_skip_heads ( translation& t, int32_t from );

	int32_t outside_class ( translation& t, int32_t symbol, int32_t open );

	bool outside_mentions ( const translation& t, const stock::list < template_parameter >& parameters, int32_t from, int32_t end );

	outside_owner outside_find ( translation& t, const stock::list < template_parameter >& parameters, int32_t from );

	bool outside_checks ( const translation& t, int32_t from, int32_t end );

	void outside_skip ( translation& t );

	bool outside_member ( translation& t, const stock::list < template_parameter >& parameters );

	bool outside_specialization ( translation& t, const stock::list < template_parameter >& parameters, const token_span& needs );

	int32_t outside_partial ( translation& t, int32_t primary, int32_t index );

	bool outside_waits ( const translation& t, int32_t outside_index, int32_t record_index );

	void outside_nested ( translation& t, int32_t record_index );

	void outside_apply ( translation& t, int32_t outside_index, int32_t record_index );

}