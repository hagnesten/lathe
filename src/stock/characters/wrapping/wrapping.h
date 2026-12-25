#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"

namespace stock {

	enum class wrap_kind : uint8_t {

		UNKNOWN,
		MUST,
		RETURN,
		NEW_LINE,
		NEXT_LINE,
		SPACE,
		ZERO_SPACE,
		WORD_JOINER,
		GLUE,
		JOINER,
		COMBINING,
		LETTER,
		HEBREW,
		NUMBER,
		OPENING,
		CLOSING,
		CLOSING_ROUND,
		QUOTE,
		NO_START,
		EXCLAMATION,
		SLASH,
		INFIX,
		PREFIX,
		POSTFIX,
		AFTER,
		BEFORE,
		HYPHEN,
		BOTH,
		OBJECT,
		INSEPARABLE,
		IDEOGRAPH,
		PICTURE_BASE,
		PICTURE_MODIFIER,
		SYLLABLE_OPEN,
		SYLLABLE_CLOSED,
		LEAD,
		VOWEL,
		TAIL,
		FLAG,
		AKSARA,
		AKSARA_PREFIX,
		AKSARA_START,
		VIRAMA_FINAL,
		VIRAMA,
		SOUTH_EAST,
		SURROGATE,
		AMBIGUOUS,
		SMALL_KANA,
		COUNT

	};

	enum class wrap_place : uint8_t {

		NEVER,
		MAY,
		MUST

	};

	struct wrap_unit {

		uint32_t code = 0;
		int32_t first = 0;
		wrap_kind kind = wrap_kind::LETTER;
		uint8_t quote = 0;
		bool wide = false;
		bool joined = false;

	};

	struct wrap_spot {

		const list < wrap_unit >& units;
		int32_t at = 0;
		int32_t solid = 0;
		int32_t flags = 0;

		wrap_kind kind ( int32_t place ) const;

		bool wide ( int32_t place ) const;

	};

	wrap_kind wrapping_kind ( uint32_t code );

	void wrapping_units ( const uint32_t* codes, int32_t count, list < wrap_unit >& out );

	bool wrapping_holds_quote ( const wrap_spot& spot );

	bool wrapping_holds_number ( const wrap_spot& spot );

	bool wrapping_holds_letters ( const wrap_spot& spot );

	wrap_place wrapping_between ( const wrap_spot& spot );

	void wrapping_find ( const uint32_t* codes, int32_t count, list < wrap_place >& out );

}