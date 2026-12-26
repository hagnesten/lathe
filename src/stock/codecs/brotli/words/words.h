#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"

#define BROTLI_WORDS_ROWS 478
#define BROTLI_WORDS_BYTES 122784
#define BROTLI_WORDS_SHORTEST 4
#define BROTLI_WORDS_LONGEST 24
#define BROTLI_FORMS 121
#define BROTLI_FORM_CAPITAL 10
#define BROTLI_FORM_CAPITALS 11
#define BROTLI_WORD_MOST 64

namespace stock {

	struct brotli_form {

		const char* before;
		int32_t change;
		const char* after;

	};

	extern const uint8_t brotli_words_bits [ BROTLI_WORDS_LONGEST + 1 ];

	extern const brotli_form brotli_forms [ BROTLI_FORMS ];

	extern const char* const brotli_words_packed [ BROTLI_WORDS_ROWS ];

	bool brotli_words_open ( list < uint8_t >& out );

	int32_t brotli_capital ( uint8_t* at, int32_t left );

	int32_t brotli_word ( const list < uint8_t >& words, int32_t length, int64_t id, uint8_t* out );

}