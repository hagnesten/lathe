#pragma once

#include "stock/essentials/integers/integers.h"
#include "os/devices/pads/pad_state/pad_state.h"

#define PAD_REST_LENGTH 1000000000ll
#define PAD_REST_REPORTS 16
#define PAD_REST_TURN_SPREAD 0.02f
#define PAD_REST_PUSH_SPREAD 0.4f
#define PAD_REST_MOST 0.1f

namespace os {

	struct pad_rest {

		float least [ 6 ] = { };
		float most [ 6 ] = { };
		double sums [ 3 ] = { };
		float bias [ 3 ] = { };
		int32_t reports = 0;
		int64_t since = 0;

	};

	void pad_rest_correct ( pad_rest& of, int64_t time, pad_state& state );

	bool pad_rest_moved ( const pad_rest& of );

	void pad_rest_learn ( pad_rest& of );

}