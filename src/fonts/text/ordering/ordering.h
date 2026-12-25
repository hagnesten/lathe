#pragma once

#include "stock/essentials/integers/integers.h"

#define ORDERING_KNOWN 9

namespace fonts {

	enum class letter_place : uint8_t {

		REPHA,
		LEFT_SIGN,
		BEFORE,
		BASE,
		AFTER_MAIN,
		BEFORE_BELOW,
		BELOW,
		AFTER_BELOW,
		BEFORE_POST,
		POST,
		AFTER_POST,
		MARKS

	};

	enum class order_way : uint8_t {

		NONE,
		INDIAN,
		STACKED,
		THAI

	};

	struct order_rules {

		uint32_t script = 0;
		uint32_t newer = 0;
		uint32_t halant = 0;
		uint32_t ra = 0;
		letter_place repha = letter_place::AFTER_POST;
		letter_place top = letter_place::AFTER_BELOW;
		letter_place bottom = letter_place::AFTER_BELOW;
		letter_place right = letter_place::AFTER_POST;
		uint32_t late_first = 0;
		uint32_t late_last = 0;
		bool below_first = true;
		bool repha_joined = false;
		bool signs_near = false;

	};

	extern const order_rules ordering_known [ ORDERING_KNOWN ];

	const order_rules* ordering_rules ( uint32_t script );

	uint32_t ordering_newer ( uint32_t script );

	order_way ordering_way ( uint32_t script );

}