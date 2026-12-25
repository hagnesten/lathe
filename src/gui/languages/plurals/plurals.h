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
#define PLURALS_SOUTH_SLAVIC 7
#define PLURALS_SLOVENIAN 8
#define PLURALS_LITHUANIAN 9
#define PLURALS_LATVIAN 10
#define PLURALS_ROMANIAN 11
#define PLURALS_HEBREW 12
#define PLURALS_FRENCH 13
#define PLURALS_SPANISH 14
#define PLURALS_ICELANDIC 15
#define PLURALS_RULES 16
#define PLURALS_LANGUAGES 43
#define PLURALS_MILLION 1000000

namespace gui {

	struct plural_language {

		const char* code = "";
		int32_t rule = PLURALS_ONE_OTHER;

	};

	extern const plural_language plurals_languages [ PLURALS_LANGUAGES ];

	int32_t plurals_rule ( const char* code );

	bool plurals_matches ( const char* code, const char* language );

	int32_t plurals_form ( int32_t rule, int64_t count );

	int32_t plurals_named ( const char* name );

	const char* plurals_name ( int32_t form );

}