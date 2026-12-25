#pragma once

#include "stock/essentials/integers/integers.h"

namespace stock {

	enum class character_join : uint8_t {

		OTHER,
		RETURN,
		NEW_LINE,
		CONTROL,
		EXTEND,
		JOINER,
		FLAG,
		PREPEND,
		SPACING,
		LEAD,
		VOWEL,
		TAIL,
		LEAD_VOWEL,
		LEAD_VOWEL_TAIL

	};

	struct joining_state {

		character_join last = character_join::OTHER;
		int32_t flags = 0;
		bool picture = false;
		bool picture_joined = false;
		bool consonant = false;
		bool linked = false;
		bool started = false;

	};

	bool joining_splits ( const joining_state& state, uint32_t code );

	void joining_take ( joining_state& state, uint32_t code );

	int32_t joining_next ( const char* letters, int32_t amount, int32_t at );

	int32_t joining_before ( const char* letters, int32_t amount, int32_t at );

	int32_t joining_count ( const char* letters, int32_t amount );

}