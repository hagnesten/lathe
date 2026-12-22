#include "tests/pieces_tests/pieces_tests.h"
#include "tests/journal_tests/journal_tests.h"
#include "tests/physics_tests/physics_tests.h"
#include "physics/dynamics/pieces/pieces.h"
#include "physics/dynamics/queries/queries.h"
#include "play/bodies/bodies.h"
#include "play/probing/probing.h"
#include "play/sharing/sharing.h"
#include "world/links/hierarchy/hierarchy.h"
#include "workshop/actions/actions.h"
#include "stock/math/scalar/scalar.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/writer/writer.h"

physics::shape tests::pieces_moved ( physics::shape form, float x, float y, float z ) {

	form.offset.position = { x, y, z };

	return form;

}

int32_t tests::pieces_add ( physics::space& in, const stock::list < physics::shape >& forms, const physics::pose& at, physics::body_kind kind ) {

	physics::body_definition made;

	made.kind = kind;
	made.position = at.position;
	made.rotation = at.rotation;
	made.collider = forms [ 0 ];

	for ( int32_t i = 1; i < forms.count ( ); i++ )
		made.extras.push ( forms [ i ] );

	return physics::space_add_body ( in, made );

}

world::entity tests::pieces_under ( world::world& game, world::entity above, double x, double y, double z, float width, float height, float depth ) {

	world::entity one = bodies_solid ( game, x, y, z, TYPES_COLLIDER_BOX, false );
	const float size [ 3 ] = { width, height, depth };
	uint8_t* cell = world::world_write ( game, one, game.types.collider_3d );

	stock::bytes_copy ( cell + __builtin_offsetof ( lathe::collider_3d, size ), size, 12 );
	cell [ __builtin_offsetof ( lathe::collider_3d, part ) ] = 1;
	world::hierarchy_set_parent ( game, one, above, 0 );

	return one;

}

void tests::pieces_weigh_as_the_sum_of_their_shapes ( check& report ) {

	physics::space world;
	physics::space_settings settings;
	stock::list < physics::shape > forms;
	physics::shape cube = physics_box ( 0.5f, 0.5f, 0.5f );

	physics::space_start ( world, settings );
	cube.density = 3.0f;
	forms.push ( pieces_moved ( cube, 1.0f, 0.0f, 0.0f ) );
	forms.push ( pieces_moved ( cube, 3.0f, 0.0f, 0.0f ) );

	const physics::body& pair = world.bodies [ pieces_add ( world, forms, physics_at ( 0.0f, 5.0f, 0.0f ), physics::body_kind::DYNAMIC ) ];

	report.close ( pair.mass, 6.0, 0.0001, "two cubes of three kilograms weigh six" );
	report.close ( pair.center.x, 2.0, 0.0001, "and balance halfway between them" );
	report.close ( 1.0 / pair.inverse_inertia.columns [ 0 ].x, 1.0, 0.0001, "about the line through both they turn like the two cubes alone, 3 / 6 each" );
	report.close ( 1.0 / pair.inverse_inertia.columns [ 1 ].y, 7.0, 0.0001, "and across it each adds its mass times one meter squared" );
	report.close ( pair.reach, stock::sqrt ( 1.5f * 1.5f + 0.5f ), 0.0001, "the farthest corner is that far from the center" );

	forms.pop ( );
	forms [ 0 ].density = 1.0f;
	cube.density = 3.0f;
	forms.push ( pieces_moved ( cube, 3.0f, 0.0f, 0.0f ) );
	report.close ( world.bodies [ pieces_add ( world, forms, physics_at ( 0.0f, 9.0f, 0.0f ), physics::body_kind::DYNAMIC ) ].center.x, 2.5, 0.0001, "a cube three times as dense draws the center to itself" );

}

void tests::pieces_stand_and_tip_by_their_common_center ( check& report ) {

	physics::space world;
	physics::space_settings settings;
	stock::list < physics::shape > table;
	stock::list < physics::shape > crane;

	physics::space_start ( world, settings );
	solver_ground ( world );
	table.push ( pieces_moved ( physics_box ( 0.6f, 0.05f, 0.4f ), 0.0f, 0.75f, 0.0f ) );

	for ( int32_t i = 0; i < 4; i++ )
		table.push ( pieces_moved ( physics_box ( 0.05f, 0.35f, 0.05f ), ( i & 1 ) ? 0.5f : -0.5f, 0.35f, ( i & 2 ) ? 0.3f : -0.3f ) );

	crane.push ( pieces_moved ( physics_box ( 0.2f, 0.5f, 0.2f ), 0.0f, 0.5f, 0.0f ) );
	crane.push ( pieces_moved ( physics_box ( 0.6f, 0.1f, 0.2f ), 0.8f, 0.9f, 0.0f ) );

	int32_t standing = pieces_add ( world, table, physics_at ( -4.0f, 0.3f, 0.0f ), physics::body_kind::DYNAMIC );
	int32_t load = solver_add ( world, physics_box ( 0.15f, 0.15f, 0.15f ), physics_at ( -4.0f, 1.6f, 0.0f ), physics::body_kind::DYNAMIC );
	int32_t tipping = pieces_add ( world, crane, physics_at ( 4.0f, 0.0f, 0.0f ), physics::body_kind::DYNAMIC );

	solver_run ( world, 240 );
	report.close ( world.bodies [ standing ].place.position.y, 0.0, 0.006, "a dropped table stands on its four legs" );
	report.close ( stock::rotate ( world.bodies [ standing ].place.rotation, { 0.0f, 1.0f, 0.0f } ).y, 1.0, 0.0001, "level" );
	report.close ( world.bodies [ load ].center.y, 0.95, 0.012, "with a crate on its top" );
	report.close ( stock::rotate ( world.bodies [ tipping ].place.rotation, { 0.0f, 1.0f, 0.0f } ).y, 0.8321, 0.02, "a post with a long arm falls over until the arm reaches the ground, because the two balance outside its foot" );

}

void tests::pieces_leave_the_space_between_them_open ( check& report ) {

	physics::space world;
	physics::space_settings settings;
	stock::list < physics::shape > frame;

	physics::space_start ( world, settings );
	frame.push ( pieces_moved ( physics_box ( 1.0f, 0.1f, 0.3f ), 0.0f, 0.0f, 0.7f ) );
	frame.push ( pieces_moved ( physics_box ( 1.0f, 0.1f, 0.3f ), 0.0f, 0.0f, -0.7f ) );
	frame.push ( pieces_moved ( physics_box ( 0.3f, 0.1f, 0.4f ), 0.7f, 0.0f, 0.0f ) );
	frame.push ( pieces_moved ( physics_box ( 0.3f, 0.1f, 0.4f ), -0.7f, 0.0f, 0.0f ) );
	pieces_add ( world, frame, physics_at ( 0.0f, 1.0f, 0.0f ), physics::body_kind::STATIC );

	int32_t through = solver_add ( world, physics_sphere ( 0.3f ), physics_at ( 0.0f, 2.0f, 0.0f ), physics::body_kind::DYNAMIC );
	int32_t caught = solver_add ( world, physics_sphere ( 0.2f ), physics_at ( 0.7f, 2.0f, 0.0f ), physics::body_kind::DYNAMIC );
	int32_t shot = solver_add ( world, physics_sphere ( 0.05f ), physics_at ( -0.7f, 40.0f, 0.7f ), physics::body_kind::DYNAMIC );

	world.bodies [ shot ].velocity.y = -300.0f;
	solver_run ( world, 30 );
	report.expect ( world.bodies [ shot ].center.y > 1.0f, "a shot at 300 meters a second does not pass through one of the bars" );
	solver_run ( world, 60 );
	report.expect ( world.bodies [ through ].center.y < 0.0f, "a ball falls through the hole in a frame of four bars" );
	report.close ( world.bodies [ caught ].center.y, 1.3, 0.006, "and another rests on a bar" );

}

void tests::pieces_touch_begin_and_end_once ( check& report ) {

	physics::space world;
	physics::space_settings settings;
	stock::list < physics::shape > feet;
	int32_t begins = 0;
	int32_t ends = 0;

	physics::space_start ( world, settings );
	solver_ground ( world );
	feet.push ( pieces_moved ( physics_box ( 0.1f, 0.1f, 0.1f ), -0.5f, 0.0f, 0.0f ) );
	feet.push ( pieces_moved ( physics_box ( 0.1f, 0.1f, 0.1f ), 0.5f, 0.0f, 0.0f ) );

	int32_t one = pieces_add ( world, feet, physics_at ( 0.0f, 0.4f, 0.0f ), physics::body_kind::DYNAMIC );

	for ( int32_t tick = 0; tick < 180; tick++ ) {

		if ( tick == 120 ) {

			physics::space_wake ( world, one );
			world.bodies [ one ].velocity.y = 6.0f;

		}

		solver_run ( world, 1 );

		for ( const physics::contact_event& seen : world.events )
			seen.begin ? begins++ : ends++;

		world.events.clear ( );

		if ( tick == 119 )
			report.expect ( world.contacts.count ( ) == 2, "each foot has its own contact with the ground" );

	}

	report.same ( begins, 1, "two feet that land are one touch" );
	report.same ( ends, 1, "which ends once, when both have left" );

}

void tests::pieces_are_named_by_queries ( check& report ) {

	bodies_bench bench;

	bodies_bench_start ( bench );

	world::world& game = bench.game;
	world::entity post = bodies_solid ( game, 0.0, 0.0, 0.0, TYPES_COLLIDER_BOX, true );
	world::entity arm = pieces_under ( game, post, 3.0, 0.0, 0.0, 1.0f, 1.0f, 1.0f );
	lathe::probe what;
	lathe::hit met;
	lathe::hit several [ 4 ];
	lathe::passage passed [ 4 ];

	auto is = [ ] ( lathe::entity found, world::entity wanted ) {

		return stock::bytes_equal ( &found, &wanted, 8 );

	};

	what.from = { 3.0f, 5.0f, 0.0f };
	what.direction = { 0.0f, -1.0f, 0.0f };
	what.distance = 10.0f;
	report.expect ( play::probing_run ( game, what, &met, nullptr, 1 ) == 1 && is ( met.what, arm ), "a ray that meets a part names the part" );
	report.close ( met.distance, 4.5, 0.0001, "at the part's own surface" );

	what.from = { -5.0f, 0.0f, 0.0f };
	what.direction = { 1.0f, 0.0f, 0.0f };
	what.distance = 20.0f;
	what.kind = lathe::PROBE_THROUGH;
	report.expect ( play::probing_run ( game, what, nullptr, passed, 4 ) == 2 && is ( passed [ 0 ].what, post ) && is ( passed [ 1 ].what, arm ), "a shot through both passes the body's own shape and then the part" );
	report.close ( passed [ 1 ].from, 7.5, 0.0001, "entering the part two and a half meters from the body's center" );

	what.kind = lathe::PROBE_TOUCHING;
	what.from = { 1.5f, 0.0f, 0.0f };
	what.shape.shape = lathe::COLLIDER_BOX;
	what.shape.size = { 3.0f, 0.5f, 0.5f };
	report.expect ( play::probing_run ( game, what, several, nullptr, 4 ) == 1 && is ( several [ 0 ].what, post ), "a box over both finds one body" );

}

void tests::pieces_give_the_same_bits_when_rebuilt ( check& report ) {

	bodies_bench benches [ 3 ];
	jobs::pool workers;

	workers.start ( 4 );
	benches [ 2 ].plan.workers = &workers;

	for ( bodies_bench& bench : benches ) {

		bodies_bench_start ( bench );

		world::entity floor = bodies_solid ( bench.game, 0.0, -0.5, 0.0, TYPES_COLLIDER_BOX, false );

		bodies_size ( bench.game, floor, 40.0f, 1.0f, 40.0f );

		for ( int32_t i = 0; i < 12; i++ ) {

			world::entity body = bodies_solid ( bench.game, 0.3 * ( i % 3 ), 1.0 + 1.3 * i, 0.2 * ( i % 4 ), TYPES_COLLIDER_BOX, true );

			pieces_under ( bench.game, body, 0.9, 0.3, 0.0, 0.8f, 0.4f, 0.4f );
			pieces_under ( bench.game, body, 0.0, 0.3, 0.9, 0.4f, 0.4f, 0.8f );

		}

	}

	bool same = true;

	for ( int32_t tick = 0; tick < 400 && same; tick++ ) {

		bodies_run ( benches [ 0 ], 1 );
		play::sharing_of ( benches [ 1 ].game, false ).built = false;
		bodies_run ( benches [ 1 ], 1 );
		bodies_run ( benches [ 2 ], 1 );

		uint64_t hash = bodies_hash ( benches [ 0 ].game );

		same = report.expect ( hash == bodies_hash ( benches [ 1 ].game ), "a space made anew every tick holds the parts at the same bits" ) && report.expect ( hash == bodies_hash ( benches [ 2 ].game ), "and so does one stepped by four workers" );

	}

	workers.stop ( );

}

void tests::pieces_follow_the_scene ( check& report ) {

	bodies_bench bench;

	bodies_bench_start ( bench );

	world::world& game = bench.game;
	world::entity body = bodies_solid ( game, 0.0, 0.0, 0.0, TYPES_COLLIDER_BOX, true );
	world::entity hinge = bodies_solid ( game, 2.0, 0.0, 0.0, TYPES_COLLIDER_BOX, false );

	world::world_remove ( game, hinge, game.types.collider_3d );
	world::hierarchy_set_parent ( game, hinge, body, 0 );

	world::entity hand = pieces_under ( game, hinge, 1.0, 0.0, 0.0, 1.0f, 1.0f, 1.0f );

	auto pieces = [ & ] ( world::entity of ) {

		play::shared_reading kept ( game, false );
		int32_t at = play::sharing_find ( kept.of, of );

		return at == SPACE_NONE ? 0 : physics::pieces_count ( kept.of.space, kept.of.space.bodies [ at ] );

	};

	auto middle = [ & ] ( ) {

		play::shared_reading kept ( game, false );

		return static_cast < double > ( kept.of.space.bodies [ play::sharing_find ( kept.of, body ) ].center.x );

	};

	report.expect ( pieces ( body ) == 2 && pieces ( hand ) == 0, "a collider marked as a part joins the body above it, past an entity without one" );
	report.close ( middle ( ), 1.5, 0.0001, "three meters out, so two equal cubes balance at one and a half" );

	const double place [ 3 ] = { 4.0, 0.0, 0.0 };

	stock::bytes_copy ( world::world_write ( game, hinge, game.types.position ), place, 24 );
	report.close ( middle ( ), 2.5, 0.0001, "moving the entity between them moves the part" );
	world::world_write ( game, hand, game.types.collider_3d ) [ __builtin_offsetof ( lathe::collider_3d, part ) ] = 0;
	report.expect ( pieces ( body ) == 1 && pieces ( hand ) == 1, "an unmarked collider is a static body of its own" );
	world::world_write ( game, hand, game.types.collider_3d ) [ __builtin_offsetof ( lathe::collider_3d, part ) ] = 1;
	report.expect ( pieces ( body ) == 2 && pieces ( hand ) == 0, "and marking it joins it again" );
	world::hierarchy_set_parent ( game, hinge, world::entity ( ), 0 );
	report.expect ( pieces ( body ) == 1 && pieces ( hand ) == 1, "taken from under the body it stands alone" );
	world::hierarchy_set_parent ( game, hinge, body, 0 );
	report.expect ( pieces ( body ) == 2, "and back under it, it belongs to it" );
	world::hierarchy_destroy_tree ( game, hinge );
	report.expect ( pieces ( body ) == 1, "a part that is destroyed leaves the body" );

}

void tests::pieces_roll_in_the_plane ( check& report ) {

	physics::space world;
	physics::space_settings settings;
	stock::list < physics::shape > forms;
	physics::shape disc = physics_sphere ( 0.5f );
	physics::shape stadium = physics_capsule ( 0.5f, 1.0f );
	physics::body_definition alone;

	physics::space_start ( world, settings );
	disc.flat = true;
	disc.half.z = 0.5f;
	disc.density = 1.0f;
	stadium.flat = true;
	forms.push ( pieces_moved ( disc, -1.0f, 0.0f, 0.0f ) );
	forms.push ( pieces_moved ( disc, 1.0f, 0.0f, 0.0f ) );
	alone.collider = stadium;
	alone.mass = 1.0f;

	const physics::body pair = world.bodies [ pieces_add ( world, forms, physics_at ( 0.0f, 0.0f, 0.0f ), physics::body_kind::DYNAMIC ) ];
	const physics::body one = world.bodies [ physics::space_add_body ( world, alone ) ];

	report.close ( pair.mass, stock::pi * 0.5, 0.0001, "two discs weigh their area" );
	report.close ( 1.0 / ( pair.inverse_inertia.columns [ 2 ].z * pair.mass ), 1.125, 0.0001, "and turn as half a radius squared plus the meter to the middle" );
	report.close ( 1.0 / one.inverse_inertia.columns [ 2 ].z, 0.7361, 0.0002, "a flat capsule turns as the integral over its area" );

}

void tests::pieces_are_made_by_an_action ( check& report ) {

	journal_bench bench;
	workshop::action_registry registry;
	workshop::action_context at;

	journal_bench_start ( bench );
	workshop::actions_builtin ( registry );
	at.doc = &bench.doc;

	workshop::action_result body = workshop::actions_command ( registry, at, "entity_create_3d kind=cube" );
	workshop::action_result ball = workshop::actions_command ( registry, at, stock::writer ( ).add ( "entity_create_3d kind=sphere parent=" ).add ( body.value ).get ( ) );
	stock::text join = stock::text ( stock::writer ( ).add ( "body_add kind=part id=" ).add ( ball.value ).get ( ) );
	world::entity one = world::scenes_find ( bench.game, workshop::actions_id ( ball.value.get ( ) ) );

	report.expect ( !workshop::actions_command ( registry, at, join.get ( ) ).fine, "without a body above there is nothing to be part of" );
	workshop::actions_command ( registry, at, stock::writer ( ).add ( "body_add id=" ).add ( body.value ).get ( ) );

	int32_t steps = bench.doc.at;
	workshop::action_result part = workshop::actions_command ( registry, at, join.get ( ) );

	if ( !report.expect ( part.fine && one.valid ( ) && world::world_has ( bench.game, one, bench.game.types.collider_3d ), part.message.get ( ) ) )
		return;

	const uint8_t* cell = world::world_read ( bench.game, one, bench.game.types.collider_3d );
	world::entity whole = world::scenes_find ( bench.game, workshop::actions_id ( body.value.get ( ) ) );
	stock::list < stock::vector3d > ball_lines;
	stock::list < stock::vector3d > all_lines;

	play::bodies_collider_lines ( bench.game, one, ball_lines );
	play::bodies_collider_lines ( bench.game, whole, all_lines );
	report.expect ( ball_lines.count ( ) > 0 && all_lines.count ( ) == ball_lines.count ( ) + 24, "selecting the body outlines its box and the ball that is part of it" );

	report.expect ( cell [ 0 ] == TYPES_COLLIDER_SPHERE && cell [ __builtin_offsetof ( lathe::collider_3d, part ) ] == 1 && !world::world_has ( bench.game, one, bench.game.types.rigid_body_3d ) && bench.doc.at == steps + 1, "the ball gets a ball collider that is a part, and no body, in one step" );
	report.expect ( !workshop::actions_command ( registry, at, stock::writer ( ).add ( "body_add kind=part id=" ).add ( body.value ).get ( ) ).fine, "a body is not a part" );

}

void tests::pieces_tests ( suite& into ) {

	into.add ( "pieces_weigh_as_the_sum_of_their_shapes", pieces_weigh_as_the_sum_of_their_shapes );
	into.add ( "pieces_stand_and_tip_by_their_common_center", pieces_stand_and_tip_by_their_common_center );
	into.add ( "pieces_leave_the_space_between_them_open", pieces_leave_the_space_between_them_open );
	into.add ( "pieces_touch_begin_and_end_once", pieces_touch_begin_and_end_once );
	into.add ( "pieces_are_named_by_queries", pieces_are_named_by_queries );
	into.add ( "pieces_give_the_same_bits_when_rebuilt", pieces_give_the_same_bits_when_rebuilt );
	into.add ( "pieces_follow_the_scene", pieces_follow_the_scene );
	into.add ( "pieces_roll_in_the_plane", pieces_roll_in_the_plane );
	into.add ( "pieces_are_made_by_an_action", pieces_are_made_by_an_action );

}