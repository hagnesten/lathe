#pragma once

#include "stock/essentials/integers/integers.h"

#define OPUS_RAISE_WAIT 8
#define OPUS_RAISE_REACH 8

namespace sound {

	struct opus_raise {

		int32_t rate = 0;
		int32_t turns [ 6 ] = { };
		int16_t waiting [ OPUS_RAISE_WAIT ] = { };
		int16_t past [ OPUS_RAISE_REACH ] = { };

	};

	void opus_raise_open ( opus_raise& to, int32_t rate );

	int16_t opus_raise_turn ( int32_t* turns, int32_t value, const int32_t* by );

	void opus_raise_run ( opus_raise& of, const int16_t* in, int32_t count, float* out );

}