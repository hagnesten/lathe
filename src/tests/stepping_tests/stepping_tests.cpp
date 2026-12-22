#include "tests/stepping_tests/stepping_tests.h"
#include "tests/figure_tools/figure_tools.h"
#include "play/characters/characters.h"
#include "play/stepping/stepping.h"
#include "world/cells/cells.h"
#include "world/links/smoothing/smoothing.h"
#include "world/snapshots/snapshots.h"
#include "stock/math/scalar/scalar.h"

void tests::stepping_ticks ( animator_stage& stage, int32_t count ) {

	for ( int32_t i = 0; i < count; i++ ) {

		lathe::tick clock;
		uint8_t* cell = world::resource_write ( stage.game, stage.game.types.tick );

		stock::bytes_copy ( &clock, cell, sizeof ( clock ) );
		clock.number++;
		stock::bytes_copy ( cell, &clock, sizeof ( clock ) );
		animator_ticks ( stage, 1 );

	}

}

void tests::stepped_characters_hold_their_drawn_pose ( check& report ) {

	animator_stage stage;

	if ( !animator_stage_open ( report, stage, nullptr, "Walk" ) ) {

		animator_stage_close ( stage );

		return;

	}

	world::smoothing smooth;
	world::snapshot kept;
	lathe::stepped_3d stepped;
	stock::quaternion last;
	int32_t poses = 0;
	int32_t longest = 0;
	int32_t shortest = 1000;
	int32_t held = 0;

	world::cells_put ( stage.game, stage.hero, stage.game.types.stepped_3d, stepped );
	stepping_ticks ( stage, 4 );
	world::snapshot_take ( stage.game, kept );
	smooth.blend = 0.5f;
	stage.game.smooth = &smooth;

	for ( int32_t t = 0; t < 60; t++ ) {

		graphics::mesh_item drawn;

		stepping_ticks ( stage, 1 );
		play::characters_drawn ( stage.game, stage.hero, drawn );
		play::stepping_drawn ( stage.game, stage.hero, drawn );

		stock::quaternion thigh = drawn.pose [ FIGURE_THIGH_L ].rotation;

		if ( t > 0 && animator_turn_gap ( thigh, last ) > 0.0f ) {

			poses++;
			longest = stock::max ( longest, held );
			shortest = stock::min ( shortest, held );
			held = 0;

		}

		held++;
		last = thigh;

	}

	stage.game.smooth = nullptr;
	report.same ( poses, 11, "twelve poses a second change the drawn pose 11 times between the first and the last of 60 ticks" );
	report.expect ( longest == 5 && shortest == 5, "each is held for five ticks, with nothing drawn between two poses" );

	animation::pose live;
	graphics::mesh_item drawn;

	stepping_ticks ( stage, 2 );
	animator_pose ( stage, live );
	play::characters_drawn ( stage.game, stage.hero, drawn );
	play::stepping_drawn ( stage.game, stage.hero, drawn );
	report.expect ( animator_turn_gap ( drawn.pose [ FIGURE_THIGH_L ].rotation, live.locals [ FIGURE_THIGH_L ].rotation ) > 0.0f, "the pose the game reads and shots hit goes on moving under it" );

	uint64_t first = world::snapshot_hash ( stage.game );

	report.expect ( world::snapshot_restore ( stage.game, kept ), "the world goes back 62 ticks" );
	stepping_ticks ( stage, 62 );
	report.expect ( world::snapshot_hash ( stage.game ) == first, "and played again holds the same poses" );
	animator_stage_close ( stage );

}

void tests::stepped_clips_draw_whole_steps ( check& report ) {

	world::world game;
	world::entity one;
	lathe::stepped_3d stepped;
	graphics::mesh_item item;

	world::world_start ( game );
	one = world::world_create ( game );
	stepped.rate = 8.0f;
	world::cells_put ( game, one, game.types.stepped_3d, stepped );
	item.animated = true;
	item.clip_time = 0.99f;
	play::stepping_drawn ( game, one, item );
	report.expect ( item.clip_time == 0.875f, "0.99 seconds into a clip on eight poses a second, the seventh is drawn" );
	item.clip_time = -0.01f;
	play::stepping_drawn ( game, one, item );
	report.expect ( item.clip_time == -0.125f, "played backward past its start it steps the same way" );
	stepped.rate = 0.0f;
	world::cells_put ( game, one, game.types.stepped_3d, stepped );
	item.clip_time = 0.99f;
	play::stepping_drawn ( game, one, item );
	report.expect ( item.clip_time == 0.99f, "and a rate of zero moves smoothly" );

}

void tests::stepping_tests ( suite& into ) {

	into.add ( "stepped_characters_hold_their_drawn_pose", stepped_characters_hold_their_drawn_pose );
	into.add ( "stepped_clips_draw_whole_steps", stepped_clips_draw_whole_steps );

}