#pragma once

#include "tests/suite/suite.h"
#include "image/picture/picture.h"
#include "stock/strings/text/text.h"

namespace tests {

	bool dioramas_draw ( const stock::text& root, const char* name, const char* lines, image::picture& out, stock::text& why );

	void dioramas_draw_solids_in_place ( check& report );

	void dioramas_draw_flat_pieces_as_they_are ( check& report );

	void dioramas_draw_sprites_and_models ( check& report );

	void dioramas_draw_scenes_through_their_camera ( check& report );

	void dioramas_survive_damage ( check& report );

	void dioramas_tests ( suite& into );

}