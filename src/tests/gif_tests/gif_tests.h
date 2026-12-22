#pragma once

#include "tests/suite/suite.h"
#include "stock/containers/list/list.h"
#include "image/picture/picture.h"

namespace tests {

	void gif_head ( stock::list < uint8_t >& into, int32_t width, int32_t height, const uint8_t* palette, int32_t color_bits );

	void gif_control ( stock::list < uint8_t >& into, int32_t dispose, int32_t delay, int32_t transparent );

	void gif_image ( stock::list < uint8_t >& into, const int32_t place [ 4 ], bool interlaced, int32_t least, const uint8_t* stored, bool clears );

	void gif_pack ( const uint8_t* indices, int32_t count, int32_t least, bool clears, stock::list < uint8_t >& into );

	image::status gif_sheet ( const uint8_t* bytes, int64_t size, image::picture& into );

	void gif_shows_frames_over_each_other ( check& report );

	void gif_reads_full_code_tables ( check& report );

	void gif_reads_interlaced_rows ( check& report );

	void gif_becomes_an_animated_sheet ( check& report );

	void gif_survives_damage ( check& report );

	void gif_tests ( suite& into );

}