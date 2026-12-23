#include "physics/soft/softness/softness.h"
#include "physics/soft/blowing/blowing.h"
#include "physics/soft/folding/folding.h"
#include "physics/soft/pressing/pressing.h"
#include "physics/soft/squeezing/squeezing.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/trigonometry/trigonometry.h"

void physics::softness_start ( const soft_form& form, const pose& at, stock::vector3 block, soft_state& of ) {

	of = soft_state ( );
	of.from = softness_origin ( at.position );

	for ( stock::vector3 point : form.rest )
		of.points.push ( pose_point ( { at.position - of.from, at.rotation }, point ) );

	of.from = of.from + block;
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

	placed.from = frames_block ( stock::precise ( of.from ) );

	for ( stock::vector3& point : placed.points )
		point = point + ( of.from - placed.from );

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

	softness_open ( of, run );

	if ( softness_asleep ( in, of, pins, rule ) )
		return;

	softness_ready ( in, form, rule, zones, pins, of, step, rule.rate, run );

	for ( int32_t slice = 1; slice <= run.slices; slice++ ) {

		softness_slide ( in, form, rule, of, run, slice );
		softness_speed ( of, run );

	}

	softness_keep ( in.settings, of, run, step );

}

void physics::softness_open ( soft_state& of, soft_run& run ) {

	run = soft_run ( );
	softness_settle ( of );
	of.before = of.points;

}

void physics::softness_ready ( const space& in, const soft_form& form, const soft_rule& rule, const stock::list < zone >& zones, const stock::list < soft_pin >& pins, const soft_state& of, float step, float rate, soft_run& run ) {

	run.slices = stock::max ( stock::round_to_int32 ( step * rate + 0.4f ), 1 );
	run.slice = step / static_cast < float > ( run.slices );
	run.pins = pins;

	soft_state placed = softness_placed ( of );

	for ( soft_pin& pin : run.pins )
		pin.to = pin.to - ( of.from - pin.block );

	softness_load ( form, of, run.pins, run );
	blowing_gather ( in, form, rule, zones, placed, step, run );

	if ( rule.collide )
		pressing_gather ( in, form, rule, placed, step, run );

	for ( soft_body& one : run.bodies )
		one.place.position = one.place.position - ( of.from - placed.from );

	if ( rule.folds )
		folding_gather ( form, rule, of, step, run );

	run.gravity = space_pull ( in, rule.frame, of.from, 1.0f );
	run.pull = space_pull ( in, rule.frame, of.from, rule.gravity_scale );

}

void physics::softness_slide ( const space& in, const soft_form& form, const soft_rule& rule, soft_state& of, soft_run& run, int32_t slice ) {

	softness_blow ( form, of, run );
	softness_blow_hair ( form, of, run );
	softness_move ( rule, of, run, slice );
	softness_hold ( form, rule, of.from - rule.block, run, slice );
	softness_carry ( run );
	softness_links ( form, run );
	softness_bends ( form, run );
	softness_folds ( form.fold_rows, run );
	squeezing_cells ( form.cell_rows, run );
	folding_part ( form, rule, run );
	pressing_part ( in, form, rule, run );
	softness_guard ( form, rule, of.from - rule.block, run, slice );

}

void physics::softness_speed ( soft_state& of, const soft_run& run ) {

	for ( int32_t i = 0; i < of.points.count ( ); i++ )
		of.velocities [ i ] = ( run.points [ i ].at - run.start [ i ].at ) / run.slice;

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

	stock::vector3 block = frames_block ( stock::precise ( of.from ) );
	stock::vector3 from = of.from - block;
	bounds box;

	for ( int32_t i = 0; i < of.points.count ( ); i++ )
		box = bounds_add ( bounds_add ( box, of.points [ i ] + from ), of.points [ i ] + from + of.velocities [ i ] * step );

	return bounds_shifted ( box, block );

}

bool physics::softness_asleep ( const space& in, const soft_state& of, const stock::list < soft_pin >& pins, const soft_rule& rule ) {

	if ( !in.settings.sleeping || of.quiet < in.settings.sleep_after )
		return false;

	for ( const soft_pin& pin : pins )
		if ( stock::length ( pin.to - ( of.from - pin.block ) - of.points [ pin.point ] ) > SOFTNESS_STILL )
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

void physics::softness_blow_hair ( const soft_form& form, soft_state& of, const soft_run& run ) {

	for ( int32_t i = 0; i < form.links.count ( ) && form.hair.points > 0; i++ ) {

		const soft_link& link = form.links [ i ];
		const soft_air& air = run.airs [ i ];
		stock::vector3 along = stock::normalize ( run.points [ link.points [ 1 ] ].at - run.points [ link.points [ 0 ] ].at );
		stock::vector3 passing = air.wind - ( of.velocities [ link.points [ 0 ] ] + of.velocities [ link.points [ 1 ] ] ) * 0.5f;
		stock::vector3 across = passing - along * stock::dot ( passing, along );
		float force = air.density * SOFTNESS_ROUND * 0.5f * form.hair.width * link.rest * stock::length ( across ) * 0.5f * run.slice;

		for ( int32_t point : link.points ) {

			float change = force * run.points [ point ].light;

			of.velocities [ point ] = of.velocities [ point ] + across * ( change / ( 1.0f + change ) );

		}

	}

}

void physics::softness_hold ( const soft_form& form, const soft_rule& rule, stock::vector3 from, soft_run& run, int32_t slice ) {

	pose place = softness_ride ( rule, from, run, slice );

	for ( int32_t i = 0; i < form.hair.holds.count ( ); i++ ) {

		soft_point& one = run.points [ i ];
		float firm = one.light * form.hair.holds [ i ] * run.slice * run.slice;

		one.at = stock::lerp ( one.at, pose_point ( place, form.rest [ i ] ), firm / ( 1.0f + firm ) );

	}

}

void physics::softness_guard ( const soft_form& form, const soft_rule& rule, stock::vector3 from, soft_run& run, int32_t slice ) {

	if ( form.hair.holds.empty ( ) )
		return;

	pose place = softness_ride ( rule, from, run, slice );
	stock::vector3 half = form.hair.ball;

	for ( int32_t i = 0; i < form.hair.holds.count ( ); i++ ) {

		stock::vector3 at = pose_point_back ( place, run.points [ i ].at );
		bool moved = false;

		if ( !( run.points [ i ].light > 0.0f ) )
			continue;

		if ( half.x > 0.0f ) {

			stock::vector3 wide = half + stock::vector3 { rule.thickness, rule.thickness, rule.thickness };
			float deep = stock::length ( stock::vector3 { at.x / wide.x, at.y / wide.y, at.z / wide.z } );

			if ( deep < 1.0f && deep > 0.0f ) {

				at = at / deep;
				moved = true;

			}

		}

		for ( const soft_guard& guard : rule.guards ) {

			stock::vector3 along = guard.b - guard.a;
			float part = stock::clamp ( stock::dot ( at - guard.a, along ) / stock::max ( stock::length_squared ( along ), SOFTNESS_TINY ), 0.0f, 1.0f );
			stock::vector3 out = at - guard.a - along * part;
			float apart = stock::length ( out );
			float wide = guard.radius + rule.thickness;

			if ( apart >= wide || !( apart > 0.0f ) )
				continue;

			at = at + out * ( wide / apart - 1.0f );
			moved = true;

		}

		if ( moved )
			run.points [ i ].at = pose_point ( place, at );

	}

}

physics::pose physics::softness_ride ( const soft_rule& rule, stock::vector3 from, const soft_run& run, int32_t slice ) {

	float passed = static_cast < float > ( slice ) / static_cast < float > ( run.slices );

	return { stock::lerp ( rule.from.position, rule.to.position, passed ) - from, stock::nlerp ( rule.from.rotation, rule.to.rotation, passed ) };

}

void physics::softness_move ( const soft_rule& rule, const soft_state& of, soft_run& run, int32_t slice ) {

	float keep = 1.0f / ( 1.0f + rule.damping * run.slice );
	float passed = static_cast < float > ( slice ) / static_cast < float > ( run.slices );

	for ( int32_t i = 0; i < of.points.count ( ); i++ ) {

		soft_point& one = run.points [ i ];

		run.start [ i ] = one;

		if ( one.light > 0.0f )
			one.at = one.at + ( of.velocities [ i ] + ( run.pulls.empty ( ) ? run.pull : run.pull + run.pulls [ i ] ) * run.slice ) * ( keep * run.slice );

	}

	for ( int32_t i = 0; i < run.pins.count ( ); i++ )
		run.points [ run.pins [ i ].point ].at = stock::lerp ( run.from [ i ], run.pins [ i ].to, passed );

}

void physics::softness_carry ( soft_run& run ) {

	for ( soft_body& one : run.bodies ) {

		stock::vector3 center = pose_point ( one.place, one.local_center );

		one.velocity = one.velocity + run.gravity * ( one.gravity * run.slice );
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
			now.held = stock::wide_max ( light_a + light_b + rows [ i ].give * scale - shared * run.chain [ i ].back, tiny );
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

void physics::softness_bends ( const soft_form& form, soft_run& run ) {

	soft_point* points = run.points.data ( );
	stock::wide_float scale = stock::wide_all ( 1.0f / ( run.slice * run.slice ) );
	stock::wide_float tiny = stock::wide_all ( SOFTNESS_TINY );
	stock::wide_float two = stock::wide_all ( 2.0f );
	int32_t count = form.hair.points - 2;

	for ( int32_t first = 0; first < form.hair.bends.count ( ); first += count ) {

		const fold_lanes* rows = &form.hair.bends [ first ];
		stock::wide_float share = rows [ 0 ].shares [ 0 ];

		run.bends.resize ( count + 2 );

		bend_step* steps = run.bends.data ( );

		for ( int32_t k = 0; k < count + 2; k++ )
			steps [ k ].light = forms_take ( points, k < count ? rows [ k ].points [ 0 ] : rows [ count - 1 ].points [ k - count + 1 ], steps [ k ].at );

		for ( int32_t k = 0; k < count; k++ ) {

			bend_step& now = steps [ k ];
			const bend_step& next = steps [ k + 1 ];
			const bend_step& last = steps [ k + 2 ];
			stock::wide_vector3 bent = ( now.at - next.at * two + last.at ) * share;
			stock::wide_float size = stock::wide_sqrt ( dot ( bent, bent ) );
			stock::wide_float held = ( now.light + next.light * 4.0f + last.light ) * share * share + rows [ k ].give * scale;

			bent = bent * stock::wide_pick ( size > tiny, 1.0f - rows [ k ].rest / stock::wide_max ( size, tiny ), stock::wide_float { } );
			now.near = stock::wide_float { };
			now.far = stock::wide_float { };

			if ( k > 1 ) {

				const bend_step& before = steps [ k - 2 ];

				now.far = now.light * share * share / before.held;
				held = held - now.far * now.far * before.held;
				bent = bent - before.pull * now.far;

			}

			if ( k > 0 ) {

				const bend_step& before = steps [ k - 1 ];
				stock::wide_float shared = ( now.light + next.light ) * share * share * -2.0f;

				if ( k > 1 )
					shared = shared - now.far * steps [ k - 2 ].held * before.near;

				now.near = shared / before.held;
				held = held - now.near * now.near * before.held;
				bent = bent - before.pull * now.near;

			}

			now.held = stock::wide_max ( held, tiny );
			now.pull = bent;

		}

		for ( int32_t k = count - 1; k >= 0; k-- ) {

			steps [ k ].pull = steps [ k ].pull * ( 1.0f / steps [ k ].held );

			if ( k + 1 < count )
				steps [ k ].pull = steps [ k ].pull - steps [ k + 1 ].pull * steps [ k + 1 ].near;

			if ( k + 2 < count )
				steps [ k ].pull = steps [ k ].pull - steps [ k + 2 ].pull * steps [ k + 2 ].far;

		}

		for ( int32_t k = 0; k < count + 2; k++ ) {

			stock::wide_vector3 moved = { };

			if ( k < count )
				moved = steps [ k ].pull;

			if ( k > 0 && k <= count )
				moved = moved - steps [ k - 1 ].pull * two;

			if ( k > 1 )
				moved = moved + steps [ k - 2 ].pull;

			forms_give ( points, k < count ? rows [ k ].points [ 0 ] : rows [ count - 1 ].points [ k - count + 1 ], steps [ k ].at - moved * ( share * steps [ k ].light ), steps [ k ].light );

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