#include "tests/camerawork_tests/camerawork_tests.h"
#include "tests/drawing_tests/drawing_tests.h"
#include "tests/gpu_reference_tests/gpu_reference_tests.h"
#include "tests/journal_tests/journal_tests.h"
#include "code/reflect/model/model.h"
#include "graphics/offscreen/offscreen.h"
#include "play/camerawork/kicking/kicking.h"
#include "play/camerawork/parting/parting.h"
#include "play/camerawork/pursuing/pursuing.h"
#include "play/camerawork/shaking/shaking.h"
#include "play/camerawork/shots/shots.h"
#include "play/session/session.h"
#include "workshop/views/reaches/reaches.h"
#include "world/cells/cells.h"
#include "world/events/events.h"
#include "world/links/smoothing/smoothing.h"
#include "world/resources/resources.h"
#include "stock/math/quaternions/quaternions.h"
#include "stock/math/scalar/scalar.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/writer/writer.h"

void tests::camerawork_start ( camerawork_bench& bench, int32_t rate ) {

	lathe::view facts;

	world::world_start ( bench.game );
	play::pursuing_add ( bench.plan, &bench.game.types );
	play::shots_add ( bench.plan, &bench.game.types );
	play::shaking_add ( bench.plan, &bench.game.types );
	play::kicking_add ( bench.plan, &bench.game.types );
	play::parting_add ( bench.plan, &bench.game.types );
	world::schedule_build ( bench.plan );
	bench.step.step = 1.0 / rate;
	bench.step.rate = rate;
	facts.width = static_cast < int32_t > ( CAMERAWORK_WIDTH );
	facts.height = static_cast < int32_t > ( CAMERAWORK_HEIGHT );
	stock::bytes_copy ( world::resource_add ( bench.game, bench.game.types.tick ), &bench.step, sizeof ( bench.step ) );
	stock::bytes_copy ( world::resource_add ( bench.game, bench.game.types.view ), &facts, sizeof ( facts ) );
	bench.lens.height = 9.0f;
	bench.target = drawing_entity ( bench.game, 0.0, 0.0, 0.0 );
	bench.eye = drawing_entity ( bench.game, 0.0, 0.0, 0.0 );
	camerawork_put ( bench.game, bench.eye, bench.game.types.camera_2d, &bench.lens, sizeof ( bench.lens ) );
	stock::bytes_copy ( &bench.follow.target, &bench.target, 8 );

}

void tests::camerawork_put ( world::world& game, world::entity one, int32_t type, const void* bytes, int32_t size ) {

	uint8_t* cell = world::world_has ( game, one, type ) ? world::world_write ( game, one, type ) : world::world_add ( game, one, type );

	stock::bytes_copy ( cell, bytes, size );

}

void tests::camerawork_move ( world::world& game, world::entity one, double x, double y ) {

	const double at [ 3 ] = { x, y, 0.0 };

	camerawork_put ( game, one, game.types.position, at, 24 );

}

void tests::camerawork_run ( camerawork_bench& bench, int32_t ticks ) {

	for ( int32_t i = 0; i < ticks; i++ )
		world::schedule_tick ( bench.plan, bench.game, nullptr );

}

play::drawing_camera tests::camerawork_look ( camerawork_bench& bench ) {

	return play::drawing_find_camera ( bench.game, CAMERAWORK_WIDTH, CAMERAWORK_HEIGHT );

}

void tests::camerawork_follow_settles_in_the_time_it_says ( check& report ) {

	const int32_t rates [ 3 ] = { 30, 60, 128 };

	for ( int32_t rate : rates ) {

		camerawork_bench bench;

		camerawork_start ( bench, rate );
		bench.follow.settle = 0.5f;
		camerawork_put ( bench.game, bench.eye, bench.game.types.follow_2d, &bench.follow, sizeof ( bench.follow ) );
		camerawork_move ( bench.game, bench.target, 3.0, 4.0 );
		camerawork_run ( bench, 1 );
		report.expect ( camerawork_look ( bench ).x == 3.0 && camerawork_look ( bench ).y == 4.0, "the first tick starts on the target" );
		camerawork_move ( bench.game, bench.target, 13.0, 4.0 );
		camerawork_run ( bench, rate / 2 );
		report.expect ( drawing_near ( static_cast < float > ( camerawork_look ( bench ).x ), 12.502f ) && camerawork_look ( bench ).y == 4.0, stock::writer ( ).add ( "after settle seconds a twentieth of the way is left at " ).number ( rate ).add ( " ticks a second" ).get ( ) );

	}

}

void tests::camerawork_follow_leaves_a_free_box_looks_ahead_and_leaps ( check& report ) {

	camerawork_bench bench;

	camerawork_start ( bench, 60 );
	bench.follow.settle = 0.1f;
	bench.follow.box = { 4.0f, 0.0f };
	bench.follow.leap = 20.0f;
	bench.follow.offset = { 0.0f, 1.0f };
	camerawork_put ( bench.game, bench.eye, bench.game.types.follow_2d, &bench.follow, sizeof ( bench.follow ) );
	camerawork_run ( bench, 1 );
	camerawork_move ( bench.game, bench.target, 1.9, 0.0 );
	camerawork_run ( bench, 60 );
	report.expect ( camerawork_look ( bench ).x == 0.0 && camerawork_look ( bench ).y == 1.0, "a target inside the free box moves nothing, and the offset holds" );
	camerawork_move ( bench.game, bench.target, 5.0, 0.0 );
	camerawork_run ( bench, 60 );
	report.expect ( drawing_near ( static_cast < float > ( camerawork_look ( bench ).x ), 3.0f ), "outside it the view moves until the target is on its edge" );
	camerawork_move ( bench.game, bench.target, 50.0, 0.0 );
	camerawork_run ( bench, 1 );
	report.expect ( camerawork_look ( bench ).x == 50.0, "a target that jumps farther than leap takes the view with it at once" );

	bench.follow = lathe::follow_2d ( );
	stock::bytes_copy ( &bench.follow.target, &bench.target, 8 );
	bench.follow.settle = 0.1f;
	bench.follow.ahead = 0.5f;
	camerawork_put ( bench.game, bench.eye, bench.game.types.follow_2d, &bench.follow, sizeof ( bench.follow ) );

	for ( int32_t i = 1; i <= 120; i++ ) {

		camerawork_move ( bench.game, bench.target, 50.0 + i * 0.1, 0.0 );
		camerawork_run ( bench, 1 );

	}

	float lead = static_cast < float > ( camerawork_look ( bench ).x - 62.0 );

	report.expect ( lead > 2.75f && lead < 2.9f, "at 6 units a second and half a second ahead the view leads by 3 units, less a thirtieth of a second of catching up" );

}

void tests::camerawork_rooms_hold_the_view_and_ease_between_them ( check& report ) {

	camerawork_bench bench;
	lathe::room_2d room;

	camerawork_start ( bench, 60 );
	bench.follow.settle = 0.0f;
	camerawork_put ( bench.game, bench.eye, bench.game.types.follow_2d, &bench.follow, sizeof ( bench.follow ) );

	world::entity first = drawing_entity ( bench.game, 0.0, 0.0, 0.0 );
	world::entity second = drawing_entity ( bench.game, 21.0, 0.0, 0.0 );

	room.size = { 32.0f, 9.0f };
	camerawork_put ( bench.game, first, bench.game.types.room_2d, &room, sizeof ( room ) );
	room.size = { 10.0f, 30.0f };
	camerawork_put ( bench.game, second, bench.game.types.room_2d, &room, sizeof ( room ) );
	camerawork_move ( bench.game, bench.target, -15.0, 3.0 );
	camerawork_run ( bench, 1 );
	report.expect ( camerawork_look ( bench ).x == -8.0 && camerawork_look ( bench ).y == 0.0, "a view 16 wide stops 8 from the wall of its room, and a room as high as the view holds it level" );
	camerawork_move ( bench.game, bench.target, 15.0, 3.0 );
	camerawork_run ( bench, 1 );
	report.expect ( camerawork_look ( bench ).x == 8.0, "and at its other wall" );
	camerawork_move ( bench.game, bench.target, 17.0, 3.0 );
	camerawork_run ( bench, 15 );
	report.expect ( drawing_near ( static_cast < float > ( camerawork_look ( bench ).x ), 14.5f ) && drawing_near ( static_cast < float > ( camerawork_look ( bench ).y ), 1.5f ), "halfway through the half second of a new room the view is halfway between the two" );
	camerawork_run ( bench, 15 );
	report.expect ( camerawork_look ( bench ).x == 21.0 && camerawork_look ( bench ).y == 3.0, "then held by the new one, centered where it is narrower than the view" );

}

void tests::camerawork_rooms_changing_every_tick_never_jump ( check& report ) {

	camerawork_bench bench;
	lathe::room_2d room;

	camerawork_start ( bench, 60 );
	bench.follow.settle = 0.0f;
	camerawork_put ( bench.game, bench.eye, bench.game.types.follow_2d, &bench.follow, sizeof ( bench.follow ) );
	room.size = { 16.0f, 9.0f };

	for ( int32_t i = 0; i < 2; i++ )
		camerawork_put ( bench.game, drawing_entity ( bench.game, i * 16.0, 0.0, 0.0 ), bench.game.types.room_2d, &room, sizeof ( room ) );

	double before = 0.0;
	double farthest = 0.0;

	camerawork_run ( bench, 1 );

	for ( int32_t i = 0; i < 240; i++ ) {

		camerawork_move ( bench.game, bench.target, i < 200 && i % 2 == 0 ? 7.9 : 8.1, 0.0 );
		camerawork_run ( bench, 1 );

		double now = camerawork_look ( bench ).x;

		farthest = stock::max ( farthest, stock::abs ( now - before ) );
		before = now;

	}

	report.expect ( farthest < 1.0, stock::writer ( ).add ( "a target crossing between two rooms on every tick moves the view smoothly, at most " ).real ( farthest ).add ( " of the 16 units between them" ).get ( ) );
	report.expect ( before == 16.0, "and it comes to rest in the room the target stays in" );

}

world::entity tests::camerawork_member ( camerawork_bench& bench, uint32_t group, double x, double y ) {

	world::entity made = drawing_entity ( bench.game, x, y, 0.0 );
	lathe::gathered_2d member;

	member.group = group;
	camerawork_put ( bench.game, made, bench.game.types.gathered_2d, &member, sizeof ( member ) );

	return made;

}

void tests::camerawork_group_stays_in_view ( check& report ) {

	camerawork_bench bench;
	lathe::gather_2d gather;

	camerawork_start ( bench, 60 );
	bench.follow = lathe::follow_2d ( );
	bench.follow.settle = 0.0f;
	gather.group = 2;
	gather.least = 9.0f;
	gather.settle = 0.0f;
	camerawork_put ( bench.game, bench.eye, bench.game.types.follow_2d, &bench.follow, sizeof ( bench.follow ) );
	camerawork_put ( bench.game, bench.eye, bench.game.types.gather_2d, &gather, sizeof ( gather ) );
	camerawork_run ( bench, 1 );
	report.expect ( camerawork_look ( bench ).x == 0.0 && camerawork_look ( bench ).height == 9.0f, "with nobody in the group the camera keeps its place and its own height" );

	world::entity first = camerawork_member ( bench, 2, -10.0, 4.0 );
	world::entity second = camerawork_member ( bench, 2, 10.0, 4.0 );

	camerawork_member ( bench, 1, 500.0, 500.0 );
	camerawork_run ( bench, 1 );
	report.expect ( camerawork_look ( bench ).x == 0.0 && camerawork_look ( bench ).y == 4.0, "the view centers on the group and leaves other groups out" );
	report.expect ( drawing_near ( camerawork_look ( bench ).height, 12.9375f ), "21 units of group and one of room on each side fill the width of the view" );
	camerawork_move ( bench.game, second, -10.0, 24.0 );
	camerawork_run ( bench, 1 );
	report.expect ( drawing_near ( camerawork_look ( bench ).height, 23.0f ) && camerawork_look ( bench ).y == 14.0, "a group that is taller than the view is wide fills its height" );
	camerawork_move ( bench.game, second, -10.0, 4.0 );
	camerawork_run ( bench, 1 );
	report.expect ( camerawork_look ( bench ).height == 9.0f, "a group in one place is shown no closer than least" );
	camerawork_move ( bench.game, second, 200.0, 4.0 );
	camerawork_run ( bench, 1 );
	report.expect ( camerawork_look ( bench ).height == 40.0f && camerawork_look ( bench ).x == 95.0, "and one spread too far no wider than most" );
	world::world_destroy ( bench.game, first );
	camerawork_run ( bench, 1 );
	report.expect ( camerawork_look ( bench ).height == 9.0f && camerawork_look ( bench ).x == 200.0, "an entity that is gone no longer counts" );

}

void tests::camerawork_group_zooms_in_the_time_it_says ( check& report ) {

	const int32_t rates [ 3 ] = { 30, 60, 128 };

	for ( int32_t rate : rates ) {

		camerawork_bench bench;
		lathe::gather_2d gather;

		camerawork_start ( bench, rate );
		gather.least = 1.0f;
		gather.edge = 0.0f;
		camerawork_put ( bench.game, bench.eye, bench.game.types.follow_2d, &bench.follow, sizeof ( bench.follow ) );
		camerawork_put ( bench.game, bench.eye, bench.game.types.gather_2d, &gather, sizeof ( gather ) );
		camerawork_member ( bench, 0, 0.0, 0.0 );

		world::entity other = camerawork_member ( bench, 0, 0.0, 9.0 );

		camerawork_run ( bench, 1 );
		report.expect ( drawing_near ( camerawork_look ( bench ).height, 10.0f ), "the first tick shows the whole group" );
		camerawork_move ( bench.game, other, 0.0, 19.0 );
		camerawork_run ( bench, rate / 2 );
		report.expect ( drawing_near ( camerawork_look ( bench ).height, 19.502f ), stock::writer ( ).add ( "after settle seconds a twentieth of the zoom is left at " ).number ( rate ).add ( " ticks a second" ).get ( ) );

	}

}

void tests::camerawork_shots_blend_and_turn_back_without_a_jump ( check& report ) {

	camerawork_bench bench;
	lathe::shot shot;

	camerawork_start ( bench, 60 );
	bench.lens.height = 10.0f;
	camerawork_put ( bench.game, bench.eye, bench.game.types.camera_2d, &bench.lens, sizeof ( bench.lens ) );
	camerawork_put ( bench.game, bench.eye, bench.game.types.shot, &shot, sizeof ( shot ) );

	world::entity wide = drawing_entity ( bench.game, 12.0, 0.0, 0.0 );

	bench.lens.height = 40.0f;
	shot.rank = -1;
	camerawork_put ( bench.game, wide, bench.game.types.camera_2d, &bench.lens, sizeof ( bench.lens ) );
	camerawork_put ( bench.game, wide, bench.game.types.shot, &shot, sizeof ( shot ) );
	camerawork_run ( bench, 1 );
	report.expect ( camerawork_look ( bench ).x == 0.0 && camerawork_look ( bench ).height == 10.0f, "the highest rank is shown, with no blend at the start" );

	uint8_t* ranked = world::world_write ( bench.game, wide, bench.game.types.shot );

	shot.rank = 5;
	stock::bytes_copy ( ranked, &shot.rank, 4 );
	camerawork_run ( bench, 30 );

	play::drawing_camera half = camerawork_look ( bench );

	report.expect ( drawing_near ( static_cast < float > ( half.x ), 6.0f ) && drawing_near ( half.height, 20.0f ), "half a second into a blend of one the view is halfway, and has zoomed out twice of four times" );

	world::smoothing between;

	between.blend = 0.5f;
	bench.game.smooth = &between;

	double shown = camerawork_look ( bench ).x;

	bench.game.smooth = nullptr;
	report.expect ( shown < half.x && shown > half.x - 0.3, "a frame between two ticks shows the blend between them" );

	double before = half.x;
	double farthest = 0.0;

	shot.rank = -1;
	stock::bytes_copy ( world::world_write ( bench.game, wide, bench.game.types.shot ), &shot.rank, 4 );

	for ( int32_t i = 0; i < 60; i++ ) {

		camerawork_run ( bench, 1 );

		double now = camerawork_look ( bench ).x;

		farthest = stock::max ( farthest, stock::abs ( now - before ) );
		before = now;

	}

	report.expect ( farthest < 0.16 && before == 0.0 && drawing_near ( camerawork_look ( bench ).height, 10.0f ), "turning back halfway starts from what is shown and ends on the first camera" );

	shot.rank = 7;
	shot.ease = 0.0f;
	camerawork_put ( bench.game, wide, bench.game.types.shot, &shot, sizeof ( shot ) );
	camerawork_run ( bench, 1 );
	report.expect ( camerawork_look ( bench ).x == 12.0, "a shot with an ease of 0 cuts" );

}

void tests::camerawork_shots_blend_3d_cameras ( check& report ) {

	camerawork_bench bench;
	lathe::shot shot;
	lathe::camera_3d lens;
	play::drawing_eye eye;

	camerawork_start ( bench, 60 );

	world::entity first = drawing_entity ( bench.game, 0.0, 0.0, 0.0 );
	world::entity second = drawing_entity ( bench.game, 0.0, 8.0, 0.0 );
	stock::quaternion turn = stock::axis_angle ( { 0.0f, 1.0f, 0.0f }, stock::pi_float * 0.5f );

	camerawork_put ( bench.game, first, bench.game.types.camera_3d, &lens, sizeof ( lens ) );
	camerawork_put ( bench.game, first, bench.game.types.shot, &shot, sizeof ( shot ) );
	camerawork_run ( bench, 1 );
	lens.field_y = 30.0f;
	shot.rank = 1;
	camerawork_put ( bench.game, second, bench.game.types.camera_3d, &lens, sizeof ( lens ) );
	camerawork_put ( bench.game, second, bench.game.types.shot, &shot, sizeof ( shot ) );
	camerawork_put ( bench.game, second, bench.game.types.rotation, &turn, sizeof ( turn ) );
	camerawork_run ( bench, 30 );

	if ( !report.expect ( play::drawing_find_eye ( bench.game, eye ), "there is a camera" ) )
		return;

	stock::quaternion middle = stock::axis_angle ( { 0.0f, 1.0f, 0.0f }, stock::pi_float * 0.25f );

	report.expect ( drawing_near ( static_cast < float > ( eye.place.y ), 4.0f ) && drawing_near ( eye.field_y, 45.0f ) && stock::near ( eye.turn, middle, 0.01f ), "halfway between two 3D cameras the eye is halfway in place, turn and lens" );
	camerawork_run ( bench, 30 );
	report.expect ( play::drawing_find_eye ( bench.game, eye ) && eye.place.y == 8.0 && eye.field_y == 30.0f, "and then it is the second camera" );

}

void tests::camerawork_jolts_shake_the_view_and_fade ( check& report ) {

	camerawork_bench bench;
	lathe::shake shake;
	lathe::jolt jolt;

	camerawork_start ( bench, 60 );
	camerawork_put ( bench.game, bench.eye, bench.game.types.shake, &shake, sizeof ( shake ) );

	world::entity away = drawing_entity ( bench.game, 6.0, 0.0, 0.0 );

	camerawork_put ( bench.game, away, bench.game.types.shake, &shake, sizeof ( shake ) );
	camerawork_run ( bench, 1 );
	report.expect ( camerawork_look ( bench ).x == 0.0, "nothing shakes until something jolts" );
	jolt.strength = 0.6f;
	jolt.radius = 8.0f;
	world::events_post ( bench.game, bench.game.types.jolt, &jolt, sizeof ( jolt ) );
	world::schedule_run_phase ( bench.plan, bench.game, world::phase::AFTER_TICK, nullptr );
	stock::bytes_copy ( &shake, world::world_read ( bench.game, bench.eye, bench.game.types.shake ), sizeof ( shake ) );

	float near = shake.amount;

	stock::bytes_copy ( &shake, world::world_read ( bench.game, away, bench.game.types.shake ), sizeof ( shake ) );
	report.expect ( drawing_near ( near, 0.6f ) && drawing_near ( shake.amount, 0.15f ), "a jolt shakes by its strength where it happens and a quarter of it three quarters of its radius away" );

	float most = 0.0f;
	bool same = true;

	for ( int32_t i = 0; i < 200; i++ ) {

		lathe::view facts;

		facts.time = i * 0.013;
		stock::bytes_copy ( world::resource_write ( bench.game, bench.game.types.view ), &facts, sizeof ( facts ) );

		play::drawing_camera once = camerawork_look ( bench );
		play::drawing_camera again = camerawork_look ( bench );

		same = same && once.x == again.x && once.y == again.y;
		most = stock::max ( most, stock::max ( stock::abs ( static_cast < float > ( once.x ) ), stock::abs ( static_cast < float > ( once.y ) ) ) );

	}

	report.expect ( most > 0.1f && most <= 0.18f, "the view moves by up to its reach times the amount squared, 0.18 units" );
	report.expect ( same, "one moment always looks the same" );
	camerawork_run ( bench, 23 );
	report.expect ( camerawork_look ( bench ).x != 0.0, "0.6 fading by 1.5 a second is not gone after 23 ticks" );
	camerawork_run ( bench, 2 );
	report.expect ( camerawork_look ( bench ).x == 0.0 && camerawork_look ( bench ).y == 0.0, "and is after 25, with the view back where it was" );

}

void tests::camerawork_blend ( camerawork_bench& bench, float blend ) {

	lathe::view facts;

	facts.blend = blend;
	stock::bytes_copy ( world::resource_write ( bench.game, bench.game.types.view ), &facts, sizeof ( facts ) );

}

void tests::camerawork_kicks_follow_their_curves ( check& report ) {

	const int32_t rates [ 3 ] = { 20, 60, 120 };

	for ( int32_t rate : rates ) {

		camerawork_bench bench;
		lathe::kick kick;
		lathe::jolt jolt;

		camerawork_start ( bench, rate );
		kick.up = { 3, { 0.0f, 0.5f, 1.0f }, { 0.0f, 1.0f, 0.0f } };
		kick.across = { 2, { 0.0f, 1.0f }, { -1.0f, -1.0f } };
		kick.reach = 2.0f;
		kick.lasts = 1.0f;
		jolt.strength = 0.5f;
		camerawork_put ( bench.game, bench.eye, bench.game.types.kick, &kick, sizeof ( kick ) );
		camerawork_blend ( bench, 1.0f );
		camerawork_run ( bench, 3 );
		report.expect ( camerawork_look ( bench ).x == 0.0 && camerawork_look ( bench ).y == 0.0, "nothing moves until something jolts" );
		world::events_post ( bench.game, bench.game.types.jolt, &jolt, sizeof ( jolt ) );
		world::schedule_run_phase ( bench.plan, bench.game, world::phase::AFTER_TICK, nullptr );
		camerawork_run ( bench, rate / 4 );

		play::drawing_camera quarter = camerawork_look ( bench );
		float level = lathe::curve_level ( kick.up, 0.25f );

		report.expect ( drawing_near ( static_cast < float > ( quarter.y ), level ) && drawing_near ( static_cast < float > ( quarter.x ), -1.0f ), stock::writer ( ).add ( "after a quarter of its length it is where the curves say at " ).number ( rate ).add ( " ticks a second" ).get ( ) );
		camerawork_run ( bench, rate / 4 );
		report.expect ( drawing_near ( static_cast < float > ( camerawork_look ( bench ).y ), 1.0f ), "the top is reach times strength, 1 unit, halfway" );
		camerawork_run ( bench, rate / 2 + 1 );
		report.expect ( camerawork_look ( bench ).x == 0.0 && camerawork_look ( bench ).y == 0.0, "and the view is back where it was at the end" );

	}

}

void tests::camerawork_kicks_start_again_without_a_jump ( check& report ) {

	camerawork_bench bench;
	lathe::kick kick;
	lathe::jolt jolt;
	double before = 0.0;
	double farthest = 0.0;

	camerawork_start ( bench, 60 );
	kick.up = { 3, { 0.0f, 0.5f, 1.0f }, { 0.0f, 1.0f, 0.0f } };
	kick.reach = 1.0f;
	kick.lasts = 1.0f;
	jolt.strength = 1.0f;
	camerawork_put ( bench.game, bench.eye, bench.game.types.kick, &kick, sizeof ( kick ) );

	for ( int32_t i = 0; i < 100; i++ ) {

		if ( i == 0 || i == 30 )
			world::events_post ( bench.game, bench.game.types.jolt, &jolt, sizeof ( jolt ) );

		world::schedule_run_phase ( bench.plan, bench.game, world::phase::AFTER_TICK, nullptr );

		for ( int32_t part = 0; part < 4; part++ ) {

			camerawork_blend ( bench, part * 0.25f );

			double now = camerawork_look ( bench ).y;

			farthest = stock::max ( farthest, stock::abs ( now - before ) );
			before = now;

		}

	}

	report.expect ( farthest > 0.0 && farthest < 0.03, stock::writer ( ).add ( "a kick in the middle of another goes on from what is shown, at most " ).real ( farthest ).add ( " units a frame" ).get ( ) );
	report.expect ( before == 0.0, "and both are over at the end" );

}

void tests::camerawork_kicks_turn_3d_cameras ( check& report ) {

	camerawork_bench bench;
	lathe::camera_3d lens;
	lathe::kick kick;
	lathe::jolt jolt;
	play::drawing_eye eye;

	camerawork_start ( bench, 60 );

	world::entity one = drawing_entity ( bench.game, 0.0, 0.0, 0.0 );

	kick.up = { 1 };
	kick.forward = { 2, { 0.0f, 1.0f }, { -1.0f, -1.0f } };
	kick.tilt = { 2, { 0.0f, 1.0f }, { 1.0f, 1.0f } };
	kick.reach = 0.5f;
	kick.turn = 0.2f;
	kick.lasts = 1.0f;
	jolt.strength = 1.0f;
	camerawork_put ( bench.game, one, bench.game.types.camera_3d, &lens, sizeof ( lens ) );
	camerawork_put ( bench.game, one, bench.game.types.kick, &kick, sizeof ( kick ) );
	world::events_post ( bench.game, bench.game.types.jolt, &jolt, sizeof ( jolt ) );
	world::schedule_run_phase ( bench.plan, bench.game, world::phase::AFTER_TICK, nullptr );
	camerawork_blend ( bench, 1.0f );
	camerawork_run ( bench, 10 );

	if ( !report.expect ( play::drawing_find_eye ( bench.game, eye ), "there is a camera" ) )
		return;

	report.expect ( drawing_near ( static_cast < float > ( eye.place.z ), 0.5f ) && eye.place.y == 0.0, "a level of -1 forward pushes it back by its reach" );
	report.expect ( stock::near ( eye.turn, stock::axis_angle ( { 1.0f, 0.0f, 0.0f }, 0.2f ), 0.001f ), "and a tilt of 1 looks up by its turn" );

}

void tests::camerawork_scene_view_shows_what_a_camera_sees ( check& report ) {

	camerawork_bench bench;
	graphics::canvas paint;
	workshop::shell made;

	camerawork_start ( bench, 60 );
	made.scene.camera.scale = 10.0;
	bench.follow.box = { 2.0f, 1.0f };
	camerawork_put ( bench.game, bench.eye, bench.game.types.follow_2d, &bench.follow, sizeof ( bench.follow ) );
	graphics::canvas_begin ( paint, 400, 300 );
	workshop::views_reaches_draw ( made, bench.game, bench.eye, paint, 0.0f, 0.0f, 400.0f, 300.0f );

	const stock::list < graphics::shape >& drawn = paint.shapes.requests;

	report.expect ( drawn.count ( ) == 2 && drawn [ 0 ].size [ 0 ] == 160.0f && drawn [ 0 ].size [ 1 ] == 90.0f && drawn [ 1 ].size [ 0 ] == 20.0f && drawn [ 1 ].size [ 1 ] == 10.0f, "a camera 9 units high shows the 16 by 9 units it sees, and the free box in the middle" );

	graphics::canvas_begin ( paint, 400, 300 );
	workshop::views_reaches_draw ( made, bench.game, bench.target, paint, 0.0f, 0.0f, 400.0f, 300.0f );
	report.expect ( drawn.empty ( ), "an entity with no camera shows nothing" );

}

void tests::camerawork_shots_leave_corner_views_alone ( check& report ) {

	camerawork_bench bench;
	lathe::shot shot;
	lathe::camera_3d lens;
	play::drawing_seat seats [ DRAWING_EYES_MOST ];
	play::drawing_eye eye;

	camerawork_start ( bench, 60 );

	world::entity corner = drawing_entity ( bench.game, 50.0, 0.0, 0.0 );
	world::entity first = drawing_entity ( bench.game, 0.0, 0.0, 0.0 );
	world::entity second = drawing_entity ( bench.game, 0.0, 8.0, 0.0 );

	camerawork_put ( bench.game, first, bench.game.types.camera_3d, &lens, sizeof ( lens ) );
	camerawork_put ( bench.game, second, bench.game.types.camera_3d, &lens, sizeof ( lens ) );
	lens.view = { 0.7f, 0.0f, 0.3f, 0.3f };
	camerawork_put ( bench.game, corner, bench.game.types.camera_3d, &lens, sizeof ( lens ) );
	camerawork_put ( bench.game, first, bench.game.types.shot, &shot, sizeof ( shot ) );
	shot.rank = -1;
	camerawork_put ( bench.game, second, bench.game.types.shot, &shot, sizeof ( shot ) );
	shot.rank = 9;
	camerawork_put ( bench.game, corner, bench.game.types.shot, &shot, sizeof ( shot ) );
	camerawork_run ( bench, 1 );
	report.expect ( play::drawing_seats ( bench.game, bench.game.types.camera_3d, seats ) == 2 && seats [ 0 ].one == first && seats [ 0 ].whole && seats [ 1 ].one == corner && !seats [ 1 ].whole, "the view behind is the best whole camera, whatever rank a corner one has" );
	shot.rank = 1;
	stock::bytes_copy ( world::world_write ( bench.game, second, bench.game.types.shot ), &shot.rank, 4 );
	camerawork_run ( bench, 30 );
	report.expect ( play::drawing_seats ( bench.game, bench.game.types.camera_3d, seats ) == 2 && seats [ 0 ].one == second && play::drawing_find_eye ( bench.game, eye ) && drawing_near ( static_cast < float > ( eye.place.y ), 4.0f ), "and it blends while the corner stays" );
	world::world_destroy ( bench.game, first );
	world::world_destroy ( bench.game, second );
	report.expect ( play::drawing_seats ( bench.game, bench.game.types.camera_3d, seats ) == 1 && seats [ 0 ].one == corner && play::drawing_find_eye ( bench.game, eye ) && eye.place.x == 50.0, "a corner view alone is still found" );

}

bool tests::camerawork_screen_fill ( graphics::canvas& paint, gpu::commands list, void* given ) {

	camerawork_screen& on = *static_cast < camerawork_screen* > ( given );

	play::play_draw ( on.bench.game, on.plan, on.host, on.screen, paint, 0.0f, 0.0f, CAMERAWORK_WIDTH, CAMERAWORK_HEIGHT, 0.0, nullptr );

	return true;

}

bool tests::camerawork_screen_shows ( const camerawork_screen& on, int32_t x, int32_t y, int32_t red, int32_t green, int32_t blue ) {

	const uint8_t* at = on.pixels.data ( ) + ( y * static_cast < int32_t > ( CAMERAWORK_WIDTH ) + x ) * 4;

	return stock::abs ( at [ 0 ] - red ) <= 1 && stock::abs ( at [ 1 ] - green ) <= 1 && stock::abs ( at [ 2 ] - blue ) <= 1;

}

void tests::camerawork_parts_split_the_screen_between_2d_cameras ( check& report ) {

	camerawork_screen on;
	world::world& game = on.bench.game;
	const float clear [ 4 ] = { 0.0f, 0.0f, 0.0f, 1.0f };
	const float wide [ 3 ] = { 100.0f, 100.0f, 1.0f };
	const lathe::vector4 inks [ 2 ] = { { 1.0f, 0.0f, 0.0f, 1.0f }, { 0.0f, 0.0f, 1.0f, 1.0f } };
	lathe::shape_2d fill;
	lathe::light_2d dim;
	world::entity eyes [ 2 ];
	stock::text why;

	camerawork_start ( on.bench, 60 );
	code::module_host_start ( on.host, game, on.plan );
	play::drawing_add ( on.plan, &on.host.output );
	on.host.output.lineup = &on.shelf;
	world::schedule_build ( on.plan );

	for ( int32_t i = 0; i < 2; i++ ) {

		world::entity wall = drawing_entity ( game, i * 1000.0, 0.0, 0.0 );

		fill.color = inks [ i ];
		camerawork_put ( game, wall, game.types.shape_2d, &fill, sizeof ( fill ) );
		camerawork_put ( game, wall, game.types.scale, wide, sizeof ( wide ) );
		on.bench.lens.view = { i * 0.5f, 0.0f, 0.5f, 1.0f };
		eyes [ i ] = i == 0 ? on.bench.eye : drawing_entity ( game, 1000.0, 0.0, 0.0 );
		camerawork_put ( game, eyes [ i ], game.types.camera_2d, &on.bench.lens, sizeof ( on.bench.lens ) );

	}

	gpu::device device = reference_device_open ( report );

	if ( !gpu::device_valid ( device ) )
		return;

	int32_t width = static_cast < int32_t > ( CAMERAWORK_WIDTH );
	int32_t height = static_cast < int32_t > ( CAMERAWORK_HEIGHT );

	report.expect ( graphics::offscreen_draw ( device, width, height, clear, camerawork_screen_fill, &on, on.pixels, why ), "the split screen draws" );
	report.expect ( camerawork_screen_shows ( on, 0, 0, 255, 0, 0 ) && camerawork_screen_shows ( on, 79, 89, 255, 0, 0 ) && camerawork_screen_shows ( on, 80, 0, 0, 0, 255 ) && camerawork_screen_shows ( on, 159, 89, 0, 0, 255 ), "each half shows its own camera, up to the line between them" );
	report.expect ( on.shelf.parts.count ( ) == 2 && on.shelf.whole.items.empty ( ), "a sorted list is kept for each part, and none for the whole window no camera fills" );

	bool kept = on.shelf.parts.count ( ) == 2 && on.shelf.parts [ 0 ].edition == game.edition && on.shelf.parts [ 1 ].edition == game.edition;

	play::lineup_anew ( on.shelf );
	report.expect ( kept && on.shelf.parts [ 0 ].edition == 0 && on.shelf.parts [ 1 ].edition == 0, "and both start over when the world is run ahead for one picture" );

	dim.kind = lathe::LIGHT_2D_GLOBAL;
	dim.color = { 1.0f, 1.0f, 1.0f, 1.0f };
	dim.intensity = 0.5f;
	camerawork_put ( game, on.bench.target, game.types.light_2d, &dim, sizeof ( dim ) );
	graphics::offscreen_draw ( device, width, height, clear, camerawork_screen_fill, &on, on.pixels, why );
	report.expect ( camerawork_screen_shows ( on, 40, 45, 128, 0, 0 ) && camerawork_screen_shows ( on, 120, 45, 0, 0, 128 ), "light falls on each part once" );
	world::world_remove ( game, on.bench.target, game.types.light_2d );
	on.bench.lens.view = { 0.0f, 0.0f, 1.0f, 1.0f };
	camerawork_put ( game, eyes [ 0 ], game.types.camera_2d, &on.bench.lens, sizeof ( on.bench.lens ) );
	on.bench.lens.view = { 0.75f, 0.0f, 0.25f, 0.5f };
	camerawork_put ( game, eyes [ 1 ], game.types.camera_2d, &on.bench.lens, sizeof ( on.bench.lens ) );
	graphics::offscreen_draw ( device, width, height, clear, camerawork_screen_fill, &on, on.pixels, why );
	report.expect ( camerawork_screen_shows ( on, 119, 10, 255, 0, 0 ) && camerawork_screen_shows ( on, 120, 10, 0, 0, 255 ) && camerawork_screen_shows ( on, 159, 44, 0, 0, 255 ) && camerawork_screen_shows ( on, 159, 45, 255, 0, 0 ), "a whole camera fills the window behind an inset" );
	report.same ( on.shelf.parts.count ( ), 1, "and the list of the part that is gone is let go" );
	gpu::device_close ( device );

}

void tests::camerawork_action_puts_a_camera_on_part_of_the_screen ( check& report ) {

	journal_bench bench;
	workshop::action_registry registry;
	workshop::action_context at;
	const char* kinds [ 2 ] = { "entity_create_2d kind=camera", "entity_create_3d kind=camera" };

	journal_bench_start ( bench );
	workshop::actions_builtin ( registry );
	at.doc = &bench.doc;

	for ( int32_t k = 0; k < 2; k++ ) {

		workshop::action_result eye = workshop::actions_command ( registry, at, kinds [ k ] );
		world::entity one = workshop::journal_entity ( bench.doc, workshop::actions_id ( eye.value.get ( ) ) );
		int32_t type = k == 0 ? bench.game.types.camera_2d : bench.game.types.camera_3d;
		int32_t steps = bench.doc.at;
		workshop::action_result placed = workshop::actions_command ( registry, at, stock::writer ( ).add ( "camera_part place=bottom_right id=" ).add ( eye.value ).get ( ) );
		lathe::camera_2d flat;
		lathe::camera_3d solid;

		if ( !report.expect ( placed.fine && bench.doc.at == steps + 1 && world::world_has ( bench.game, one, type ), "one step places a camera" ) )
			return;

		world::cells_read ( bench.game, one, bench.game.types.camera_2d, flat );
		world::cells_read ( bench.game, one, bench.game.types.camera_3d, solid );

		lathe::vector4 view = k == 0 ? flat.view : solid.view;

		report.expect ( view.x == 0.5f && view.y == 0.5f && view.z == 0.5f && view.w == 0.5f && !play::shots_whole ( bench.game, one, type ), "on the bottom right quarter" );
		workshop::journal_undo ( bench.doc );
		report.expect ( play::shots_whole ( bench.game, one, type ), "and undo gives it the whole window again" );

	}

	workshop::action_result box = workshop::actions_command ( registry, at, "entity_create_2d kind=box" );

	report.expect ( !workshop::actions_command ( registry, at, stock::writer ( ).add ( "camera_part place=left id=" ).add ( box.value ).get ( ) ).fine, "an entity that is no camera is refused" );

}

void tests::camerawork_action_splits_the_screen_when_players_part ( check& report ) {

	journal_bench bench;
	workshop::action_registry registry;
	workshop::action_context at;

	journal_bench_start ( bench );
	workshop::actions_builtin ( registry );
	at.doc = &bench.doc;

	workshop::action_result eye = workshop::actions_command ( registry, at, "entity_create_2d kind=camera" );
	workshop::action_result other = workshop::actions_command ( registry, at, "entity_create_2d kind=camera" );
	workshop::action_result first = workshop::actions_command ( registry, at, "entity_create_2d kind=box" );
	workshop::action_result second = workshop::actions_command ( registry, at, "entity_create_2d kind=box" );
	int32_t steps = bench.doc.at;
	stock::text players = stock::writer ( ).add ( " first=" ).add ( first.value ).add ( " second=" ).add ( second.value ).take ( );
	workshop::action_result wrong = workshop::actions_command ( registry, at, stock::writer ( ).add ( "camera_parting id=" ).add ( eye.value ).add ( " other=" ).add ( first.value ).add ( players ).get ( ) );
	workshop::action_result alone = workshop::actions_command ( registry, at, stock::writer ( ).add ( "camera_parting id=" ).add ( eye.value ).add ( " other=" ).add ( other.value ).add ( " first=" ).add ( first.value ).add ( " second=" ).add ( first.value ).get ( ) );

	report.expect ( !wrong.fine && !alone.fine && bench.doc.at == steps, "a player for a camera, or one player twice, is refused" );

	workshop::action_result made = workshop::actions_command ( registry, at, stock::writer ( ).add ( "camera_parting stacked=true id=" ).add ( eye.value ).add ( " other=" ).add ( other.value ).add ( players ).get ( ) );
	world::entity one = workshop::journal_entity ( bench.doc, workshop::actions_id ( eye.value.get ( ) ) );
	world::entity mate = workshop::journal_entity ( bench.doc, workshop::actions_id ( second.value.get ( ) ) );
	lathe::parting part;

	report.expect ( made.fine && bench.doc.at == steps + 1, made.message.get ( ) );
	report.expect ( world::cells_read ( bench.game, one, bench.game.types.parting, part ) && part.stacked && stock::bytes_equal ( &part.second, &mate, 8 ), "one step names both players and the other camera" );
	workshop::journal_undo ( bench.doc );
	report.expect ( !world::world_has ( bench.game, one, bench.game.types.parting ), "and undo takes it away" );

}

lathe::vector4 tests::camerawork_view ( const camerawork_bench& bench, world::entity one ) {

	lathe::camera_2d lens;

	world::cells_read ( bench.game, one, bench.game.types.camera_2d, lens );

	return lens.view;

}

void tests::camerawork_line_parts_two_players ( check& report ) {

	camerawork_bench bench;
	lathe::parting part;

	camerawork_start ( bench, 60 );

	world::entity mate = drawing_entity ( bench.game, 4.0, 0.0, 0.0 );
	world::entity other = drawing_entity ( bench.game, 0.0, 0.0, 0.0 );

	camerawork_put ( bench.game, other, bench.game.types.camera_2d, &bench.lens, sizeof ( bench.lens ) );
	stock::bytes_copy ( &part.first, &bench.target, 8 );
	stock::bytes_copy ( &part.second, &mate, 8 );
	stock::bytes_copy ( &part.other, &other, 8 );
	part.settle = 0.0f;
	camerawork_put ( bench.game, bench.eye, bench.game.types.parting, &part, sizeof ( part ) );
	camerawork_run ( bench, 1 );
	report.expect ( play::drawing_whole ( camerawork_view ( bench, bench.eye ) ) && camerawork_view ( bench, other ).z == 0.0f, "two players near each other share one whole screen" );

	camerawork_move ( bench.game, mate, 10.0, 0.0 );
	camerawork_run ( bench, 1 );
	report.close ( camerawork_view ( bench, bench.eye ).z, 0.75f, 0.0001f, "halfway between near and far the line has come halfway to the middle" );
	report.close ( camerawork_view ( bench, other ).x, 0.75f, 0.0001f, "and the other camera begins where the first one ends" );

	camerawork_move ( bench.game, mate, 40.0, 0.0 );
	camerawork_run ( bench, 1 );
	report.expect ( camerawork_view ( bench, bench.eye ).z == 0.5f && camerawork_view ( bench, other ).z == 0.5f && camerawork_view ( bench, other ).w == 1.0f, "past far each has half" );

	part.stacked = true;
	camerawork_put ( bench.game, bench.eye, bench.game.types.parting, &part, sizeof ( part ) );
	camerawork_run ( bench, 1 );
	report.expect ( camerawork_view ( bench, bench.eye ).w == 0.5f && camerawork_view ( bench, other ).y == 0.5f && camerawork_view ( bench, other ).z == 1.0f, "stacked, the first is above the other" );

	world::world_destroy ( bench.game, mate );
	camerawork_run ( bench, 1 );
	report.expect ( play::drawing_whole ( camerawork_view ( bench, bench.eye ) ), "with one player gone the first has the whole screen" );

}

void tests::camerawork_line_eases_without_a_jump ( check& report ) {

	const int32_t rates [ 3 ] = { 30, 60, 128 };

	for ( int32_t rate : rates ) {

		camerawork_bench bench;
		lathe::parting part;

		camerawork_start ( bench, rate );

		world::entity mate = drawing_entity ( bench.game, 1.0, 0.0, 0.0 );

		stock::bytes_copy ( &part.first, &bench.target, 8 );
		stock::bytes_copy ( &part.second, &mate, 8 );
		part.settle = 0.5f;
		camerawork_put ( bench.game, bench.eye, bench.game.types.parting, &part, sizeof ( part ) );
		camerawork_run ( bench, 1 );
		camerawork_move ( bench.game, mate, 40.0, 0.0 );

		float before = camerawork_view ( bench, bench.eye ).z;
		float most = 0.0f;

		for ( int32_t i = 0; i < rate / 2; i++ ) {

			camerawork_run ( bench, 1 );

			float now = camerawork_view ( bench, bench.eye ).z;

			most = stock::max ( most, before - now );
			before = now;

		}

		report.close ( before, 0.5249f, 0.0005f, stock::writer ( ).add ( "after settle seconds a twentieth of the way is left at " ).number ( rate ).add ( " ticks a second" ).get ( ) );
		report.expect ( most <= 0.5f * PARTING_CATCH / ( 0.5f * rate ), "and no tick moves the line farther than its speed at the start" );
		camerawork_run ( bench, rate * 2 );
		report.expect ( camerawork_view ( bench, bench.eye ).z == 0.5f, "and it comes to rest exactly in the middle" );

	}

}

void tests::camerawork_types_match_the_sdk ( check& report ) {

	world::world game;
	code::model mirror;
	lathe::follow_2d follow;
	lathe::room_2d room;
	lathe::gather_2d gather;
	lathe::gathered_2d member;
	lathe::shot shot;
	lathe::shake shake;
	lathe::kick kick;
	lathe::parting part;

	world::world_start ( game );
	code::model_builtins ( mirror );

	const char* names [ 9 ] = { "lathe::follow_2d", "lathe::room_2d", "lathe::gather_2d", "lathe::gathered_2d", "lathe::shot", "lathe::shake", "lathe::jolt", "lathe::kick", "lathe::parting" };
	const int32_t kinds [ 9 ] = { game.types.follow_2d, game.types.room_2d, game.types.gather_2d, game.types.gathered_2d, game.types.shot, game.types.shake, game.types.jolt, game.types.kick, game.types.parting };
	const void* defaults [ 9 ] = { &follow, &room, &gather, &member, &shot, &shake, nullptr, &kick, &part };
	const int32_t sizes [ 9 ] = { static_cast < int32_t > ( sizeof ( follow ) ), static_cast < int32_t > ( sizeof ( room ) ), static_cast < int32_t > ( sizeof ( gather ) ), static_cast < int32_t > ( sizeof ( member ) ), static_cast < int32_t > ( sizeof ( shot ) ), static_cast < int32_t > ( sizeof ( shake ) ), static_cast < int32_t > ( sizeof ( lathe::jolt ) ), static_cast < int32_t > ( sizeof ( kick ) ), static_cast < int32_t > ( sizeof ( part ) ) };

	for ( int32_t t = 0; t < 9; t++ ) {

		const world::type_record* record = world::types_at ( game.types, kinds [ t ] );
		int32_t found = code::model_find_type ( mirror, stock::text ( names [ t ] ), stock::text ( ) );
		bool same = record && record->size == sizes [ t ] && ( !defaults [ t ] || stock::bytes_equal ( record->defaults.data ( ), defaults [ t ], sizes [ t ] ) ) && found >= 0 && mirror.types [ found ].fields.count ( ) == record->fields.count ( );

		for ( int32_t f = 0; same && f < record->fields.count ( ); f++ )
			same = mirror.types [ found ].fields [ f ].name == record->fields [ f ].name && mirror.types [ found ].fields [ f ].count == record->fields [ f ].count;

		report.expect ( same, stock::writer ( ).add ( names [ t ] ).add ( " has the same size, defaults and fields in the engine, the SDK and the generator" ).get ( ) );

	}

}

void tests::camerawork_tests ( suite& into ) {

	into.add ( "camerawork_follow_settles_in_the_time_it_says", camerawork_follow_settles_in_the_time_it_says );
	into.add ( "camerawork_follow_leaves_a_free_box_looks_ahead_and_leaps", camerawork_follow_leaves_a_free_box_looks_ahead_and_leaps );
	into.add ( "camerawork_rooms_hold_the_view_and_ease_between_them", camerawork_rooms_hold_the_view_and_ease_between_them );
	into.add ( "camerawork_rooms_changing_every_tick_never_jump", camerawork_rooms_changing_every_tick_never_jump );
	into.add ( "camerawork_group_stays_in_view", camerawork_group_stays_in_view );
	into.add ( "camerawork_group_zooms_in_the_time_it_says", camerawork_group_zooms_in_the_time_it_says );
	into.add ( "camerawork_shots_blend_and_turn_back_without_a_jump", camerawork_shots_blend_and_turn_back_without_a_jump );
	into.add ( "camerawork_shots_blend_3d_cameras", camerawork_shots_blend_3d_cameras );
	into.add ( "camerawork_jolts_shake_the_view_and_fade", camerawork_jolts_shake_the_view_and_fade );
	into.add ( "camerawork_kicks_follow_their_curves", camerawork_kicks_follow_their_curves );
	into.add ( "camerawork_kicks_start_again_without_a_jump", camerawork_kicks_start_again_without_a_jump );
	into.add ( "camerawork_kicks_turn_3d_cameras", camerawork_kicks_turn_3d_cameras );
	into.add ( "camerawork_scene_view_shows_what_a_camera_sees", camerawork_scene_view_shows_what_a_camera_sees );
	into.add ( "camerawork_shots_leave_corner_views_alone", camerawork_shots_leave_corner_views_alone );
	into.add ( "camerawork_parts_split_the_screen_between_2d_cameras", camerawork_parts_split_the_screen_between_2d_cameras );
	into.add ( "camerawork_action_puts_a_camera_on_part_of_the_screen", camerawork_action_puts_a_camera_on_part_of_the_screen );
	into.add ( "camerawork_action_splits_the_screen_when_players_part", camerawork_action_splits_the_screen_when_players_part );
	into.add ( "camerawork_line_parts_two_players", camerawork_line_parts_two_players );
	into.add ( "camerawork_line_eases_without_a_jump", camerawork_line_eases_without_a_jump );
	into.add ( "camerawork_types_match_the_sdk", camerawork_types_match_the_sdk );

}