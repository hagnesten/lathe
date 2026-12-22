#include "tests/flowing_tests/flowing_tests.h"
#include "stock/math/scalar/scalar.h"
#include "stock/strings/writer/writer.h"
#include "stock/codecs/hashing/hashing.h"

void tests::flowing_fill ( flowing_bench& bench, stock::vector3 from, stock::vector3 to ) {

	float apart = bench.rule.spacing;

	for ( float y = from.y + apart * 0.5f; y < to.y; y += apart )
		for ( float z = from.z + apart * 0.5f; z < to.z; z += apart )
			for ( float x = from.x + apart * 0.5f; x < to.x; x += apart )
				bench.state.points.push ( { x, y, z } );

	bench.state.before = bench.state.points;
	bench.state.velocities.resize ( bench.state.points.count ( ) );

}

int32_t tests::flowing_box ( flowing_bench& bench, stock::vector3 at, stock::vector3 half, float mass ) {

	physics::body_definition made;

	made.kind = mass > 0.0f ? physics::body_kind::DYNAMIC : physics::body_kind::STATIC;
	made.collider.half = half;
	made.position = at;
	made.mass = mass;

	return physics::space_add_body ( bench.space, made );

}

void tests::flowing_tank ( flowing_bench& bench, float half ) {

	flowing_box ( bench, { 0.0f, -0.5f, 0.0f }, { half + 1.0f, 0.5f, half + 1.0f }, 0.0f );

	for ( float side = -1.0f; side <= 1.0f; side += 2.0f ) {

		flowing_box ( bench, { side * ( half + 0.5f ), 1.0f, 0.0f }, { 0.5f, 1.0f, half + 1.0f }, 0.0f );
		flowing_box ( bench, { 0.0f, 1.0f, side * ( half + 0.5f ) }, { half, 1.0f, 0.5f }, 0.0f );

	}

}

void tests::flowing_run ( flowing_bench& bench, int32_t ticks ) {

	bench.rule.touch.rate = 240.0f;
	bench.rule.touch.thickness = bench.rule.spacing * 0.5f;

	for ( int32_t i = 0; i < ticks; i++ ) {

		physics::flow_run run;

		physics::flowing_solve ( bench.space, bench.rule, bench.zones, bench.state, FLOWING_STEP, bench.workers, run );
		physics::softness_finish ( bench.space, run.soft, FLOWING_STEP );
		physics::space_step ( bench.space, FLOWING_STEP );

	}

}

stock::vector3 tests::flowing_middle ( const flowing_bench& bench ) {

	stock::vector3 middle;

	for ( stock::vector3 point : bench.state.points )
		middle = middle + ( point + bench.state.from ) / static_cast < float > ( bench.state.points.count ( ) );

	return middle;

}

float tests::flowing_spread ( const flowing_bench& bench ) {

	stock::vector3 middle = flowing_middle ( bench );
	float most = 0.0f;

	for ( stock::vector3 point : bench.state.points )
		most = stock::max ( most, stock::length ( point + bench.state.from - middle ) );

	return most;

}

void tests::flowing_lies_level ( check& report ) {

	flowing_bench bench;
	float top = 0.0f;
	bool inside = true;

	flowing_tank ( bench, 0.5f );
	flowing_fill ( bench, { -0.5f, 0.0f, -0.5f }, { 0.0f, 1.0f, 0.5f } );
	flowing_run ( bench, 420 );

	for ( stock::vector3 point : bench.state.points ) {

		top = stock::max ( top, point.y );
		inside = inside && stock::abs ( point.x ) < 0.5f && stock::abs ( point.z ) < 0.5f && point.y > 0.0f;

	}

	report.close ( static_cast < double > ( flowing_middle ( bench ).y ), 0.25, 0.008, "half a cubic meter in a tank a meter wide has its middle at a quarter" );
	report.close ( static_cast < double > ( top ), 0.45, 0.07, "and is level at a half" );
	report.expect ( inside, "it stays in the tank" );
	report.expect ( bench.state.quiet >= bench.space.settings.sleep_after, "and comes to rest" );

}

void tests::flowing_floats_what_is_lighter ( check& report ) {

	flowing_bench bench;

	flowing_tank ( bench, 0.6f );
	flowing_fill ( bench, { -0.6f, 0.0f, -0.6f }, { 0.6f, 0.6f, 0.6f } );

	int32_t light = flowing_box ( bench, { -0.2f, 1.0f, 0.1f }, { 0.2f, 0.2f, 0.2f }, 32.0f );
	int32_t heavy = flowing_box ( bench, { 0.35f, 1.0f, -0.35f }, { 0.15f, 0.15f, 0.15f }, 81.0f );

	flowing_run ( bench, 420 );

	double level = 0.6 + ( 0.032 + 0.027 ) / ( 1.2 * 1.2 );

	report.close ( static_cast < double > ( bench.space.bodies [ light ].place.position.y ), level, 0.03, "a crate half as heavy as water floats half under" );
	report.close ( static_cast < double > ( bench.space.bodies [ heavy ].place.position.y ), 0.2, 0.06, "one three times as heavy sinks to the drops that lie on the ground" );

}

void tests::flowing_falls_and_keeps_its_push ( check& report ) {

	flowing_bench bench;

	bench.rule.touch.damping = 0.0f;
	flowing_fill ( bench, { -0.3f, 0.0f, -0.3f }, { 0.3f, 0.6f, 0.3f } );
	flowing_run ( bench, 60 );
	report.close ( static_cast < double > ( flowing_middle ( bench ).y ), 0.3 - 0.5 * 9.81, 0.05, "a block of water falls as anything does" );

	flowing_bench space;

	space.space.settings.gravity = { };
	space.rule.touch.damping = 0.0f;
	flowing_fill ( space, { -1.3f, -0.3f, -0.3f }, { -0.7f, 0.3f, 0.3f } );

	for ( stock::vector3& velocity : space.state.velocities )
		velocity = { 2.0f, 0.0f, 0.0f };

	int32_t crate = flowing_box ( space, { }, { 0.3f, 0.3f, 0.3f }, 100.0f );

	flowing_run ( space, 60 );

	float push = space.space.bodies [ crate ].velocity.x * 100.0f;

	for ( stock::vector3 velocity : space.state.velocities )
		push += velocity.x * physics::flowing_mass ( space.rule );

	report.expect ( space.space.bodies [ crate ].velocity.x > 0.5f, "a jet drives a crate on" );
	report.close ( static_cast < double > ( push ), 216.0 * 2.0, 4.0, "and the two keep the push they had" );

}

void tests::flowing_runs_slower_when_thick ( check& report ) {

	const float thick [ 2 ] = { 1.0f, 200.0f };
	float wide [ 2 ] = { };

	for ( int32_t i = 0; i < 2; i++ ) {

		flowing_bench bench;

		bench.rule.thick = thick [ i ];
		flowing_box ( bench, { 0.0f, -0.5f, 0.0f }, { 5.0f, 0.5f, 5.0f }, 0.0f );
		flowing_fill ( bench, { -0.3f, 0.0f, -0.3f }, { 0.3f, 0.6f, 0.3f } );
		flowing_run ( bench, 45 );
		wide [ i ] = flowing_spread ( bench );

	}

	report.expect ( wide [ 1 ] < 0.8f && wide [ 0 ] > wide [ 1 ] * 1.5f, stock::writer ( ).add ( "water runs apart faster than honey, " ).fixed ( wide [ 0 ], 2 ).add ( " and " ).fixed ( wide [ 1 ], 2 ).add ( " m" ).get ( ) );

}

void tests::flowing_clings_into_a_ball ( check& report ) {

	flowing_bench bench;

	bench.space.settings.gravity = { };
	bench.rule.cling = 20.0f;
	bench.rule.thick = 10.0f;
	flowing_fill ( bench, { -0.4f, -0.2f, -0.2f }, { 0.4f, 0.2f, 0.2f } );

	float before = flowing_spread ( bench );

	flowing_run ( bench, 240 );

	float after = flowing_spread ( bench );

	report.expect ( before > 0.4f && after < 0.3126f * 1.25f, stock::writer ( ).add ( "a bar of water that clings draws together from " ).fixed ( before, 2 ).add ( " to " ).fixed ( after, 2 ).add ( " m around its middle" ).get ( ) );

}

void tests::flowing_goes_the_same_on_every_core ( check& report ) {

	uint64_t hashes [ 2 ] = { };
	jobs::pool workers;

	workers.start ( 3 );

	for ( int32_t i = 0; i < 2; i++ ) {

		flowing_bench bench;

		bench.workers = i > 0 ? &workers : nullptr;
		bench.rule.cling = 2.0f;
		flowing_tank ( bench, 0.5f );
		flowing_fill ( bench, { -0.5f, 0.0f, -0.5f }, { 0.0f, 1.0f, 0.5f } );
		flowing_box ( bench, { 0.2f, 1.4f, 0.0f }, { 0.15f, 0.15f, 0.15f }, 10.0f );
		flowing_run ( bench, 90 );
		hashes [ i ] = stock::hash_bytes ( bench.state.points.data ( ), bench.state.points.count ( ) * 12, physics::space_hash ( bench.space ) );

	}

	workers.stop ( );
	report.same ( hashes [ 0 ], hashes [ 1 ], "a pool moves the same with one worker and with four" );
	report.same ( hashes [ 0 ], FLOWING_POOL_HASH, "and ends in fixed bits" );

}

void tests::flowing_shows_a_closed_surface ( check& report ) {

	flowing_bench bench;
	physics::skin skin;
	float volume = 0.0f;
	float drop = 0.0f;
	float level = 0.0f;
	float along = 1.0f;

	auto inside = [ & ] {

		float whole = 0.0f;

		for ( int32_t i = 0; i < skin.corners.count ( ); i += 3 )
			whole += stock::dot ( skin.points [ skin.corners [ i ] ], stock::cross ( skin.points [ skin.corners [ i + 1 ] ], skin.points [ skin.corners [ i + 2 ] ] ) ) / 6.0f;

		return whole;

	};

	bench.state.points.push ( { 0.03f, 5.0f, 0.0f } );
	physics::skinning_build ( bench.state.points, 0.1f, skin );
	drop = inside ( );
	bench.state.points.clear ( );
	flowing_fill ( bench, { -1.0f, 0.0f, -1.0f }, { 1.0f, 0.5f, 1.0f } );
	physics::skinning_build ( bench.state.points, 0.1f, skin );
	volume = inside ( );

	for ( int32_t i = 0; i < skin.points.count ( ); i++ ) {

		if ( stock::abs ( skin.points [ i ].x ) > 0.6f || stock::abs ( skin.points [ i ].z ) > 0.6f || skin.points [ i ].y < 0.25f )
			continue;

		level = stock::max ( level, stock::abs ( skin.points [ i ].y - 0.4975f ) );
		along = stock::min ( along, skin.normals [ i ].y );

	}

	report.close ( static_cast < double > ( drop ), 0.001, 0.0005, "a drop alone shows about its thousandth of a cubic meter" );
	report.close ( static_cast < double > ( volume ), 2.0, 0.1, "two cubic meters of drops show as two but for their round edges" );
	report.expect ( level < 0.008f && along > 0.99f, stock::writer ( ).add ( "their top is flat, off by " ).fixed ( level, 4 ).add ( " m, and faces up by " ).fixed ( along, 3 ).get ( ) );

}

void tests::flowing_tests ( suite& into ) {

	into.add ( "flowing_lies_level", flowing_lies_level );
	into.add ( "flowing_floats_what_is_lighter", flowing_floats_what_is_lighter );
	into.add ( "flowing_falls_and_keeps_its_push", flowing_falls_and_keeps_its_push );
	into.add ( "flowing_runs_slower_when_thick", flowing_runs_slower_when_thick );
	into.add ( "flowing_clings_into_a_ball", flowing_clings_into_a_ball );
	into.add ( "flowing_goes_the_same_on_every_core", flowing_goes_the_same_on_every_core );
	into.add ( "flowing_shows_a_closed_surface", flowing_shows_a_closed_surface );

}