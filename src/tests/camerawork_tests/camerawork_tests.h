#pragma once

#include "tests/suite/suite.h"
#include "code/live/screen/screen.h"
#include "code/loader/host/host.h"
#include "play/drawing/drawing.h"
#include "play/lineup/lineup.h"
#include "world/schedule/schedule.h"
#include "world/world/world.h"

#define CAMERAWORK_WIDTH 160.0f
#define CAMERAWORK_HEIGHT 90.0f

namespace tests {

	struct camerawork_bench {

		world::world game;
		world::schedule plan;
		world::entity eye;
		world::entity target;
		lathe::camera_2d lens;
		lathe::follow_2d follow;
		lathe::tick step;

	};

	struct camerawork_screen {

		camerawork_bench bench;
		world::schedule plan;
		code::module_host host;
		code::live_screen screen;
		play::lineup_shelf shelf;
		stock::list < uint8_t > pixels;

	};

	void camerawork_start ( camerawork_bench& bench, int32_t rate );

	void camerawork_put ( world::world& game, world::entity one, int32_t type, const void* bytes, int32_t size );

	void camerawork_move ( world::world& game, world::entity one, double x, double y );

	void camerawork_run ( camerawork_bench& bench, int32_t ticks );

	play::drawing_camera camerawork_look ( camerawork_bench& bench );

	void camerawork_follow_settles_in_the_time_it_says ( check& report );

	void camerawork_follow_leaves_a_free_box_looks_ahead_and_leaps ( check& report );

	void camerawork_rooms_hold_the_view_and_ease_between_them ( check& report );

	void camerawork_rooms_changing_every_tick_never_jump ( check& report );

	world::entity camerawork_member ( camerawork_bench& bench, uint32_t group, double x, double y );

	void camerawork_group_stays_in_view ( check& report );

	void camerawork_group_zooms_in_the_time_it_says ( check& report );

	void camerawork_shots_blend_and_turn_back_without_a_jump ( check& report );

	void camerawork_shots_blend_3d_cameras ( check& report );

	void camerawork_jolts_shake_the_view_and_fade ( check& report );

	void camerawork_blend ( camerawork_bench& bench, float blend );

	void camerawork_kicks_follow_their_curves ( check& report );

	void camerawork_kicks_start_again_without_a_jump ( check& report );

	void camerawork_kicks_turn_3d_cameras ( check& report );

	void camerawork_scene_view_shows_what_a_camera_sees ( check& report );

	void camerawork_shots_leave_corner_views_alone ( check& report );

	bool camerawork_screen_fill ( graphics::canvas& paint, gpu::commands list, void* given );

	bool camerawork_screen_shows ( const camerawork_screen& on, int32_t x, int32_t y, int32_t red, int32_t green, int32_t blue );

	void camerawork_parts_split_the_screen_between_2d_cameras ( check& report );

	void camerawork_action_puts_a_camera_on_part_of_the_screen ( check& report );

	void camerawork_action_splits_the_screen_when_players_part ( check& report );

	lathe::vector4 camerawork_view ( const camerawork_bench& bench, world::entity one );

	void camerawork_line_parts_two_players ( check& report );

	void camerawork_line_eases_without_a_jump ( check& report );

	void camerawork_types_match_the_sdk ( check& report );

	void camerawork_tests ( suite& into );

}