#pragma once

#include "stock/essentials/integers/integers.h"

#define SPELLING_RULES 192
#define SPOKEN_WORDS 112

namespace sound {

	struct spelling_rule {

		const char* before;
		const char* letters;
		const char* after;
		const char* phones;

	};

	struct spoken_word {

		const char* word;
		const char* phones;

	};

	extern const spelling_rule spelling_rules [ SPELLING_RULES ];

	extern const spoken_word spoken_words [ SPOKEN_WORDS ];

}