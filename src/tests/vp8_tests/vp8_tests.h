#pragma once

#include "tests/suite/suite.h"
#include "image/webp/lossy/lossy.h"
#include "stock/containers/list/list.h"
#include "video/planes/planes.h"

#define VP8_TEST_WIDTH 200
#define VP8_TEST_HEIGHT 120

namespace tests {

	void vp8_scene ( int32_t width, int32_t height, float moment, stock::list < uint8_t >& rgba );

	bool vp8_planes_match ( const image::webp_plane* read, const video::plane* written );

	double vp8_off ( const image::webp_plane& read, const video::plane& wanted, int32_t width, int32_t height );

	void coins_come_back_at_every_odds ( check& report );

	void a_whole_video_picture_is_a_webp_picture ( check& report );

	void a_video_reads_back_as_the_writer_saw_it ( check& report );

	void a_still_video_costs_next_to_nothing ( check& report );

	void a_video_follows_what_moves ( check& report );

	void a_video_takes_pictures_of_any_size ( check& report );

	void vp8_tests ( suite& into );

}