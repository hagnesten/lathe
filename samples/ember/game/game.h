#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "os/window/window/window.h"
#include "os/devices/pads/pad_hub/pad_hub.h"
#include "gpu/device/device.h"
#include "graphics/canvas/canvas.h"
#include "fonts/file/face/face.h"
#include "samples/ember/arena/arena.h"
#include "samples/ember/replay/replay.h"
#include "samples/ember/sounds/sounds.h"
#include "samples/ember/paint/paint.h"

#define GAME_OVER_DELAY 90
#define GAME_CATCH_UP 5
#define GAME_TITLE_RESTART 150
#define GAME_TICK_NANOSECONDS 16666667ll
#define GAME_DEAD_ZONE 0.22f

namespace ember {

	enum class game_screen : int32_t {

		TITLE,
		PLAYING,
		PAUSED,
		OVER

	};

	struct game_options {

		int32_t frames = 0;
		bool pilot = false;
		bool quiet = false;
		bool seeded = false;
		uint64_t seed = 0;
		const char* record = nullptr;
		const char* watch = nullptr;
		const char* modules = nullptr;
		const char* modules_out = nullptr;

	};

	struct game {

		game_options options;
		game_screen screen = game_screen::TITLE;
		arena* play = nullptr;
		arena* attract = nullptr;
		replay taped;
		replay watched;
		bool watching = false;
		bool tape_saved = false;
		bool dash_armed = false;
		int32_t watch_at = 0;
		int32_t best = 0;
		bool new_best = false;
		uint64_t seed_next = 1;
		uint64_t attract_seed = 1;
		int64_t ticks = 0;
		sound_bank bank;
		speaker voice;
		os::pad_hub pads;
		bool pads_on = false;
		stock::list < uint8_t > font_bytes;
		fonts::face font;
		bool fullscreen = false;
		bool quit = false;

	};

	struct game_picture {

		const arena* state = nullptr;
		const fonts::face* font = nullptr;
		int32_t width = 0;
		int32_t height = 0;
		bool title = false;

	};

	bool game_prepare ( game& state, const game_options& options, stock::text& why );

	void game_release ( game& state );

	arena_input game_keys ( const os::window* shown );

	arena_input game_input ( const game& state, const os::window* shown );

	void game_begin_play ( game& state );

	void game_key ( game& state, os::window* shown, os::key pressed );

	void game_button ( game& state, os::pad_button pressed );

	void game_pads ( game& state, int64_t now );

	void game_rumble ( game& state, uint32_t events );

	void game_tick ( game& state, const arena_input& keys );

	void game_finish_play ( game& state );

	void game_save_tape ( game& state );

	void game_draw ( game& state, graphics::canvas& paint, float blend, const paint_view& view );

	void game_draw_title ( graphics::canvas& paint, const fonts::face& font, const paint_view& view, int64_t ticks, int32_t best );

	void game_draw_paused ( graphics::canvas& paint, const fonts::face& font, const paint_view& view );

	void game_draw_over ( graphics::canvas& paint, const fonts::face& font, const paint_view& view, const arena& state, int32_t best, bool new_best );

	void game_draw_badge ( graphics::canvas& paint, const fonts::face& font, const paint_view& view, const char* words );

	int32_t game_run ( const game_options& options );

	bool game_picture_fill ( graphics::canvas& paint, gpu::commands list, void* given );

	int32_t game_shot ( const char* path, int32_t width, int32_t height, int32_t ticks, bool title, bool reference );

}