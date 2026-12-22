#pragma once

#include "tests/suite/suite.h"
#include "image/picture/picture.h"

namespace tests {

	void silhouette_picture ( const char* const* lines, int32_t width, int32_t height, image::picture& out );

	void silhouette_follows_pixel_edges ( check& report );

	void silhouette_takes_the_largest_piece_of_a_frame ( check& report );

	void silhouette_drops_points_within_reach ( check& report );

	void silhouette_tests ( suite& into );

}