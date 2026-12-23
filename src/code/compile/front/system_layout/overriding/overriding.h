#pragma once

#include "code/compile/front/unit/unit.h"

#define OVERRIDING_REFUSED "this function overrides one of a base and returns something the base's result cannot be made from"

namespace code {

	struct inside_part {

		int32_t record = -1;
		int64_t offset = 0;

	};

	struct overrider {

		int32_t function = -1;
		inside_part part;

	};

	struct whole_layout {

		int32_t record = -1;
		int64_t start = 0;

	};

	struct returned_move {

		int64_t offset = 0;
		int32_t vbase = -1;
		int32_t from = -1;

	};

	bool overriding_same ( const translation& t, int32_t a, int32_t b );

	bool overriding_returns ( translation& t, int32_t function_index, int32_t overridden, returned_move& out );

	int32_t overriding_in_bases ( const translation& t, int32_t record_index, int32_t function_index );

	void overriding_slots ( translation& t, int32_t record_index );

	void overriding_order ( translation& t, int32_t record_index );

	void overriding_slot ( translation& t, int32_t record_index, int32_t function_index, stock::list < int32_t >& slots );

	int64_t overriding_base_offset ( const translation& t, const whole_layout& whole, const inside_part& part, int32_t b );

	bool overriding_contains ( const translation& t, const whole_layout& whole, const inside_part& outer, const inside_part& inner );

	void overriding_candidates ( const translation& t, const whole_layout& whole, const inside_part& at, const overrider& aimed, stock::list < overrider >& out );

	overrider overriding_final ( const translation& t, const whole_layout& whole, int32_t record_index, const overrider& aimed, bool& tied );

}