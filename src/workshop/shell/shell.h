#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/strings/text/text.h"
#include "gui/nodes/nodes.h"
#include "workshop/actions/actions.h"
#include "play/session/session.h"
#include "code/live/screen/screen.h"

#define SHELL_SIDE_WIDTH 280.0f
#define SHELL_INSPECTOR_WIDTH 420.0f
#define SHELL_BAR_HEIGHT 44.0f
#define SHELL_STATUS_HEIGHT 28.0f
#define SHELL_TIMELINE_WIDTH 320.0f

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
		play::play_state play;
		stock::list < code::module_entry > modules;
		code::module_host* authoring_host = nullptr;
		world::schedule* authoring_plan = nullptr;
		code::live_screen screen;
		bool captured = false;
		input::device_frame held;

	};

	void shell_start ( shell& made, document* doc, const action_registry& registry, action_context& at, const fonts::face* font, bool dark );

	void shell_frame ( shell& made, float width, float height, const gui::pointer_state& pointer );

	void shell_bar ( shell& made );

	void shell_status ( shell& made );

	void shell_act ( shell& made, const char* line );

	const world::world* shell_world ( const shell& made );

	void shell_play ( shell& made, bool on );

	void shell_play_ticks ( shell& made, int32_t ticks );

	void shell_capture ( shell& made, bool on );

}