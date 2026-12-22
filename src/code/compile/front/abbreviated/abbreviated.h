#pragma once

#include "code/compile/front/unit/unit.h"

#define ABBREVIATED_PREFIX "auto "

namespace code {

	bool abbreviated_word ( const piece& one );

	int32_t abbreviated_placeholder ( const translation& t, int32_t from, template_parameter& out );

	int32_t abbreviated_constrained ( const translation& t );

	bool abbreviated_parameters ( translation& t, int32_t open, stock::list < template_parameter >& into );

	bool abbreviated_ahead ( translation& t, stock::list < template_parameter >& into );

}