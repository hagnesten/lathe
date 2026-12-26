#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "stock/strings/writer/writer.h"
#include "graphics/canvas/canvas.h"
#include "gpu/device/device.h"
#include "program/tailing/tailing.h"
#include "ship/player/player.h"
#include "input/scripted/scripted.h"
#include "os/window/telling/telling.h"

namespace program {

	struct running_turn {

		ship::player_state& state;
		bool steady = false;
		bool sent = false;
		bool away = false;
		int64_t began = 0;
		int64_t previous = 0;
		int64_t waiting = 0;
		net::route_state shared = net::route_state::OFF;
		input::device_frame held;
		bool scripted = false;
		bool grasped = false;
		float unit = 1.0f;
		input::scripted_presses script;
		os::telling_desk* telling = nullptr;

		running_turn ( ship::player_state& of, bool every );

	};

	struct running_clock {

		input::device_frame held;
		int64_t at = 0;

	};

	struct running_reel {

		ship::player_state& state;
		input::scripted_presses& script;
		running_clock& clock;
		const char* path = nullptr;
		int32_t wanted = 1;
		int32_t saved = 0;
		bool failed = false;

	};

	stock::text running_beside ( );

	int32_t running_run ( const stock::text& game, const stock::list < stock::text >& arguments );

	void running_saves ( ship::player_state& state, const stock::list < stock::text >& arguments );

	void running_mods ( ship::player_state& state );

	void running_mishaps ( ship::player_state& state, const stock::list < stock::text >& arguments );

	bool running_say ( play::play_state& game, const stock::list < stock::text >& arguments, stock::writer& out );

	void running_prompt ( ship::player_state& state, const stock::list < stock::text >& arguments );

	bool running_script ( const char* path, input::scripted_presses& out, stock::text& why );

	bool running_check ( ship::player_state& state, int32_t ticks, input::scripted_presses& script, running_clock& clock );

	bool running_online ( ship::player_state& state, const stock::list < stock::text >& arguments, stock::text& why );

	bool running_fill ( graphics::canvas& paint, gpu::commands list, void* given );

	bool running_shot ( running_reel& reel, bool reference, stock::writer& out );

	bool running_reel_fill ( graphics::canvas& paint, gpu::commands list, void* given );

	bool running_reel_next ( const stock::list < uint8_t >& pixels, void* given );

	stock::text running_reel_name ( const char* path, int32_t number );

	bool running_looks ( const running_turn& of );

	bool running_fills ( const ship::player_state& state, const stock::list < stock::text >& arguments, const stock::text& choice );

	bool running_switches ( const os::event& got );

	void running_event ( running_turn& of, const os::event& got );

	bool running_step ( running_turn& of, int64_t now );

	void running_picture ( running_turn& of, graphics::canvas& paint, int32_t width, int32_t height, int64_t now );

	int32_t running_window ( ship::player_state& state, int32_t frames, const input::scripted_presses* script, tailing_state& tail, bool fills, const stock::text& choice );

	int32_t running_opened ( ship::player_state& state, int32_t frames, const input::scripted_presses* script, tailing_state& tail, bool& fills, const stock::text& choice, bool again );

}