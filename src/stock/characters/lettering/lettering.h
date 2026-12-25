#pragma once

#include "stock/containers/list/list.h"
#include "stock/essentials/integers/integers.h"
#include "stock/strings/text/text.h"

namespace stock {

	enum class lettering_rules : uint8_t {

		COMMON,
		TURKISH,
		LITHUANIAN,
		GREEK

	};

	lettering_rules lettering_of ( const char* language );

	void lettering_read ( const text& words, list < uint32_t >& out );

	text lettering_write ( const list < uint32_t >& codes );

	bool lettering_has_case ( uint32_t code );

	bool lettering_is_skipped ( uint32_t code );

	bool lettering_ends_word ( const list < uint32_t >& codes, int32_t at );

	bool lettering_above_follows ( const list < uint32_t >& codes, int32_t at );

	bool lettering_dot_follows ( const list < uint32_t >& codes, int32_t at );

	bool lettering_is_dotted ( uint32_t code );

	bool lettering_is_greek ( uint32_t code );

	bool lettering_is_greek_accent ( uint32_t code );

	bool lettering_is_greek_vowel ( uint32_t code );

	void lettering_capital ( uint32_t code, list < uint32_t >& out );

	void lettering_greek ( const list < uint32_t >& codes, list < uint32_t >& out );

	text text_upper_in ( const text& words, const char* language );

	text text_lower_in ( const text& words, const char* language );

}