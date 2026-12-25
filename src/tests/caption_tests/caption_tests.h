#pragma once

#include "tests/suite/suite.h"

namespace tests {

	void captions_read_and_write ( check& report );

	void captions_follow_their_sound_and_language ( check& report );

	void captions_are_drawn_inside_the_screen ( check& report );

	void captions_are_picked_in_the_editor ( check& report );

	void caption_tests ( suite& into );

}