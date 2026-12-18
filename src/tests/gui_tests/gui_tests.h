#pragma once

#include "tests/suite/suite.h"
#include "gui/nodes/nodes.h"
#include "graphics/canvas/canvas.h"

#define GUI_TEST_WIDTH 320
#define GUI_TEST_HEIGHT 160

namespace tests {

	struct gui_picture {

		gui::context* ui = nullptr;

	};

	bool gui_picture_fill ( graphics::canvas& paint, gpu::commands list, void* given );

	bool gui_frame ( gui::context& ui, const gui::theme& look, const fonts::face* font, float x, float y, bool down );

	void gui_lays_out_rows_and_columns ( check& report );

	void gui_buttons_click_once ( check& report );

	void gui_ids_follow_keys ( check& report );

	void gui_paints_on_the_reference ( check& report );

	void gui_tests ( suite& into );

}