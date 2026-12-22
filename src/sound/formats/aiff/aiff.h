#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/strings/text/text.h"
#include "sound/sources/clip/clip.h"

#define AIFF_FRAMES_MOST 0x7FFFFFFF
#define AIFF_LOOP_ONWARD 1u

namespace sound {

	enum class aiff_coding : int32_t {

		NONE,
		WHOLE,
		WHOLE_LITTLE,
		FLOAT,
		A_LAW,
		MU_LAW,
		APPLE

	};

	struct aiff_format {

		aiff_coding coding = aiff_coding::NONE;
		int32_t channels = 0;
		int32_t sample_rate = 0;
		int32_t width = 0;
		int64_t frames = 0;

	};

	constexpr uint32_t aiff_code ( const char ( &letters ) [ 5 ] ) {

		return static_cast < uint32_t > ( letters [ 0 ] ) << 24 | static_cast < uint32_t > ( letters [ 1 ] ) << 16 | static_cast < uint32_t > ( letters [ 2 ] ) << 8 | static_cast < uint32_t > ( letters [ 3 ] );

	}

	bool aiff_is ( const uint8_t* bytes, int64_t size );

	bool aiff_describe ( const uint8_t* at, int64_t size, bool compressed, aiff_format& out );

	int32_t aiff_rate ( const uint8_t* at );

	bool aiff_mark ( const uint8_t* marks, int64_t size, int32_t wanted, int32_t& frame );

	void aiff_loop ( const uint8_t* instrument, const uint8_t* marks, int64_t marks_size, clip& out );

	float aiff_sample ( const uint8_t* at, const aiff_format& format );

	bool aiff_read ( const uint8_t* bytes, int64_t size, clip& out, stock::text& why );

}