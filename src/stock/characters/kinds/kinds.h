#pragma once

#include "stock/essentials/integers/integers.h"

#define CHARACTERS_LAST 0x10FFFFu
#define CHARACTERS_SHIFT 7
#define CHARACTERS_BLOCK 128
#define CHARACTERS_WIDE 1
#define CHARACTERS_PICTURE 2
#define CHARACTERS_MIRRORED 4
#define CHARACTERS_CONSONANT 8
#define CHARACTERS_LINKER 16
#define CHARACTERS_EXTENDER 32

namespace stock {

	enum class character_kind : uint8_t {

		UNASSIGNED,
		UPPER_LETTER,
		LOWER_LETTER,
		TITLE_LETTER,
		MODIFIER_LETTER,
		OTHER_LETTER,
		MARK,
		SPACING_MARK,
		ENCLOSING_MARK,
		DIGIT,
		LETTER_NUMBER,
		OTHER_NUMBER,
		CONNECTOR,
		DASH,
		OPENING,
		CLOSING,
		OPENING_QUOTE,
		CLOSING_QUOTE,
		OTHER_PUNCTUATION,
		MATH_SIGN,
		CURRENCY_SIGN,
		MODIFIER_SIGN,
		OTHER_SIGN,
		SPACE,
		LINE_SEPARATOR,
		PARAGRAPH_SEPARATOR,
		CONTROL,
		FORMAT,
		SURROGATE,
		PRIVATE

	};

	struct character_facts {

		uint8_t kind = 0;
		uint8_t side = 0;
		uint8_t breaks = 0;
		uint8_t joins = 0;
		uint8_t stacking = 0;
		uint8_t flags = 0;

	};

	const character_facts& character_of ( uint32_t code );

	character_kind character_kind_of ( uint32_t code );

	bool character_is_letter ( uint32_t code );

	bool character_is_digit ( uint32_t code );

	bool character_is_space ( uint32_t code );

	bool character_is_mark ( uint32_t code );

}