#pragma once

#include "tests/suite/suite.h"
#include "stock/containers/list/list.h"
#include "image/picture/picture.h"

namespace tests {

	uint32_t image_files_noise ( uint32_t& seed );

	void image_files_random ( image::picture& made, int32_t wide, int32_t high, image::layout form, uint32_t seed );

	bool image_files_pixel ( const image::picture& from, int32_t x, int32_t y, uint8_t red, uint8_t green, uint8_t blue, uint8_t alpha );

	void bmp_head ( stock::list < uint8_t >& into, int32_t info, int32_t wide, int32_t high, int32_t bits, uint32_t compression, int32_t colors, int32_t extra );

	void tga_head ( stock::list < uint8_t >& into, int32_t kind, int32_t map_first, int32_t map_length, int32_t map_bits, int32_t wide, int32_t high, int32_t bits, int32_t descriptor );

	typedef image::status ( *image_reader ) ( const uint8_t* data, int64_t size, image::picture& into );

	bool image_files_survive_damage ( const stock::list < uint8_t >& good, image_reader read, uint32_t seed );

	void bmp_reads_palette_depths ( check& report );

	void bmp_reads_true_color_and_bit_fields ( check& report );

	void bmp_reads_run_length_pixels ( check& report );

	void bmp_writes_and_reads_back ( check& report );

	void bmp_refuses_damaged_files ( check& report );

	void tga_reads_true_color_gray_and_both_origins ( check& report );

	void tga_reads_color_maps_and_run_length ( check& report );

	void tga_follows_the_extension_alpha_kind ( check& report );

	void tga_writes_and_reads_back ( check& report );

	void tga_refuses_damaged_files ( check& report );

	void hdr_writes_and_reads_back ( check& report );

	void hdr_reads_old_runs_and_bottom_up ( check& report );

	void hdr_refuses_damaged_files ( check& report );

	void image_files_tests ( suite& into );

}