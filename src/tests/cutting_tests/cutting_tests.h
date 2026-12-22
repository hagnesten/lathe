#pragma once

#include "tests/suite/suite.h"
#include "tests/mixing_tests/mixing_tests.h"
#include "sound/sources/clip/clip.h"

#define CUTTING_RATE 8000
#define CUTTING_FRAMES 1000

namespace tests {

	void cutting_wave ( const mixing_bench& made, bool level );

	bool cutting_heard ( const mixing_bench& made, sound::clip& out );

	stock::text cutting_side ( const mixing_bench& made );

	void cutting_picture ( const mixing_bench& made, float& x, float& y, float& width, float& height );

	void cutting_shapes_a_sound_beside_its_file ( check& report );

	void cutting_actions_edit_snap_and_undo ( check& report );

	void cutting_actions_refuse_what_cannot_be ( check& report );

	void cutting_view_drags_its_marks ( check& report );

	void cutting_view_measures_up ( check& report );

	void cutting_tests ( suite& into );

}