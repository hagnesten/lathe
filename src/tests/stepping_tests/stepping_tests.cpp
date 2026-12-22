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

void tests::stepped_materials_hold_while_the_rest_moves ( check& report ) {

	animator_stage stage;

	if ( !animator_stage_open ( report, stage, nullptr, "Walk" ) ) {

		animator_stage_close ( stage );

		return;

	}

	lathe::stepped_3d stepped;
	models::model_part hair;
	models::model_part skin;
	world::store_handle words;
	stock::quaternion last_held;
	stock::list < stock::transform > last_moving;
	int32_t held_poses = 0;
	int32_t moving_poses = 0;
	stock::list < stock::transform > live;
	bool shared = true;
	bool smooth = true;

	hair.material = stock::text ( "Hair" );
	skin.material = stock::text ( "Skin" );
	world::store_text_set ( stage.game.data, words, " Long Coat ;Hair;" );
	world::cells_hold ( stepped.materials, words );
	world::cells_put ( stage.game, stage.hero, stage.game.types.stepped_3d, stepped );
	stepping_ticks ( stage, 4 );

	for ( int32_t t = 0; t < 60; t++ ) {

		graphics::mesh_item moving;
		graphics::mesh_item held;

		stepping_ticks ( stage, 1 );
		play::characters_drawn ( stage.game, stage.hero, moving );
		live = moving.pose;

		int64_t size = static_cast < int64_t > ( live.count ( ) ) * static_cast < int64_t > ( sizeof ( stock::transform ) );

		if ( !report.expect ( play::stepping_split ( stage.game, stage.hero, moving, held ), "a character with chosen materials is drawn in two parts" ) )
			break;

		shared = shared && graphics::meshes_part_drawn ( held, hair ) && !graphics::meshes_part_drawn ( held, skin ) && !graphics::meshes_part_drawn ( moving, hair ) && graphics::meshes_part_drawn ( moving, skin );
		held_poses += t > 0 && animator_turn_gap ( held.pose [ FIGURE_THIGH_L ].rotation, last_held ) > 0.0f ? 1 : 0;
		moving_poses += t > 0 && !stock::bytes_equal ( moving.pose.data ( ), last_moving.data ( ), size ) ? 1 : 0;
		smooth = smooth && moving.pose.count ( ) == live.count ( ) && stock::bytes_equal ( moving.pose.data ( ), live.data ( ), size );
		last_held = held.pose [ FIGURE_THIGH_L ].rotation;
		last_moving = moving.pose;

	}

	report.expect ( shared, "every surface is in exactly one of them, by its material" );
	report.same ( held_poses, 11, "the chosen materials change pose twelve times a second" );
	report.same ( moving_poses, 59, "and the rest on every tick" );
	report.expect ( smooth, "in the very pose the game reads" );
	animator_stage_close ( stage );

}

void tests::stepping_tests ( suite& into ) {

	into.add ( "stepped_materials_hold_while_the_rest_moves", stepped_materials_hold_while_the_rest_moves );

	into.add ( "stepped_characters_hold_their_drawn_pose", stepped_characters_hold_their_drawn_pose );
	into.add ( "stepped_clips_draw_whole_steps", stepped_clips_draw_whole_steps );

}