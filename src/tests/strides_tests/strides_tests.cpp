#include "tests/strides_tests/strides_tests.h"
#include "tests/animator_tests/animator_tests.h"
#include "tests/figure_tools/figure_tools.h"
#include "tests/limbs_tests/limbs_tests.h"
#include "play/animating/animating.h"
#include "play/crossing/crossing.h"
#include "play/posture/posture.h"
#include "play/striding/striding.h"
#include "world/cells/cells.h"
#include "world/snapshots/snapshots.h"
#include "world/links/hierarchy/hierarchy.h"
#include "world/links/transforms/transforms.h"
#include "stock/math/quaternions/quaternions.h"
#include "stock/math/scalar/scalar.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/writer/writer.h"

void tests::strides_joint ( animation::skeleton& into, const char* name, int32_t parent, stock::vector3 at ) {

	animation::skeleton_joint made;

	made.name = stock::text ( name );
	made.parent = parent;
	made.rest.position = at;
	into.skinned.push ( into.joints.count ( ) );
	into.joints.push ( made );

}

bool tests::strides_spider ( check& report, stride_walk& out ) {

	stock::text why;

	strides_joint ( out.bones, "Body", -1, { 0.0f, STRIDES_BODY_HIGH, 0.0f } );

	for ( int32_t l = 0; l < STRIDES_LEGS; l++ ) {

		float side = l < STRIDES_LEGS / 2 ? 1.0f : -1.0f;
		float along = 0.45f - 0.3f * static_cast < float > ( l % ( STRIDES_LEGS / 2 ) );
		const char* parts [ STRIDES_LEG_JOINTS ] = { "Hip", "Thigh", "Shin", "Tip" };
		const stock::vector3 places [ STRIDES_LEG_JOINTS ] = { { side * 0.15f, 0.0f, along * 0.5f }, { side * 0.1f, 0.05f, along * 0.1f }, { side * 0.35f, 0.35f, along * 0.4f }, { side * 0.3f, -0.88f, along * 0.3f } };

		for ( int32_t p = 0; p < STRIDES_LEG_JOINTS; p++ ) {

			stock::text name = stock::writer ( ).add ( parts [ p ] ).letter ( ' ' ).natural ( l ).take ( );

			strides_joint ( out.bones, name.get ( ), p == 0 ? 0 : out.bones.joints.count ( ) - 1, places [ p ] );

		}

	}

	stock::list < int32_t > feet;

	if ( !report.expect ( animation::skeletons_order ( out.bones, why ), why.get ( ) ) )
		return false;

	animation::striding_feet ( out.bones, feet );

	return report.expect ( feet.count ( ) == STRIDES_LEGS && animation::striding_plan ( out.bones, feet, out.rule.groups, out.plan ), "the eight tips on the ground are found as feet" );

}

animation::stride_ground tests::strides_ground ( const stride_walk& walk, stock::vector3d at ) {

	animation::stride_ground made;

	made.hit = true;
	made.point = { at.x, at.z * static_cast < double > ( walk.slope ) + ( at.x > 0.0 ? static_cast < double > ( walk.ledge ) : 0.0 ), at.z };
	made.up = stock::normalize ( stock::vector3 { 0.0f, 1.0f, -walk.slope } );

	return made;

}

void tests::strides_tick ( stride_walk& walk, stock::vector3 speed, float turn ) {

	stock::list < animation::stride_ground > grounds;

	walk.body.rotation = stock::normalize ( stock::axis_angle ( { 0.0f, 1.0f, 0.0f }, turn * STRIDES_STEP ) * walk.body.rotation );

	stock::vector3 moved = stock::rotate ( walk.body.rotation, speed ) * STRIDES_STEP;

	walk.body.origin = walk.body.origin + stock::vector3d { static_cast < double > ( moved.x ), static_cast < double > ( moved.y ), static_cast < double > ( moved.z ) };
	animation::striding_read ( walk.plan, walk.rule, walk.body, walk.state, STRIDES_STEP, walk.reading );

	for ( int32_t l = 0; l < walk.plan.limbs.count ( ); l++ )
		grounds.push ( strides_ground ( walk, animation::striding_aim ( walk.reading, walk.state, l ) ) );

	animation::striding_step ( walk.plan, walk.rule, walk.body, walk.reading, grounds, STRIDES_STEP, walk.state, walk.landed );

}

void tests::strides_find_the_legs_and_their_turns ( check& report ) {

	stride_walk walk;
	stock::list < int32_t > feet;

	if ( !strides_spider ( report, walk ) )
		return;

	const animation::stride_limb& first = walk.plan.limbs [ 0 ];

	report.expect ( walk.plan.body == 0 && walk.bones.joints [ first.top ].name == "Hip 0" && walk.bones.joints [ first.middle ].name == "Shin 0" && walk.bones.joints [ first.end ].name == "Tip 0", "a leg goes from the joint under the body to its tip and bends at the knee farthest from the line between them" );

	bool turns = true;

	for ( int32_t l = 0; l < STRIDES_LEGS / 2; l++ )
		turns = turns && walk.plan.limbs [ l ].group == l % 2 && walk.plan.limbs [ l + STRIDES_LEGS / 2 ].group == ( l + 1 ) % 2;

	report.expect ( turns, "two groups take turns, each leg against the one across from it and the ones before and behind it" );

	for ( int32_t l = 0; l < STRIDES_LEGS; l++ )
		feet.push ( walk.plan.limbs [ l ].end );

	animation::striding_plan ( walk.bones, feet, 1, walk.plan );
	report.expect ( walk.plan.limbs [ 0 ].group == 0 && walk.plan.limbs [ 5 ].group == 0, "one group moves all of them together" );
	feet.push ( feet [ 0 ] );
	report.expect ( !animation::striding_plan ( walk.bones, feet, 2, walk.plan ), "a foot named twice has no leg of its own" );
	feet.resize ( 1 );
	report.expect ( !animation::striding_plan ( walk.bones, feet, 2, walk.plan ), "and one foot is no walk" );

}

void tests::strides_keep_standing_feet_where_they_stand ( check& report ) {

	const stock::vector3 speeds [ 4 ] = { { 0.0f, 0.0f, 0.3f }, { 0.0f, 0.0f, 1.5f }, { 1.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 4.0f } };

	for ( const stock::vector3& speed : speeds ) {

		stride_walk walk;

		if ( !strides_spider ( report, walk ) )
			return;

		float slid = 0.0f;
		float farthest = 0.0f;
		int32_t steps = 0;
		int32_t mixed = 0;

		for ( int32_t t = 0; t < 600; t++ ) {

			stock::list < animation::stride_leg > before = walk.state.legs;
			bool moving [ 2 ] = { false, false };

			strides_tick ( walk, speed, 0.4f );
			steps += walk.landed.count ( );

			for ( int32_t l = 0; l < walk.state.legs.count ( ); l++ ) {

				const animation::stride_leg& leg = walk.state.legs [ l ];

				if ( leg.part < 1.0f )
					moving [ walk.plan.limbs [ l ].group ] = true;
				else if ( t > 0 && before [ l ].part >= 1.0f )
					slid = stock::max ( slid, stock::length ( animation::striding_apart ( leg.planted, before [ l ].planted ) ) );

				farthest = stock::max ( farthest, stock::length ( animation::striding_apart ( animation::striding_foot ( walk.reading, leg ), walk.reading.homes [ l ] ) ) );

			}

			mixed += moving [ 0 ] && moving [ 1 ] ? 1 : 0;

		}

		stock::writer said;

		said.add ( "at " ).fixed ( stock::length ( speed ), 1 ).add ( " m/s for 10 seconds while turning, " ).natural ( steps ).add ( " steps; a standing foot slides " ).fixed ( slid, 6 ).add ( " m, no foot is farther than " ).fixed ( farthest, 3 ).add ( " m from where it rests with a stride of " ).fixed ( walk.reading.stride, 3 ).add ( ", and both groups are in the air for " ).natural ( mixed ).add ( " ticks" );
		report.expect ( slid == 0.0f && steps >= STRIDES_LEGS && mixed == 0 && farthest < walk.reading.stride * 2.0f, said.get ( ) );

	}

}

void tests::strides_come_to_rest_under_the_body ( check& report ) {

	stride_walk walk;

	if ( !strides_spider ( report, walk ) )
		return;

	for ( int32_t t = 0; t < 200; t++ )
		strides_tick ( walk, { 0.0f, 0.0f, 1.2f }, 0.0f );

	for ( int32_t t = 0; t < 120; t++ )
		strides_tick ( walk, { }, 0.0f );

	float farthest = 0.0f;
	int32_t steps = 0;

	for ( int32_t l = 0; l < STRIDES_LEGS; l++ )
		farthest = stock::max ( farthest, stock::length ( animation::striding_apart ( walk.state.legs [ l ].planted, walk.reading.homes [ l ] ) ) );

	for ( int32_t t = 0; t < 120; t++ ) {

		strides_tick ( walk, { }, 0.0f );
		steps += walk.landed.count ( );

	}

	stock::writer said;

	said.add ( "two seconds after it stops every foot stands within a quarter stride of its place, the farthest " ).fixed ( farthest, 3 ).add ( " m off, and none steps any more" );
	report.expect ( farthest <= walk.reading.stride * STRIDING_TIDY && steps == 0, said.get ( ) );
	walk.body.origin.x += 100.0;
	strides_tick ( walk, { }, 0.0f );

	bool there = true;

	for ( int32_t l = 0; l < STRIDES_LEGS; l++ )
		there = there && walk.state.legs [ l ].part >= 1.0f && stock::length ( animation::striding_apart ( walk.state.legs [ l ].planted, walk.reading.homes [ l ] ) ) < 0.0001f;

	report.expect ( there, "a body put 100 m away has its feet with it at once" );

}

void tests::strides_lay_the_body_on_the_ground ( check& report ) {

	stride_walk walk;
	animation::pose posed;
	stock::list < stock::transform > places;

	if ( !strides_spider ( report, walk ) )
		return;

	walk.slope = 0.3f;
	walk.body.origin = { 0.0, 0.0, 0.0 };

	for ( int32_t t = 0; t < 60; t++ )
		strides_tick ( walk, { }, 0.0f );

	animation::skeletons_rest ( walk.bones, posed );
	report.expect ( animation::striding_lay ( walk.bones, walk.plan, walk.rule, walk.body, walk.reading, walk.state, posed ), "the legs are laid on a slope" );
	animation::skeletons_places ( walk.bones, posed, places );

	float worst = 0.0f;
	stock::vector3 up = stock::rotate ( places [ 0 ].rotation, { 0.0f, 1.0f, 0.0f } );

	for ( const animation::stride_limb& limb : walk.plan.limbs ) {

		stock::vector3 normal = stock::normalize ( stock::vector3 { 0.0f, 1.0f, -walk.slope } );

		worst = stock::max ( worst, stock::abs ( stock::dot ( places [ limb.end ].position, normal ) - limb.height ) );

	}

	stock::writer said;

	said.add ( "on a slope of 0.3 every tip stands its height over the ground within " ).fixed ( worst, 5 ).add ( " m, and the body leans back by " ).fixed ( -up.z / up.y, 3 );
	report.expect ( worst < 0.001f && stock::abs ( -up.z / up.y - walk.slope ) < 0.05f, said.get ( ) );
	walk.slope = 0.0f;
	walk.ledge = 0.2f;
	walk.state = animation::stride_state ( );
	strides_tick ( walk, { }, 0.0f );
	animation::skeletons_rest ( walk.bones, posed );
	animation::striding_lay ( walk.bones, walk.plan, walk.rule, walk.body, walk.reading, walk.state, posed );
	animation::skeletons_places ( walk.bones, posed, places );
	report.expect ( stock::abs ( places [ 0 ].position.y - STRIDES_BODY_HIGH - 0.1f ) < 0.02f && stock::rotate ( places [ 0 ].rotation, { 0.0f, 1.0f, 0.0f } ).x < -0.05f, "with one side on a ledge 0.2 up the body rises 0.1 and leans away from the ledge" );
	walk.rule.ride = 0.0f;
	walk.rule.tilt = 0.0f;
	walk.state = animation::stride_state ( );
	strides_tick ( walk, { }, 0.0f );
	animation::skeletons_rest ( walk.bones, posed );
	animation::striding_lay ( walk.bones, walk.plan, walk.rule, walk.body, walk.reading, walk.state, posed );
	report.expect ( stock::abs ( posed.locals [ 0 ].position.y - STRIDES_BODY_HIGH ) < 0.0001f, "and with ride and tilt at 0 it stays level where the clips have it" );

}

void tests::legs_walk_characters_on_the_tick_and_rewind ( check& report ) {

	animator_stage stage;

	if ( !animator_stage_open ( report, stage, nullptr, "Aim" ) ) {

		animator_stage_close ( stage );

		return;

	}

	world::store_handle feet;
	lathe::legs_3d legs;
	animation::stride_state state;
	animation::pose posed;
	animation::pose again;
	world::snapshot kept;

	world::store_text_set ( stage.game.data, feet, "Foot L, Foot R" );
	world::cells_hold ( legs.feet, feet );
	world::cells_put ( stage.game, stage.hero, stage.game.types.legs_3d, legs );
	limbs_box ( stage.game, 0.0f, -0.1f, 0.0f, 20.0f, 0.2f, 20.0f );
	animator_ticks ( stage, 1 );
	world::snapshot_take ( stage.game, kept );

	uint64_t hashes [ 2 ] = { };
	float worst = 0.0f;
	int32_t lifted = 0;

	for ( uint64_t& hash : hashes ) {

		world::snapshot_restore ( stage.game, kept );

		for ( int32_t t = 0; t < 90; t++ ) {

			double place [ 3 ] = { };

			stock::bytes_copy ( place, world::world_read ( stage.game, stage.hero, stage.game.types.position ), 24 );
			place [ 2 ] += 0.02;
			stock::bytes_copy ( world::world_write ( stage.game, stage.hero, stage.game.types.position ), place, 24 );
			animator_ticks ( stage, 1 );
			animator_pose ( stage, posed );
			world::cells_read ( stage.game, stage.hero, stage.game.types.legs_3d, legs );
			play::striding_state_read ( stage.game, legs, state );

			const int32_t ends [ 2 ] = { FIGURE_FOOT_L, FIGURE_FOOT_R };

			for ( int32_t l = 0; l < state.legs.count ( ); l++ ) {

				stock::vector3d ankle = play::posture_to_world ( world::transforms_world ( stage.game, stage.hero ), limbs_place ( stage.model->bones, posed, ends [ l ] ) );
				stock::vector3 off = animation::striding_apart ( ankle, state.legs [ l ].planted );

				if ( state.legs [ l ].part < 1.0f )
					lifted++;
				else
					worst = stock::max ( worst, stock::length ( stock::vector3 { off.x, off.y - 0.06f, off.z } ) );

			}

		}

		hash = world::snapshot_hash ( stage.game );

	}

	stock::writer said;

	said.add ( "over 90 ticks at 1.2 m/s both feet step, and a standing ankle is within " ).fixed ( worst, 4 ).add ( " m of its place on the ground" );
	report.expect ( lifted > 20 && worst < 0.03f, said.get ( ) );
	report.expect ( hashes [ 0 ] == hashes [ 1 ], "and the same ticks played again come to the same bits" );
	play::animating_repose ( stage.game );
	animator_pose ( stage, again );
	report.expect ( animation::skeletons_pose_hash ( again ) == animation::skeletons_pose_hash ( posed ), "posing the character again without a tick leaves its legs where they are" );
	animator_stage_close ( stage );

}

void tests::legs_go_back_with_a_character_moved_back ( check& report ) {

	animator_stage stage;

	if ( !animator_stage_open ( report, stage, nullptr, "Aim" ) ) {

		animator_stage_close ( stage );

		return;

	}

	world::store_handle feet;
	lathe::legs_3d legs;
	animation::pose posed;
	animation::pose again;
	play::character_work now;
	double place [ 3 ] = { };

	world::store_text_set ( stage.game.data, feet, "Foot L, Foot R" );
	world::cells_hold ( legs.feet, feet );
	world::cells_put ( stage.game, stage.hero, stage.game.types.legs_3d, legs );
	limbs_box ( stage.game, 0.0f, -0.1f, 0.0f, 20.0f, 0.2f, 20.0f );

	for ( int32_t t = 0; t < 50; t++ ) {

		stock::bytes_copy ( place, world::world_read ( stage.game, stage.hero, stage.game.types.position ), 24 );
		place [ 2 ] += 0.02;
		stock::bytes_copy ( world::world_write ( stage.game, stage.hero, stage.game.types.position ), place, 24 );
		animator_ticks ( stage, 1 );

	}

	animator_pose ( stage, posed );

	if ( !report.expect ( play::characters_work_read ( stage.game, stage.hero, now ), "what the character plays is read" ) ) {

		animator_stage_close ( stage );

		return;

	}

	uint64_t before = world::snapshot_hash ( stage.game );

	play::animating_pose ( stage.game, now );
	animator_pose ( stage, again );
	report.expect ( animation::skeletons_pose_hash ( again ) == animation::skeletons_pose_hash ( posed ), "a character asked for its pose where it stands has the same legs" );
	report.expect ( world::snapshot_hash ( stage.game ) == before, "and nothing else in the world changes" );
	place [ 2 ] -= 0.36;
	stock::bytes_copy ( world::world_write ( stage.game, stage.hero, stage.game.types.position ), place, 24 );
	play::animating_pose ( stage.game, now );
	animator_pose ( stage, again );

	float worst = 0.0f;

	for ( int32_t j = 0; j < posed.locals.count ( ); j++ )
		worst = stock::max ( worst, stock::length ( limbs_place ( stage.model->bones, again, j ) - limbs_place ( stage.model->bones, posed, j ) ) );

	report.expect ( worst < 0.001f, "taken 0.36 m back, as to judge a shot, it takes its feet along and stretches no leg" );
	animator_stage_close ( stage );

}

void tests::legs_walk_the_deck_of_a_flying_ship_as_of_one_at_rest ( check& report ) {

	stock::list < uint64_t > poses [ 2 ];

	for ( int32_t flies = 0; flies < 2; flies++ ) {

		animator_stage stage;

		if ( !animator_stage_open ( report, stage, nullptr, "Aim" ) ) {

			animator_stage_close ( stage );

			return;

		}

		world::world& game = stage.game;
		world::store_handle feet;
		lathe::legs_3d legs;
		lathe::enclosure room;
		animation::stride_state state;
		animation::pose posed;
		world::entity floor = limbs_box ( game, 0.0f, -0.1f, 0.0f, 20.0f, 0.2f, 20.0f );
		world::entity ship = world::world_create ( game );

		world::store_text_set ( game.data, feet, "Foot L, Foot R" );
		world::cells_hold ( legs.feet, feet );
		world::cells_put ( game, stage.hero, game.types.legs_3d, legs );

		room.size = { 40.0f, 10.0f, 40.0f };
		world::cells_put ( game, ship, game.types.enclosure, room );
		world::cells_put ( game, ship, game.types.position, stock::vector3d ( ) );
		world::cells_put ( game, ship, game.types.rotation, stock::quaternion ( ) );
		world::hierarchy_set_parent ( game, floor, ship, 0 );
		world::hierarchy_set_parent ( game, stage.hero, ship, 0 );

		for ( int32_t t = 0; t < 90; t++ ) {

			stock::vector3d place;

			world::cells_read ( game, stage.hero, game.types.position, place );
			place.z += 0.02;
			world::cells_write ( game, stage.hero, game.types.position, place );

			if ( flies ) {

				world::cells_write ( game, ship, game.types.position, stock::vector3d { 100.0 + t * 0.4, 5.0, t * 0.1 } );
				world::cells_write ( game, ship, game.types.rotation, stock::axis_angle ( { 0.6f, 0.8f, 0.0f }, static_cast < float > ( t ) * 0.01f ) );

			}

			animator_ticks ( stage, 1 );
			animator_pose ( stage, posed );
			poses [ flies ].push ( animation::skeletons_pose_hash ( posed ) );

		}

		stock::list < play::crossing_side > sides;
		stock::list < stock::vector3d > stood;

		play::crossing_sides ( game, false, sides );
		world::cells_read ( game, stage.hero, game.types.legs_3d, legs );
		play::striding_state_read ( game, legs, state );

		for ( const animation::stride_leg& leg : state.legs )
			stood.push ( leg.planted );

		if ( flies && report.expect ( sides.count ( ) == 2 && stood.count ( ) == 2, "the ship and both planted feet are found" ) ) {

			world::placed_transform deck = world::transforms_world ( game, ship );

			play::crossing_go ( game, { stage.hero, 1, 0, { } }, sides [ 1 ], sides [ 0 ] );
			world::cells_read ( game, stage.hero, game.types.legs_3d, legs );
			play::striding_state_read ( game, legs, state );

			for ( int32_t l = 0; l < 2; l++ ) {

				stock::vector3d there = stock::offset ( deck.position, stock::rotate ( deck.rotation, stock::rough ( stood [ l ] ) ) );

				report.close ( stock::length ( stock::relative ( state.legs [ l ].planted, there ) ), 0.0, 1.0e-4, "let go by the ship, a planted foot stays where it was in the world" );

			}

		}

		animator_stage_close ( stage );

	}

	int32_t alike = 0;

	for ( int32_t t = 0; t < poses [ 0 ].count ( ) && t < poses [ 1 ].count ( ); t++ )
		alike += poses [ 0 ] [ t ] == poses [ 1 ] [ t ] ? 1 : 0;

	report.same ( alike, 90, "on the deck of a ship that flies and rolls, a character steps as on one at rest, to the bit" );

}

void tests::strides_tests ( suite& into ) {

	into.add ( "strides_find_the_legs_and_their_turns", strides_find_the_legs_and_their_turns );
	into.add ( "strides_keep_standing_feet_where_they_stand", strides_keep_standing_feet_where_they_stand );
	into.add ( "strides_come_to_rest_under_the_body", strides_come_to_rest_under_the_body );
	into.add ( "strides_lay_the_body_on_the_ground", strides_lay_the_body_on_the_ground );
	into.add ( "legs_walk_characters_on_the_tick_and_rewind", legs_walk_characters_on_the_tick_and_rewind );
	into.add ( "legs_go_back_with_a_character_moved_back", legs_go_back_with_a_character_moved_back );
	into.add ( "legs_walk_the_deck_of_a_flying_ship_as_of_one_at_rest", legs_walk_the_deck_of_a_flying_ship_as_of_one_at_rest );

}