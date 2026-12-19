#pragma once

#include "tests/suite/suite.h"
#include "workshop/shell/shell.h"

namespace tests {

	void picking_turns_shades_into_colors_and_hex ( check& report );

	void picking_opens_under_a_color_and_sets_it ( check& report );

	void picking_marks_every_color_field ( check& report );

	const gui::node* picking_part ( const workshop::shell& made, float width, int32_t skip );

	const gui::node* picking_hex_field ( const workshop::shell& made );

	void picking_drag ( workshop::shell& made, const gui::node* part, float across, float down );

	void picking_tests ( suite& into );

}