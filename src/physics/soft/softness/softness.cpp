#include "physics/soft/softness/softness.h"
#include "physics/soft/blowing/blowing.h"
#include "physics/soft/folding/folding.h"
#include "physics/soft/pressing/pressing.h"
#include "physics/soft/squeezing/squeezing.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/trigonometry/trigonometry.h"

void physics::softness_start ( const soft_form& form, const pose& at, soft_state& of ) {

	of = soft_state ( );
	of.from = softness_origin ( at.position );

	for ( stock::vector3 point : form.rest )
		of.points.push ( pose_point ( { at.position - of.from, at.rotation }, point ) );

	of.before = of.points;
	of.velocities.resize ( of.points.count ( ) );

}

stock::vector3 physics::softness_origin ( stock::vector3 near ) {

	if ( stock::length ( near ) < SOFTNESS_FAR )
		return { };

	return { stock::round ( near.x ), stock::round ( near.y ), stock::round ( near.z ) };

}

void physics::softness_settle ( soft_state& of ) {

	stock::vector3 shift = softness_origin ( of.points [ 0 ] );

	of.from = of.from + shift;

	for ( stock::vector3& point : of.points )
		point = point - shift;

}

physics::soft_state physics::softness_placed ( const soft_state& of ) {

	soft_state placed = of;

	placed.from = { };

	for ( stock::vector3& point : placed.points )
		point = point + of.from;

	return placed;

}

void physics::softness_ruffle ( const soft_form& form, soft_state& of ) {

	float uneven = 0.0f;

	for ( const soft_link& link : form.links )
		uneven += link.rest * SOFTNESS_UNEVEN / static_cast < float > ( form.links.count ( ) );

	for ( int32_t i = 0; i < of.points.count ( ); i++ ) {

		float turn = stock::fmod ( static_cast < float > ( i ) * SOFTNESS_TURN, 2.0f * stock::pi_float );
		float side = stock::fraction ( static_cast < float > ( i ) * stock::sqrt ( 2.0f ) ) * 2.0f - 1.0f;

		of.points [ i ] = of.points [ i ] + stock::vector3 { stock::cos ( turn ), stock::sin ( turn ), side } * uneven;

	}

}

void physics::softness_solve ( const space& in, const soft_form& form, const soft_rule& rule, const stock::list < zone >& zones, const stock::list < soft_pin >& pins, soft_state& of, float step, soft_run& run ) {

	run = soft_run ( );
	softness_settle ( of );
	of.before = of.points;

	if ( softness_asleep ( in, of, pins, rule ) )
		return;

	run.slices = stock::max ( stock::round_to_int32 ( step * rule.rate + 0.4f ), 1 );
	run.slice = step / static_cast < float > ( run.slices );

	soft_state placed = softness_placed ( of );
	stock::list < soft_pin > held = pins;

	for ( soft_pin& pin : held )
		pin.to = pin.to - of.from;

	softness_load ( form, of, held, run );
	blowing_gather ( in, form, rule, zones, placed, step, run );

	if ( rule.collide )
		pressing_gather ( in, form, rule, placed, step, run );

	for ( soft_body& one : run.bodies )
		one.place.position = one.place.position - of.from;

	if ( rule.folds )
		folding_gather ( form, rule, of, step, run );

	stock::vector3 gravity = space_pull ( in, rule.frame, of.from, 1.0f );
	stock::vector3 pull = space_pull ( in, rule.frame, of.from, rule.gravity_scale );

	for ( int32_t slice = 1; slice <= run.slices; slice++ ) {

		softness_blow ( form, of, run );
		softness_move ( rule, pull, held, of, run, slice );
		softness_carry ( gravity, run );
		softness_links ( form, run );
		softness_folds ( form.fold_rows, run );
		squeezing_cells ( form.cell_rows, run );
		folding_part ( form, rule, run );
		pressing_part ( in, form, rule, run );

		for ( int32_t i = 0; i < of.points.count ( ); i++ )
			of.velocities [ i ] = ( run.points [ i ].at - run.start [ i ].at ) / run.slice;

	}

	softness_keep ( in.settings, of, run, step );

}

void physics::softness_finish ( space& in, const soft_run& run, float step ) {

	for ( const soft_body& one : run.bodies ) {

		if ( !one.touched || in.bodies [ one.index ].kind != body_kind::DYNAMIC )
			continue;

		if ( !in.bodies [ one.index ].sleeping )
			space_push ( in, one.index, one.push / step, one.twist / step );
		else if ( !run.calm )
			space_wake ( in, one.index );

	}

}

physics::bounds physics::softness_box ( const soft_state& of, float step ) {

	bounds box;

	for ( int32_t i = 0; i < of.points.count ( ); i++ )
		box = bounds_add ( bounds_add ( box, of.points [ i ] + of.from ), of.points [ i ] + of.from + of.velocities [ i ] * step );

	return box;

}

bool physics::softness_asleep ( const space& in, const soft_state& of, const stock::list < soft_pin >& pins, const soft_rule& rule ) {

	if ( !in.settings.sleeping || of.quiet < in.settings.sleep_after )
		return false;

	for ( const soft_pin& pin : pins )
		if ( stock::length ( pin.to - of.from - of.points [ pin.point ] ) > SOFTNESS_STILL )
			return false;

	stock::list < int32_t > found;

	if ( rule.collide )
		pressing_near ( in, rule, bounds_grow ( softness_box ( of, 0.0f ), rule.thickness + SOFTNESS_PRESS_ROOM ), found );

	for ( int32_t index : found ) {

		const body& one = in.bodies [ index ];

		if ( one.kind != body_kind::STATIC && !one.sleeping && ( one.kind == body_kind::DYNAMIC || stock::length ( one.velocity ) + stock::length ( one.angular_velocity ) > 0.0f ) )
			return false;

	}

	return true;

}

void physics::softness_load ( const soft_form& form, const soft_state& of, const stock::list < soft_pin >& pins, soft_run& run ) {

	run.points.reserve ( of.points.count ( ) + 1 );

	for ( int32_t i = 0; i < of.points.count ( ); i++ )
		run.points.push ( { of.points [ i ], form.light [ i ] } );

	run.points.push ( soft_point ( ) );

	for ( const soft_pin& pin : pins ) {

		run.points [ pin.point ].light = 0.0f;
		run.from.push ( of.points [ pin.point ] );

	}

	run.start = run.points;

}

void physics::softness_blow ( const soft_form& form, soft_state& of, const soft_run& run ) {

	for ( int32_t i = 0; i < form.faces.count ( ); i++ ) {

		const soft_face& face = form.faces [ i ];
		const soft_air& air = run.airs [ i ];
		stock::vector3 a = run.points [ face.points [ 0 ] ].at;
		stock::vector3 across = stock::cross ( run.points [ face.points [ 1 ] ].at - a, run.points [ face.points [ 2 ] ].at - a );
		float size = stock::length ( across );

		if ( size <= SOFTNESS_TINY || !( air.density > 0.0f ) )
			continue;

		stock::vector3 normal = across / size;
		stock::vector3 passing = air.wind - ( of.velocities [ face.points [ 0 ] ] + of.velocities [ face.points [ 1 ] ] + of.velocities [ face.points [ 2 ] ] ) / 3.0f;
		float through = stock::dot ( passing, normal );
		float force = air.density * 0.5f * size * stock::abs ( through ) * 0.5f * run.slice / 3.0f;

		for ( int32_t point : face.points ) {

			float change = force * run.points [ point ].light;

			of.velocities [ point ] = of.velocities [ point ] + normal * ( through * change / stock::max ( change * SOFTNESS_FACES, 1.0f ) );

		}

	}

}

void physics::softness_move ( const soft_rule& rule, stock::vector3 gravity, const stock::list < soft_pin >& pins, soft_state& of, soft_run& run, int32_t slice ) {

	float keep = 1.0f / ( 1.0f + rule.damping * run.slice );
	float passed = static_cast < float > ( slice ) / static_cast < float > ( run.slices );

	for ( int32_t i = 0; i < of.points.count ( ); i++ ) {

		soft_point& one = run.points [ i ];

		run.start [ i ] = one;

		if ( one.light > 0.0f )
			one.at = one.at + ( of.velocities [ i ] + ( run.pulls.empty ( ) ? gravity : gravity + run.pulls [ i ] ) * run.slice ) * ( keep * run.slice );

	}

	for ( int32_t i = 0; i < pins.count ( ); i++ )
		run.points [ pins [ i ].point ].at = stock::lerp ( run.from [ i ], pins [ i ].to, passed );

}

void physics::softness_carry ( stock::vector3 gravity, soft_run& run ) {

	for ( soft_body& one : run.bodies ) {

		stock::vector3 center = pose_point ( one.place, one.local_center );

		one.velocity = one.velocity + gravity * ( one.gravity * run.slice );
		one.place.rotation = frames_integrate ( one.place.rotation, one.spin, run.slice );
		one.place.position = center + one.velocity * run.slice - pose_vector ( one.place, one.local_center );

	}

}

void physics::softness_links ( const soft_form& form, soft_run& run ) {

	soft_point* points = run.points.data ( );
	stock::wide_float scale = stock::wide_all ( 1.0f / ( run.slice * run.slice ) );
	stock::wide_float tiny = stock::wide_all ( SOFTNESS_TINY );

	for ( const chain_lanes& chain : form.chain_rows ) {

		const link_lanes* rows = &form.link_rows [ chain.first ];
		stock::wide_vector3 a;
		stock::wide_vector3 b;
		stock::wide_float light_a = forms_take ( points, rows [ 0 ].points [ 0 ], a );
		stock::wide_float light_b = { };

		run.chain.resize ( chain.count + 1 );

		for ( int32_t i = 0; i < chain.count; i++ ) {

			chain_step& now = run.chain [ i + 1 ];
			const chain_step& before = run.chain [ i ];

			light_b = forms_take ( points, rows [ i ].points [ 1 ], b );

			stock::wide_vector3 apart = b - a;
			stock::wide_float length = stock::wide_sqrt ( dot ( apart, apart ) );

			now.way = apart * ( 1.0f / stock::wide_max ( length, tiny ) );

			stock::wide_float shared = i > 0 ? light_a * dot ( before.way, now.way ) : stock::wide_float { };

			run.chain [ i ].back = shared / before.held;
			now.held = light_a + light_b + rows [ i ].give * scale - shared * run.chain [ i ].back;
			now.pull = ( length - rows [ i ].rest + shared * before.pull ) / now.held;
			a = b;
			light_a = light_b;

		}

		stock::wide_float after = { };

		for ( int32_t i = chain.count - 1; i >= 0; i-- ) {

			chain_step& now = run.chain [ i + 1 ];
			stock::wide_float pull = now.pull + now.back * after;

			light_b = forms_take ( points, rows [ i ].points [ 1 ], b );
			forms_give ( points, rows [ i ].points [ 1 ], b - now.way * ( pull * light_b ), light_b );
			light_a = forms_take ( points, rows [ i ].points [ 0 ], a );
			forms_give ( points, rows [ i ].points [ 0 ], a + now.way * ( pull * light_a ), light_a );
			after = pull;
			now.back = stock::wide_float { };

		}

	}

}

void physics::softness_folds ( const stock::list < fold_lanes >& rows, soft_run& run ) {

	soft_point* points = run.points.data ( );
	stock::wide_float scale = stock::wide_all ( 1.0f / ( run.slice * run.slice ) );
	stock::wide_float tiny = stock::wide_all ( SOFTNESS_TINY );

	for ( const fold_lanes& row : rows ) {

		stock::wide_vector3 at [ 4 ];
		stock::wide_float light [ 4 ];

		for ( int32_t c = 0; c < 4; c++ )
			light [ c ] = forms_take ( points, row.points [ c ], at [ c ] );

		stock::wide_vector3 bent = ( at [ 0 ] - at [ 3 ] ) * row.shares [ 0 ] + ( at [ 1 ] - at [ 3 ] ) * row.shares [ 1 ] + ( at [ 2 ] - at [ 3 ] ) * row.shares [ 2 ];
		stock::wide_float size = stock::wide_sqrt ( dot ( bent, bent ) );
		stock::wide_float held = row.give * scale;

		for ( int32_t c = 0; c < 4; c++ )
			held = held + light [ c ] * row.shares [ c ] * row.shares [ c ];

		held = held * size;

		stock::wide_float push = stock::wide_pick ( held > tiny, ( size - row.rest ) / stock::wide_max ( held, tiny ), stock::wide_float { } );

		for ( int32_t c = 0; c < 4; c++ )
			forms_give ( points, row.points [ c ], at [ c ] - bent * ( push * light [ c ] * row.shares [ c ] ), light [ c ] );

	}

}

void physics::softness_keep ( const space_settings& settings, soft_state& of, soft_run& run, float step ) {

	float fastest = 0.0f;

	for ( int32_t i = 0; i < of.points.count ( ); i++ ) {

		fastest = stock::max ( fastest, stock::length ( run.points [ i ].at - of.points [ i ] ) );
		of.points [ i ] = run.points [ i ].at;

	}

	of.quiet = fastest > settings.sleep_speed * step || run.gusty ? 0.0f : of.quiet + step;

	run.calm = settings.sleeping && of.quiet >= settings.sleep_after;

}