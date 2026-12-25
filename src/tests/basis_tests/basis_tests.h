#pragma once
#include "tests/suite/suite.h"
#include "stock/containers/list/list.h"
#include "image/picture/picture.h"

#define BASIS_TEST_ENDS 37
#define BASIS_TEST_PICKS 90
#define BASIS_TEST_RECENT 16

namespace tests {

	struct basis_putting {

		stock::list < uint8_t > bytes;
		int32_t used = 0;

		void put ( uint32_t value, int32_t count );

		void put_code ( int32_t symbol, int32_t symbols );

		void put_codes ( int32_t symbols );

		void put_long ( uint32_t value, int32_t bits );

	};

	struct basis_drawing {

		uint32_t state = 1;
		stock::list < uint8_t > ends;
		stock::list < uint32_t > picks;
		stock::list < uint8_t > shared;
		stock::list < uint8_t > slice;
		stock::list < int32_t > end_of;
		stock::list < int32_t > pick_of;
		int32_t back = 0;
		int32_t first = 0;
		int32_t apart = 0;

		int32_t draw ( int32_t below );

	};

	int32_t basis_code_bits ( int32_t symbols );

	void basis_colors_draw ( basis_drawing& drawing );

	void basis_books_put ( basis_drawing& drawing, int32_t slices, const int32_t* starts, const int32_t* sizes, int32_t frames = 1 );

	void basis_frames_put ( basis_drawing& drawing, int32_t across, int32_t down, int32_t slices, int32_t frames );

	void basis_file_moves ( stock::list < uint8_t >& file, int32_t frames, uint32_t every, uint32_t second );

	image::status basis_moving_read ( const uint8_t* data, int64_t size, image::picture& into );

	void basis_slice_put ( basis_drawing& drawing, int32_t across, int32_t down );

	void basis_file_put ( stock::list < uint8_t >& into, int32_t width, int32_t height, int32_t model, int32_t channel, const stock::list < uint8_t >& shared, const stock::list < uint8_t >& level );

	int32_t basis_expected ( const basis_drawing& drawing, int32_t across, int32_t x, int32_t y, int32_t channel );

	void uastc_reads_the_published_blocks ( check& report );

	void uastc_anchors_match_the_published_ones ( check& report );

	void ktx_reads_uastc ( check& report );

	void ktx_reads_etc1s ( check& report );

	void ktx_basis_survives_damage ( check& report );

	void ktx_moves_in_etc1s ( check& report );

	void ktx_moves_in_blocks ( check& report );

	void ktx_moving_survives_damage ( check& report );

	void ktx_moving_opens_as_a_sprite ( check& report );

	void basis_tests ( suite& into );

}