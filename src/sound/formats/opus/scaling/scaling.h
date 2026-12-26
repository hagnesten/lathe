#pragma once

#include "stock/essentials/integers/integers.h"

namespace sound {

	constexpr int32_t opus_scale ( int32_t value, int32_t by ) {

		return static_cast < int32_t > ( static_cast < int64_t > ( value ) * by >> 16 );

	}

	constexpr int32_t opus_add ( int32_t a, int32_t b ) {

		return static_cast < int32_t > ( static_cast < uint32_t > ( a ) + static_cast < uint32_t > ( b ) );

	}

	constexpr int32_t opus_multiply ( int32_t a, int32_t b ) {

		return static_cast < int32_t > ( static_cast < uint32_t > ( a ) * static_cast < uint32_t > ( b ) );

	}

	constexpr int32_t opus_shift ( int32_t value, int32_t by ) {

		return static_cast < int32_t > ( static_cast < uint32_t > ( value ) << by );

	}

	constexpr int32_t opus_round ( int64_t value, int32_t by ) {

		return static_cast < int32_t > ( ( ( value >> ( by - 1 ) ) + 1 ) >> 1 );

	}

	constexpr int16_t opus_clip ( int32_t value ) {

		return static_cast < int16_t > ( value > 32767 ? 32767 : value < -32768 ? -32768 : value );

	}

	int32_t opus_limited ( int32_t value, int32_t by );

	int32_t opus_seventh ( int32_t value, int32_t& zeros );

	int32_t opus_power ( int32_t value );

	int32_t opus_root ( int32_t value );

	int32_t opus_over ( int32_t value, int32_t bits );

	int32_t opus_divide ( int32_t value, int32_t by, int32_t bits );

}