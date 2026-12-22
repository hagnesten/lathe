#pragma once

#include "tests/suite/suite.h"
#include "stock/containers/list/list.h"
#include "image/picture/picture.h"

#define JPEG_TESTS_BYTES 731

namespace tests {

	void jpeg_reads_a_baseline_picture ( check& report );

	void jpeg_refuses_what_it_cannot_read ( check& report );

	void jpeg_test_bytes ( stock::list < uint8_t >& out );

	void jpeg_test_picture ( image::picture& made, int32_t wide, int32_t high, image::layout form );

	int32_t jpeg_test_far ( const image::picture& a, const image::picture& b );

	void jpeg_progressive_and_baseline_give_the_same_picture ( check& report );

	void jpeg_decodes_close_to_the_source ( check& report );

	void jpeg_mixes_four_inks ( check& report );

	void jpeg_turns_by_the_camera_tag ( check& report );

	void jpeg_survives_damage ( check& report );

	void jpeg_tests ( suite& into );

}