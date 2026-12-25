#pragma once
#include "tests/suite/suite.h"
#include "tests/films_tests/films_tests.h"
#include "play/session/session.h"

#define FILMING_TESTS_WIDTH 64
#define FILMING_TESTS_HEIGHT 48
#define FILMING_TESTS_TURNS 40
#define FILMING_TESTS_WINDOW 480
#define FILMING_TESTS_SEEN 400
#define FILMING_TESTS_SCREENS 5

namespace tests {

	struct filming_pair {

		play::play_state* games [ 2 ] = { };
		code::live_screen screens [ 2 ];
		stock::text root;
		int32_t owners = 0;

	};

	struct filming_wall {

		play::play_state* game = nullptr;
		code::live_screen screen;
		stock::text root;
		int32_t drawn = 0;

	};

	struct filming_bench {

		films_bench folder;
		world::world authored;
		play::play_state play;

	};

	bool filming_film ( const stock::text& folder, const char* name, int32_t frames, double rate, bool sound, check& report );

	bool filming_start ( filming_bench& bench, const char* scene, check& report, code::module_entry module = nullptr );

	bool filming_cell ( filming_bench& bench, const char* name, lathe::film& out );

	bool filming_set ( filming_bench& bench, const char* name, const lathe::film& cell );

	void filming_ticks ( filming_bench& bench, int32_t count, int64_t rest );

	int32_t filming_frame ( filming_bench& bench, check& report );

	void filming_time_is_kept ( check& report );

	void filming_shows_the_frame_of_the_moment ( check& report );

	void filming_shows_on_solid_things ( check& report );

	bool filming_wall_fill ( graphics::canvas& paint, gpu::commands list, void* given );

	bool filming_wall_reds ( filming_bench& bench, gpu::device on, int32_t* reds, check& report );

	void filming_moves_on_in_a_second_canvas ( check& report );

	void filming_shows_on_materials ( check& report );

	void filming_shows_in_stills_of_the_editor ( check& report );

	void filming_menu_glue ( lathe::context& at );

	int32_t filming_menu_entry ( lathe::registry* into );

	void filming_shows_in_the_interface ( check& report );

	bool filming_pair_fill ( graphics::canvas& paint, gpu::commands list, void* given );

	void filming_two_games_show_their_own_frames ( check& report );

	void filming_sound_stays_with_the_picture ( check& report );

	void filming_actions_make_and_place ( check& report );

	void filming_tests ( suite& into );

}