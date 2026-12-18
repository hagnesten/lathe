#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/strings/text/text.h"
#include "gui/nodes/nodes.h"
#include "workshop/actions/actions.h"
#include "play/session/session.h"
#include "code/live/screen/screen.h"
#include "code/reflect/problems/problems.h"
#include "workshop/hub/hub.h"

#define SHELL_SIDE_WIDTH 280.0f
#define SHELL_INSPECTOR_WIDTH 420.0f
#define SHELL_BAR_HEIGHT 44.0f
#define SHELL_STATUS_HEIGHT 28.0f
#define SHELL_TIMELINE_WIDTH 320.0f
#define SHELL_LOG_MOST 500
#define SHELL_SCENE 0
#define SHELL_GAME 1
#define SHELL_CODE 2
#define SHELL_CONSOLE 3

namespace workshop {

	struct scene_camera {

		double x = 0.0;
		double y = 0.0;
		double scale = 48.0;
		bool framed = false;

	};

	struct scene_drag {

		uint64_t id = 0;
		double grab_x = 0.0;
		double grab_y = 0.0;
		float from_x = 0.0f;
		float from_y = 0.0f;
		bool moved = false;
		int32_t mode = 0;

	};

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
		scene_camera camera;
		scene_drag drag;
		int32_t middle = SHELL_SCENE;
		bool was_playing = false;
		bool was_panning = false;
		float pan_x = 0.0f;
		float pan_y = 0.0f;
		stock::list < stock::text > log;
		int32_t log_seen = 0;
		code::problems problems;
		int32_t problem_picked = -1;
		bool hub = false;
		stock::list < hub_entry > hub_entries;
		stock::text hub_choice;
		stock::text hub_folder;
		stock::text hub_name;
		stock::text source_path;
		stock::list < stock::text > source_lines;

	};

	void shell_start ( shell& made, document* doc, const action_registry& registry, action_context& at, const fonts::face* font, bool dark );

	void shell_frame ( shell& made, float width, float height, const gui::pointer_state& pointer );

	void shell_views ( shell& made );

	void shell_bar ( shell& made );

	void shell_status ( shell& made );

	void shell_act ( shell& made, const char* line );

	const world::world* shell_world ( const shell& made );

	void shell_play ( shell& made, bool on );

	void shell_play_ticks ( shell& made, int32_t ticks );

	void shell_capture ( shell& made, bool on );

	bool shell_shortcut ( shell& made, const char* chord );

	void shell_say ( shell& made, const char* words );

}