#pragma once

#include "stock/essentials/integers/integers.h"

namespace stock {

	enum class syllable_part : uint8_t {

		NONE,
		CONSONANT,
		HOLDER,
		VOWEL,
		VOWEL_SIGN,
		HALANT,
		KILLER,
		STACKER,
		NUKTA,
		MEDIAL,
		SUBJOINED,
		FINAL,
		REPHA,
		BINDU,
		VISARGA,
		TONE,
		SYMBOL,
		NUMBER,
		JOINER,
		NON_JOINER

	};

	enum class syllable_side : uint8_t {

		NONE,
		RIGHT,
		LEFT,
		WRITTEN_LEFT,
		LEFT_RIGHT,
		TOP,
		BOTTOM,
		TOP_BOTTOM,
		TOP_RIGHT,
		TOP_LEFT,
		TOP_LEFT_RIGHT,
		BOTTOM_LEFT,
		BOTTOM_RIGHT,
		TOP_BOTTOM_RIGHT,
		TOP_BOTTOM_LEFT,
		OVER

	};

	int32_t syllable_span_of ( uint32_t code );

	syllable_part syllable_part_of ( uint32_t code );

	syllable_side syllable_side_of ( uint32_t code );

}