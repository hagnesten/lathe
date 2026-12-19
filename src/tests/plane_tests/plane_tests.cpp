#include "tests/plane_tests/plane_tests.h"
#include "tests/journal_tests/journal_tests.h"
#include "play/bodies/bodies.h"
#include "play/session/session.h"
#include "workshop/actions/actions.h"
#include "world/scenes/scenes.h"
#include "play/flattening/flatten/flatten.h"
#include "play/flattening/handover/handover.h"
#include "code/reflect/model/model.h"
#include "world/resources/resources.h"
#include "world/links/transforms/transforms.h"
#include "sdk/lathe/lathe.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/writer/writer.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/quaternions/quaternions.h"
#include "stock/math/trigonometry/trigonometry.h"

stock::vector3d tests::plane_where ( const world::world& game, world::entity one ) {

	stock::vector3d at;
	const uint8_t* cell = world::world_read ( game, one, game.types.position );

	if ( cell )
		stock::bytes_copy ( &at, cell, 24 );

	return at;

}

void tests::plane_bench_start ( plane_bench& bench ) {

	const double step [ 2 ] = { 1.0 / 60.0, 0.0 };

	world::world_start ( bench.game );
	bench.plan = world::schedule ( );
	play::handover_add ( bench.plan, &bench.game.types );
	play::bodies_add ( bench.plan, &bench.game.types );
	play::flatten_add ( bench.plan, &bench.game.types );
	world::schedule_build ( bench.plan );
	stock::bytes_copy ( world::resource_add ( bench.game, bench.game.types.tick ), step, 16 );

}

void tests::plane_run ( plane_bench& bench, int32_t ticks ) {

	for ( int32_t i = 0; i < ticks; i++ )
		world::schedule_tick ( bench.plan, bench.game, nullptr );

}

world::entity tests::plane_box ( world::world& game, double x, double y, double z, float wide, float tall, float deep, bool moving ) {

	world::entity one = world::world_create ( game );
	const double at [ 3 ] = { x, y, z };
	const float size [ 3 ] = { wide, tall, deep };
	lathe::collider_3d collider;

	stock::bytes_copy ( world::world_add ( game, one, game.types.position ), at, 24 );
	stock::bytes_copy ( world::world_add ( game, one, game.types.scale ), size, 12 );
	stock::bytes_copy ( world::world_add ( game, one, game.types.collider_3d ), &collider, sizeof ( collider ) );

	if ( moving ) {

		lathe::rigid_body_3d body;

		body.can_sleep = false;
		stock::bytes_copy ( world::world_add ( game, one, game.types.rigid_body_3d ), &body, sizeof ( body ) );

	}

	return one;

}

void tests::plane_hold ( world::world& game, world::entity one, stock::vector3 across, stock::vector3 up, bool spin ) {

	lathe::plane_3d made;

	made.across = { across.x, across.y, across.z };
	made.up = { up.x, up.y, up.z };
	made.spin = spin;
	stock::bytes_copy ( world::world_add ( game, one, game.types.plane_3d ), &made, sizeof ( made ) );

}

world::entity tests::plane_flat ( world::world& game, double x, double y, float leave ) {

	world::entity one = world::world_create ( game );
	const double at [ 2 ] = { x, y };
	lathe::rigid_body_2d body;
	lathe::collider_2d collider;
	lathe::handover_2d handing;

	body.gravity_scale = 0.0f;
	body.angular_damping = 0.0f;
	body.can_sleep = false;
	body.velocity = { 2.0f, 1.0f };
	body.angular_velocity = 3.0f;
	handing.leave = leave;
	stock::bytes_copy ( world::world_add ( game, one, game.types.position_2d ), at, 16 );
	stock::bytes_copy ( world::world_add ( game, one, game.types.rigid_body_2d ), &body, sizeof ( body ) );
	stock::bytes_copy ( world::world_add ( game, one, game.types.collider_2d ), &collider, sizeof ( collider ) );
	stock::bytes_copy ( world::world_add ( game, one, game.types.handover_2d ), &handing, sizeof ( handing ) );

	return one;

}

void tests::plane_types_match_the_sdk ( check& report ) {

	world::world game;
	code::model mirror;
	lathe::plane_3d plane;
	lathe::handover_2d handing;

	world::world_start ( game );
	code::model_builtins ( mirror );

	const int32_t types [ 2 ] = { game.types.plane_3d, game.types.handover_2d };
	const void* looks [ 2 ] = { &plane, &handing };
	const int32_t sizes [ 2 ] = { static_cast < int32_t > ( sizeof ( plane ) ), static_cast < int32_t > ( sizeof ( handing ) ) };

	for ( int32_t t = 0; t < 2; t++ ) {

		const world::type_record* record = world::types_at ( game.types, types [ t ] );
		bool same = record && record->size == sizes [ t ];
		int32_t found = record ? code::model_find_type ( mirror, stock::text ( stock::writer ( ).add ( "lathe::" ).add ( record->name ).get ( ) ), stock::text ( ) ) : MODEL_NONE;
		bool mirrored = found >= 0 && mirror.types [ found ].builtin && mirror.types [ found ].fields.count ( ) == record->fields.count ( );

		for ( int32_t f = 0; same && f < record->fields.count ( ); f++ ) {

			const world::field_record& field = record->fields [ f ];

			same = stock::bytes_equal ( record->defaults.data ( ) + field.offset, static_cast < const uint8_t* > ( looks [ t ] ) + field.offset, world::field_bytes ( game.types, field ) );
			mirrored = mirrored && mirror.types [ found ].fields [ f ].name == field.name;

		}

		report.expect ( same, stock::writer ( ).add ( record ? record->name.get ( ) : "a type" ).add ( " has the SDK's size, places and defaults" ).get ( ) );
		report.expect ( mirrored, stock::writer ( ).add ( record ? record->name.get ( ) : "a type" ).add ( " is in the reflection mirror with its fields" ).get ( ) );

	}

	report.expect ( __builtin_offsetof ( lathe::plane_3d, spin ) == 24 && __builtin_offsetof ( lathe::handover_2d, free ) == 9 && __builtin_offsetof ( lathe::handover_2d, normal ) == 16 && __builtin_offsetof ( lathe::handover_2d, depth ) == 32, "fields sit where the engine keeps them" );

}

void tests::plane_holds_a_body_on_a_turned_plane ( check& report ) {

	plane_bench bench;
	world::world& game = bench.game;
	float sine = 0.0f;
	float cosine = 1.0f;

	stock::sin_cos ( 30.0f * stock::pi_float / 180.0f, sine, cosine );
	plane_bench_start ( bench );
	plane_box ( game, 0.0, -0.5, 0.0, 60.0f, 1.0f, 60.0f, false );

	stock::vector3 across = { cosine, 0.0f, -sine };
	stock::vector3 normal = stock::normalize ( stock::cross ( across, { 0.0f, 1.0f, 0.0f } ) );
	world::entity balls [ 2 ];
	lathe::collider_3d round;

	round.shape = lathe::COLLIDER_SPHERE;

	for ( int32_t b = 0; b < 2; b++ ) {

		balls [ b ] = plane_box ( game, b * 20.0, 0.5, 0.0, 1.0f, 1.0f, 1.0f, true );

		const float pushed [ 3 ] = { 3.0f, 2.0f, 3.0f };

		stock::bytes_copy ( world::world_write ( game, balls [ b ], game.types.collider_3d ), &round, sizeof ( round ) );
		stock::bytes_copy ( world::world_write ( game, balls [ b ], game.types.rigid_body_3d ) + 20, pushed, 12 );

	}

	plane_hold ( game, balls [ 0 ], across, { 0.0f, 1.0f, 0.0f }, true );

	plane_run ( bench, 120 );

	stock::vector3d held = plane_where ( game, balls [ 0 ] );
	stock::vector3d loose = plane_where ( game, balls [ 1 ] );
	double depth = held.x * normal.x + held.y * normal.y + held.z * normal.z;
	double gone = ( loose.x - 20.0 ) * normal.x + loose.y * normal.y + loose.z * normal.z;
	double along = held.x * across.x + held.y * across.y + held.z * across.z;
	stock::writer line;

	line.add ( "a ball held to a plane turned 30 degrees, pushed partly out of it, stays on it: depth " ).fixed ( depth, 12 ).add ( " m after two seconds, moved " ).fixed ( along, 3 ).add ( " m along it" );
	report.expect ( stock::abs ( depth ) < 1.0e-9 && along > 0.5, line.get ( ) );
	report.expect ( gone > 1.0, "while the same ball free of the plane leaves it" );

}

void tests::plane_lets_it_spin_only_about_its_normal ( check& report ) {

	for ( int32_t spin = 0; spin < 2; spin++ ) {

		plane_bench bench;
		world::world& game = bench.game;

		plane_bench_start ( bench );

		world::entity block = plane_box ( game, 0.0, 5.0, 2.0, 1.0f, 2.0f, 0.5f, true );
		lathe::rigid_body_3d body;

		body.gravity_scale = 0.0f;
		body.angular_damping = 0.0f;
		body.can_sleep = false;
		body.angular_velocity = { 2.0f, 3.0f, 4.0f };
		stock::bytes_copy ( world::world_write ( game, block, game.types.rigid_body_3d ), &body, sizeof ( body ) );
		plane_hold ( game, block, { 1.0f, 0.0f, 0.0f }, { 0.0f, 1.0f, 0.0f }, spin == 1 );
		plane_run ( bench, 30 );
		stock::bytes_copy ( &body, world::world_read ( game, block, game.types.rigid_body_3d ), sizeof ( body ) );

		stock::vector3d at = world::transforms_world ( game, block ).position;
		stock::quaternion turned = world::transforms_world ( game, block ).rotation;

		if ( spin == 1 ) {

			report.expect ( body.angular_velocity.x == 0.0f && body.angular_velocity.y == 0.0f && body.angular_velocity.z == 4.0f, "a body held to the z = 0 plane keeps only its spin about z, exactly" );
			report.expect ( at.z == 2.0 && turned.x == 0.0f && turned.y == 0.0f, "and turns only about z, at the depth it started" );

		} else {

			report.expect ( body.angular_velocity.x == 0.0f && body.angular_velocity.y == 0.0f && body.angular_velocity.z == 0.0f && turned.w == 1.0f, "with spin off it never turns" );

		}

	}

}

void tests::plane_slope_across_the_plane_cannot_push_it_out ( check& report ) {

	plane_bench bench;
	world::world& game = bench.game;

	plane_bench_start ( bench );

	world::entity ramp = plane_box ( game, 0.0, 0.0, 0.0, 12.0f, 0.5f, 12.0f, false );
	stock::quaternion tilt = stock::axis_angle ( { 1.0f, 0.0f, 0.0f }, 20.0f * stock::pi_float / 180.0f );
	world::entity held = plane_box ( game, 0.0, 1.5, 0.5, 0.5f, 0.5f, 0.5f, true );
	world::entity loose = plane_box ( game, 3.0, 1.5, 0.5, 0.5f, 0.5f, 0.5f, true );

	stock::bytes_copy ( world::world_add ( game, ramp, game.types.rotation ), &tilt, 16 );
	plane_hold ( game, held, { 1.0f, 0.0f, 0.0f }, { 0.0f, 1.0f, 0.0f }, true );
	plane_run ( bench, 120 );

	stock::vector3d kept = world::transforms_world ( game, held ).position;
	stock::vector3d slid = world::transforms_world ( game, loose ).position;
	stock::writer line;

	line.add ( "a box held to a plane lands on a slope that falls away across it and stays at its depth, z " ).fixed ( kept.z, 6 ).add ( ", while a free box slides to z " ).fixed ( slid.z, 3 );
	report.expect ( kept.z == 0.5 && kept.y > 0.0 && stock::abs ( slid.z - 0.5 ) > 0.1, line.get ( ) );

}

void tests::plane_handover_keeps_speed_and_spin_out_and_back ( check& report ) {

	plane_bench bench;
	world::world& game = bench.game;
	lathe::handover_2d state;
	lathe::rigid_body_3d body;

	plane_bench_start ( bench );

	world::entity wall = plane_box ( game, 0.0, 2.0, 3.0, 40.0f, 40.0f, 0.2f, false );
	world::entity one = plane_flat ( game, 0.5, 2.0, 4.0f );
	float bounce = 1.0f;

	stock::bytes_copy ( world::world_write ( game, wall, game.types.collider_3d ) + 40, &bounce, 4 );
	play::handover_all ( game );
	play::handover_read ( game, one, state );

	bool out = state.free && !world::world_has ( game, one, game.types.position_2d ) && world::world_has ( game, one, game.types.rigid_body_3d ) && world::world_has ( game, one, game.types.collider_3d );

	if ( !report.expect ( out, "a 2D body asked to leave becomes a 3D body with a collider of its shape" ) )
		return;

	stock::bytes_copy ( &body, world::world_read ( game, one, game.types.rigid_body_3d ), sizeof ( body ) );

	stock::vector3d at = world::transforms_world ( game, one ).position;

	report.expect ( body.velocity.x == 2.0f && body.velocity.y == 1.0f && body.velocity.z == 4.0f && body.angular_velocity.x == 0.0f && body.angular_velocity.y == 0.0f && body.angular_velocity.z == 3.0f, "keeping its speed and spin exactly, with the speed it left at out of the plane" );
	report.expect ( at.x == 0.5 && at.y == 2.0 && at.z == 0.0, "from where it was in the plane" );

	lathe::rigid_body_3d last;
	bool back = false;

	for ( int32_t tick = 0; tick < 240 && !back; tick++ ) {

		stock::bytes_copy ( &last, world::world_read ( game, one, game.types.rigid_body_3d ), sizeof ( last ) );
		plane_run ( bench, 1 );
		play::handover_read ( game, one, state );
		back = !state.free;

	}

	if ( !report.expect ( back && world::world_has ( game, one, game.types.position_2d ), "a bouncy wall sends it back, and it becomes a 2D body again when it reaches the plane" ) )
		return;

	lathe::rigid_body_2d flat;
	stock::writer line;

	stock::bytes_copy ( &flat, world::world_read ( game, one, game.types.rigid_body_2d ), sizeof ( flat ) );
	at = world::transforms_world ( game, one ).position;
	line.add ( "with the speed across and up the plane and the spin about its normal it had as a 3D body: " ).fixed ( flat.velocity.x, 4 ).letter ( ' ' ).fixed ( flat.velocity.y, 4 ).letter ( ' ' ).fixed ( flat.angular_velocity, 4 );
	report.expect ( flat.velocity.x == last.velocity.x && flat.velocity.y == last.velocity.y && flat.angular_velocity == last.angular_velocity.z && at.z == 0.0, line.get ( ) );

}

void tests::plane_handover_leaves_a_flattened_view_and_comes_back ( check& report ) {

	plane_bench bench;
	world::world& game = bench.game;
	lathe::flatten_3d view;
	lathe::handover_2d state;

	plane_bench_start ( bench );
	view.turn = 90.0f;
	view.ease = 0.0f;
	view.layers = ~( 1u << 5 );
	stock::bytes_copy ( world::world_add ( game, world::world_create ( game ), game.types.flatten_3d ), &view, sizeof ( view ) );

	world::entity wall = plane_box ( game, 2.5, 3.0, 0.0, 0.2f, 40.0f, 40.0f, false );
	world::entity one = plane_flat ( game, 0.0, 3.0, 0.0f );
	const double at [ 3 ] = { 0.0, 3.0, 0.0 };
	float bounce = 1.0f;
	uint32_t apart = 5;

	world::world_remove ( game, one, game.types.position_2d );
	stock::bytes_copy ( world::world_add ( game, one, game.types.position ), at, 24 );
	stock::bytes_copy ( world::world_write ( game, wall, game.types.collider_3d ) + 40, &bounce, 4 );
	stock::bytes_copy ( world::world_write ( game, wall, game.types.collider_3d ) + 44, &apart, 4 );
	plane_run ( bench, 5 );

	stock::vector3d before = world::transforms_world ( game, one ).position;

	report.expect ( before.z < 0.0 && before.x == 0.0, "a body in a view turned a quarter moves across the screen along -z" );
	play::handover_read ( game, one, state );
	state.leave = 3.0f;
	play::handover_write ( game, one, state );
	play::handover_all ( game );
	play::handover_read ( game, one, state );

	lathe::rigid_body_3d body;

	if ( !report.expect ( state.free && state.flattened && state.normal.x == 1.0f, "it leaves the view toward the camera, the view's own normal" ) )
		return;

	stock::bytes_copy ( &body, world::world_read ( game, one, game.types.rigid_body_3d ), sizeof ( body ) );
	report.expect ( body.velocity.x == 3.0f && body.velocity.y == 1.0f && body.velocity.z == -2.0f, "carrying its speed across the screen, along the view's right axis" );

	bool back = false;

	for ( int32_t tick = 0; tick < 240 && !back; tick++ ) {

		plane_run ( bench, 1 );
		play::handover_read ( game, one, state );
		back = !state.free;

	}

	stock::vector3d after = world::transforms_world ( game, one ).position;

	report.expect ( back && !world::world_has ( game, one, game.types.position_2d ) && stock::abs ( after.x ) < 1.0e-9, "it bounces back and joins the flattened view again at the depth it left" );

}

void tests::plane_actions_hold_a_body_and_send_one_out ( check& report ) {

	journal_bench bench;
	workshop::action_registry registry;
	workshop::action_context at;
	play::play_state play;
	stock::list < code::module_entry > modules;

	journal_bench_start ( bench );
	workshop::actions_builtin ( registry );
	at.doc = &bench.doc;

	uint64_t crate = workshop::journal_create ( bench.doc );
	uint64_t card = workshop::journal_create ( bench.doc );

	workshop::journal_add ( bench.doc, crate, "position" );
	workshop::journal_add ( bench.doc, card, "position_2d" );
	workshop::journal_add ( bench.doc, card, "rigid_body_2d" );
	workshop::journal_add ( bench.doc, card, "collider_2d" );
	report.expect ( !workshop::actions_command ( registry, at, stock::writer ( ).add ( "plane_hold id=@" ).natural ( crate ).get ( ) ).fine, "plane_hold refuses an entity with no 3D body" );
	workshop::journal_add ( bench.doc, crate, "rigid_body_3d" );

	int32_t steps = bench.doc.at;
	workshop::action_result held = workshop::actions_command ( registry, at, stock::writer ( ).add ( "plane_hold facing=x id=@" ).natural ( crate ).get ( ) );
	world::entity one = world::scenes_find ( bench.game, crate );
	lathe::plane_3d plane;

	if ( held.fine && world::world_has ( bench.game, one, bench.game.types.plane_3d ) )
		stock::bytes_copy ( &plane, world::world_read ( bench.game, one, bench.game.types.plane_3d ), sizeof ( plane ) );

	report.expect ( held.fine && plane.across.z == -1.0f && plane.up.y == 1.0f && bench.doc.at == steps + 1, held.fine ? "plane_hold facing x holds it to the plane across z and up, as one step" : held.message.get ( ) );

	at.play = &play;
	at.modules = &modules;

	if ( !report.expect ( workshop::actions_command ( registry, at, "play_start paused=true" ).fine, "the scene plays" ) )
		return;

	workshop::action_result sent = workshop::actions_command ( registry, at, stock::writer ( ).add ( "handover_leave speed=3 id=@" ).natural ( card ).get ( ) );
	lathe::handover_2d state;

	workshop::actions_command ( registry, at, "play_step ticks=1" );
	play::handover_read ( *play.in, world::scenes_find ( *play.in, card ), state );
	report.expect ( sent.fine && state.free && world::world_has ( *play.in, world::scenes_find ( *play.in, card ), play.in->types.rigid_body_3d ), sent.fine ? "handover_leave sends a 2D body out of its plane on the next tick" : sent.message.get ( ) );
	workshop::actions_command ( registry, at, "play_stop" );

}

void tests::plane_tests ( suite& into ) {

	into.add ( "plane_types_match_the_sdk", plane_types_match_the_sdk );
	into.add ( "plane_holds_a_body_on_a_turned_plane", plane_holds_a_body_on_a_turned_plane );
	into.add ( "plane_lets_it_spin_only_about_its_normal", plane_lets_it_spin_only_about_its_normal );
	into.add ( "plane_slope_across_the_plane_cannot_push_it_out", plane_slope_across_the_plane_cannot_push_it_out );
	into.add ( "plane_handover_keeps_speed_and_spin_out_and_back", plane_handover_keeps_speed_and_spin_out_and_back );
	into.add ( "plane_handover_leaves_a_flattened_view_and_comes_back", plane_handover_leaves_a_flattened_view_and_comes_back );
	into.add ( "plane_actions_hold_a_body_and_send_one_out", plane_actions_hold_a_body_and_send_one_out );

}