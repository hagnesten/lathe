#pragma once

#include "stock/essentials/integers/integers.h"
#include "sound/formats/mp3/codes/codes.h"
#include "sound/formats/mp3/frames/frames.h"

#define MP3_POWERS 8207
#define MP3_LONG_BANDS 22
#define MP3_SHORT_BANDS 13
#define MP3_NO_PLACE -1
#define MP3_SOFT_LINES 8

namespace sound {

	struct mp3_scales {

		int32_t longs [ MP3_LONG_BANDS ] = { };
		int32_t shorts [ MP3_SHORT_BANDS ] [ 3 ] = { };
		int32_t long_places [ MP3_LONG_BANDS ] = { };
		int32_t short_places [ MP3_SHORT_BANDS ] [ 3 ] = { };

	};

	struct mp3_spectrum {

		mp3_scales scales;
		float lines [ MP3_LINES ] = { };
		int32_t used = 0;

	};

	struct mp3_tables {

		mp3_codes codes;
		float powers [ MP3_POWERS ] = { };
		float soft [ MP3_SOFT_LINES ] [ 2 ] = { };

	};

	void mp3_tables_make ( mp3_tables& out );

	void mp3_scales_read ( bit_reader& from, const mp3_part& part, uint32_t shared, mp3_scales& into );

	void mp3_scales_read_halved ( bit_reader& from, mp3_part& part, bool second, mp3_scales& into );

	void mp3_lines_read ( const mp3_tables& tables, bit_reader& from, int64_t end, const mp3_part& part, mp3_spectrum& into );

	void mp3_lines_scale ( const mp3_frame& frame, const mp3_part& part, mp3_spectrum& into );

	void mp3_lines_join ( const mp3_frame& frame, const mp3_part& part, mp3_spectrum& left, mp3_spectrum& right );

	void mp3_lines_place ( const mp3_frame& frame, const mp3_part& part, int32_t place, float* left, float* right, int32_t count );

	void mp3_lines_order ( const mp3_frame& frame, const mp3_part& part, mp3_spectrum& into );

	void mp3_lines_soften ( const mp3_tables& tables, const mp3_part& part, mp3_spectrum& into );

	int32_t mp3_lines_long ( const mp3_frame& frame, const mp3_part& part );

}