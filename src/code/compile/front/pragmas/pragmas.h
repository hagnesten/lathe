#pragma once
#include "code/compile/front/expand/expand.h"

#define PRAGMAS_HIDE_NEVER 0
#define PRAGMAS_HIDE_OVERRIDDEN 1
#define PRAGMAS_HIDE_ALWAYS 2

namespace code {

	void pragmas_layers ( expander& into, const piece& at, const piece* words, int32_t count, bool packs );

	int32_t pragmas_value ( const piece& one, bool packs );

	int32_t pragmas_at ( const expand_layers& layers, int32_t token, int32_t plain );

}