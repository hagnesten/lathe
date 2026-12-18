#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/strings/text/text.h"
#include "gui/nodes/nodes.h"
#include "workshop/actions/actions.h"

#define SHELL_SIDE_WIDTH 280.0f
#define SHELL_BAR_HEIGHT 44.0f
#define SHELL_STATUS_HEIGHT 28.0f

namespace workshop {

	struct shell {

		document* doc = nullptr;
		const action_registry* registry = nullptr;
		action_context* at = nullptr;
		gui::context ui;
		gui::theme look;
		const fonts::face* font = nullptr;
		uint64_t selected = 0;
		stock::text status;
		bool dark = true;

	};

	void shell_start ( shell& made, document* doc, const action_registry& registry, action_context& at, const fonts::face* font, bool dark );

	void shell_frame ( shell& made, float width, float height, const gui::pointer_state& pointer );

	void shell_bar ( shell& made );

	void shell_status ( shell& made );

	void shell_act ( shell& made, const char* line );

}