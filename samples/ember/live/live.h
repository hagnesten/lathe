#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "os/window/window/window.h"
#include "os/devices/pads/pad_hub/pad_hub.h"
#include "graphics/canvas/canvas.h"
#include "fonts/file/face/face.h"
#include "world/world/world.h"
#include "world/schedule/schedule.h"
#include "world/replays/replays.h"
#include "code/live/session/session.h"
#include "code/live/watch/watch.h"
#include "code/live/screen/screen.h"
#include "samples/ember/game/game.h"
#include "samples/ember/sounds/sounds.h"
#include "input/actions/actions.h"
#include "input/maps/maps.h"

#define LIVE_TICK_NANOSECONDS 16666667ll
#define LIVE_CATCH_UP 5
#define LIVE_ACTIONS "samples/ember/live/ember.actions"

namespace ember {

	struct live_game {

		game_options options;
		code::toolset tools;
		code::build_request asked;
		stock::text folder;
		world::world* in = nullptr;
		world::schedule plan;
		code::live_session live;
		code::live_watch watch;
		code::live_screen screen;
		world::world_replay tape;
		bool taping = false;
		sound_bank bank;
		speaker voice;
		os::pad_hub pads;
		bool pads_on = false;
		stock::list < uint8_t > font_bytes;
		fonts::face font;
		input::action_map actions;
		input::action_player player;
		bool paused = false;
		bool fullscreen = false;
		bool quit = false;
		int64_t ticks = 0;
		stock::text said;

	};

	bool live_request ( code::build_request& asked, stock::text& folder );

	bool live_actions ( live_game& state, stock::text& why );

	bool live_prepare ( live_game& state, const game_options& options, bool window, stock::text& why );

	void live_release ( live_game& state );

	bool live_set_field ( world::world& in, const char* type, const char* field, const void* value, int32_t size );

	bool live_get_field ( const world::world& in, const char* type, const char* field, void* value, int32_t size );

	void live_sound ( void* given, const char* cue, float volume, float pitch );

	lathe::input live_sample ( live_game& state, const os::window* shown );

	void live_tick ( live_game& state, const lathe::input& given );

	void live_check_swap ( live_game& state );

	void live_key ( live_game& state, os::window* shown, os::key pressed );

	void live_say ( live_game& state, const char* line );

	int32_t live_run ( const game_options& options );

	int32_t live_replay ( const game_options& options );

}