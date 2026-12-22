#pragma once

#include "tests/suite/suite.h"
#include "tests/webp_tools/webp_tools.h"
#include "image/picture/picture.h"
#include "image/webp/guessing/guessing.h"

namespace tests {

	bool webp_shows ( const image::picture& read, const uint32_t* colors );

	image::status webp_sheet ( const uint8_t* bytes, int64_t size, image::picture& into );

	void webp_square_put ( webp_coins& into, bool skipped, image::webp_mode mode );

	void webp_step_put ( webp_coins& into );

	void webp_reads_pixels_and_copies ( check& report );

	void webp_undoes_what_a_writer_did ( check& report );

	void webp_reads_a_palette ( check& report );

	void webp_guesses_blocks ( check& report );

	void webp_reads_lossy_squares ( check& report );

	void webp_softens_edges ( check& report );

	void webp_reads_a_clear_layer ( check& report );

	void webp_becomes_an_animated_sheet ( check& report );

	void webp_survives_damage ( check& report );

	void webp_tests ( suite& into );

}