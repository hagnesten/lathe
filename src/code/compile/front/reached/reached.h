#pragma once

#include "code/compile/front/unit/unit.h"

namespace code {

	struct reached_space {

		int32_t scope = -1;
		int32_t seen_from = -1;

	};

	int32_t reached_common ( const translation& t, int32_t from, int32_t scope );

	void reached_open ( const translation& t, int32_t from, int32_t scope, stock::list < reached_space >& out );

	void reached_inside ( const translation& t, int32_t scope, int32_t name, stock::list < int32_t >& passed, stock::list < int32_t >& out );

	void reached_around ( const translation& t, int32_t from, int32_t name, stock::list < int32_t >& out );

	stock::list < int32_t > reached_heads ( const translation& t, const operand& overloads );

}