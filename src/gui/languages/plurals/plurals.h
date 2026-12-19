#pragma once

#include "stock/essentials/integers/integers.h"

#define PLURALS_ZERO 0
#define PLURALS_ONE 1
#define PLURALS_TWO 2
#define PLURALS_FEW 3
#define PLURALS_MANY 4
#define PLURALS_OTHER 5
#define PLURALS_FORMS 6
#define PLURALS_ONE_OTHER 0
#define PLURALS_ZERO_ONE 1
#define PLURALS_NONE 2
#define PLURALS_EAST_SLAVIC 3
#define PLURALS_POLISH 4
#define PLURALS_CZECH 5
#define PLURALS_ARABIC 6
#define PLURALS_RULES 7

namespace gui {

	int32_t plurals_rule ( const char* code );

	bool plurals_matches ( const char* code, const char* language );

	int32_t plurals_form ( int32_t rule, int64_t count );

	int32_t plurals_named ( const char* name );

	const char* plurals_name ( int32_t form );

}