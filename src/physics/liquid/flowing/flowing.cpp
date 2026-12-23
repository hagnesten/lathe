#include "physics/liquid/flowing/flowing.h"
#include "physics/soft/blowing/blowing.h"
#include "physics/soft/pressing/pressing.h"
#include "stock/math/scalar/scalar.h"

float physics::flowing_mass ( const flow_rule& rule ) {

	return rule.density * rule.spacing * rule.spacing * rule.spacing;

}

void physics::flowing_solve ( const space& in, const flow_rule& rule, const stock::list < zone >& zones, soft_state& of, float step, jobs::pool* workers, flow_run& run ) {

	if ( !flowing_open ( of, run ) || softness_asleep ( in, of, { }, rule.touch ) )
		return;

	flowing_ready ( in, rule, zones, of, step, rule.touch.rate, run );

	for ( int32_t slice = 1; slice <= run.soft.slices; slice++ ) {

		flowing_slide ( in, rule, of, workers, run, slice );
		flowing_speed ( rule, of, workers, run );

	}

	flowing_keep ( in.settings, of, run, step );

}

bool physics::flowing_open ( soft_state& of, flow_run& run ) {

	run = flow_run ( );

	if ( of.points.empty ( ) )
		return false;

	softness_settle ( of );
	of.before = of.points;

	return true;

}

void physics::flowing_ready ( const space& in, const flow_rule& rule, const stock::list < zone >& zones, const soft_state& of, float step, float rate, flow_run& run ) {

	soft_run& soft = run.soft;
	soft_state placed = softness_placed ( of );

	soft.slices = stock::max ( stock::round_to_int32 ( step * rate + 0.4f ), 1 );
	soft.slice = step / static_cast < float > ( soft.slices );
	run.reach = rule.spacing * FLOWING_REACH;
	run.form.light.fill ( of.points.count ( ), 1.0f / flowing_mass ( rule ) );
	run.presses.resize ( of.points.count ( ) );
	run.moves.resize ( of.points.count ( ) );
	flowing_measure ( run );
	softness_load ( run.form, of, { }, soft );
	blowing_gather ( in, run.form, rule.touch, zones, placed, step, soft );

	if ( rule.touch.collide )
		pressing_gather ( in, run.form, rule.touch, placed, step, soft );

	for ( soft_body& one : soft.bodies )
		one.place.position = one.place.position - ( of.from - placed.from );

	soft.gravity = space_pull ( in, rule.touch.frame, of.from, 1.0f );
	soft.pull = space_pull ( in, rule.touch.frame, of.from, rule.touch.gravity_scale );
	run.calm = FLOWING_CALM * stock::sqrt ( stock::length ( soft.pull ) * rule.spacing );
	run.blocks.resize ( ( of.points.count ( ) + FLOWING_GRAIN - 1 ) / FLOWING_GRAIN );

}

void physics::flowing_slide ( const space& in, const flow_rule& rule, const soft_state& of, jobs::pool* workers, flow_run& run, int32_t slice ) {

	softness_move ( rule.touch, of, run.soft, slice );
	softness_carry ( run.soft );
	flowing_sort ( run );
	flowing_each ( run, workers, [ & ] ( int32_t block ) { flowing_find_block ( run, block ); } );

	for ( int32_t pass = 0; pass < FLOWING_PASSES; pass++ ) {

		flowing_walls ( rule, run );
		flowing_each ( run, workers, [ & ] ( int32_t block ) { flowing_press_block ( run, block ); } );
		flowing_each ( run, workers, [ & ] ( int32_t block ) { flowing_move_block ( run, block ); } );
		flowing_push ( rule, run );

	}

	flowing_drag ( rule, run );
	pressing_part ( in, run.form, rule.touch, run.soft );

}

void physics::flowing_speed ( const flow_rule& rule, soft_state& of, jobs::pool* workers, flow_run& run ) {

	softness_speed ( of, run.soft );
	flowing_each ( run, workers, [ & ] ( int32_t block ) { flowing_rub_block ( rule, of, run, block ); } );

	for ( int32_t i = 0; i < of.points.count ( ); i++ )
		of.velocities [ i ] = of.velocities [ i ] + run.moves [ i ];

}

void physics::flowing_keep ( const space_settings& settings, soft_state& of, flow_run& run, float step ) {

	float fastest = 0.0f;
	float whole = 0.0f;

	for ( int32_t i = 0; i < of.points.count ( ); i++ ) {

		float moved = stock::length ( run.soft.points [ i ].at - of.points [ i ] ) / step;

		fastest = stock::max ( fastest, moved );
		whole += moved;
		of.points [ i ] = run.soft.points [ i ].at;

	}

	bool still = fastest < settings.sleep_speed * FLOWING_STRAY && whole < settings.sleep_speed * static_cast < float > ( of.points.count ( ) );

	of.quiet = still ? of.quiet + step : stock::max ( of.quiet - FLOWING_STRAY * step, 0.0f );
	run.soft.calm = settings.sleeping && of.quiet >= settings.sleep_after;

}

void physics::flowing_measure ( flow_run& run ) {

	float below = 0.0f;

	for ( int32_t x = -2; x <= 2; x++ ) {

		for ( int32_t y = -2; y <= 2; y++ ) {

			for ( int32_t z = -2; z <= 2; z++ ) {

				float apart = stock::length ( stock::vector3 { static_cast < float > ( x ), static_cast < float > ( y ), static_cast < float > ( z ) } ) / FLOWING_REACH;
				float room = stock::max ( 1.0f - apart, 0.0f );
				float weight = room * room * room;

				run.rest += weight;
				below += y < 0 ? weight : 0.0f;

			}

		}

	}

	run.wall = below / flowing_beyond ( 0.5f / FLOWING_REACH );

}

float physics::flowing_beyond ( float apart ) {

	float room = stock::clamp ( 1.0f - apart, 0.0f, 1.0f );
	float fifth = room * room * room * room * room;

	return fifth / 20.0f - fifth * room / 30.0f;

}

float physics::flowing_beyond_slope ( float apart ) {

	float room = stock::clamp ( 1.0f - apart, 0.0f, 1.0f );
	float fourth = room * room * room * room;

	return fourth * room / 5.0f - fourth / 4.0f;

}

physics::flow_cell physics::flowing_cell ( stock::vector3 at, float reach ) {

	return { stock::floor_to_int32 ( at.x / reach ), stock::floor_to_int32 ( at.y / reach ), stock::floor_to_int32 ( at.z / reach ) };

}

uint32_t physics::flowing_bucket ( const flow_cell& cell ) {

	uint32_t mixed = static_cast < uint32_t > ( cell.x ) * 73856093u ^ static_cast < uint32_t > ( cell.y ) * 19349663u ^ static_cast < uint32_t > ( cell.z ) * 83492791u;

	return mixed ^ mixed >> 15;

}

void physics::flowing_sort ( flow_run& run ) {

	int32_t count = run.presses.count ( );
	int32_t buckets = 1;

	while ( buckets < count )
		buckets *= 2;

	run.cells.resize ( count );
	run.sorted.resize ( count );
	run.counts.fill ( buckets + 1, 0 );

	for ( int32_t i = 0; i < count; i++ ) {

		run.cells [ i ] = flowing_cell ( run.soft.points [ i ].at, run.reach * FLOWING_ROOM );
		run.counts [ flowing_bucket ( run.cells [ i ] ) % static_cast < uint32_t > ( buckets ) ]++;

	}

	for ( int32_t i = 1; i <= buckets; i++ )
		run.counts [ i ] += run.counts [ i - 1 ];

	for ( int32_t i = count - 1; i >= 0; i-- )
		run.sorted [ --run.counts [ flowing_bucket ( run.cells [ i ] ) % static_cast < uint32_t > ( buckets ) ] ] = i;

}

void physics::flowing_find_block ( flow_run& run, int32_t block ) {

	flow_block& out = run.blocks [ block ];
	const soft_point* points = run.soft.points.data ( );
	uint32_t buckets = static_cast < uint32_t > ( run.counts.count ( ) - 1 );
	int32_t from = block * FLOWING_GRAIN;
	int32_t to = stock::min ( from + FLOWING_GRAIN, run.presses.count ( ) );
	float reach = run.reach * FLOWING_ROOM;

	out.near.clear ( );
	out.firsts.clear ( );

	for ( int32_t i = from; i < to; i++ ) {

		stock::vector3 at = points [ i ].at;
		flow_cell middle = run.cells [ i ];

		out.firsts.push ( out.near.count ( ) );

		for ( int32_t corner = 0; corner < 27; corner++ ) {

			flow_cell cell = { middle.x + corner % 3 - 1, middle.y + corner / 3 % 3 - 1, middle.z + corner / 9 - 1 };
			uint32_t bucket = flowing_bucket ( cell ) % buckets;

			for ( int32_t s = run.counts [ bucket ]; s < run.counts [ bucket + 1 ]; s++ ) {

				int32_t other = run.sorted [ s ];
				const flow_cell& theirs = run.cells [ other ];

				if ( other == i || theirs.x != cell.x || theirs.y != cell.y || theirs.z != cell.z )
					continue;

				stock::vector3 away = at - points [ other ].at;

				if ( stock::dot ( away, away ) < reach * reach )
					out.near.push ( { other } );

			}

		}

	}

	out.firsts.push ( out.near.count ( ) );

}

void physics::flowing_walls ( const flow_rule& rule, flow_run& run ) {

	soft_run& soft = run.soft;

	run.walls.clear ( );
	run.edges.fill ( run.presses.count ( ), flow_edge ( ) );
	run.shared.fill ( soft.bodies.count ( ), 0 );

	for ( const press_spot& spot : soft.spots ) {

		const press_piece& piece = soft.pieces [ spot.piece ];
		const soft_body& one = soft.bodies [ piece.body ];
		pose at = pose_multiply ( one.place, piece.form->offset );
		stock::vector3 point = soft.points [ spot.touch ].at;
		stock::vector3 normal;
		float apart = 0.0f;

		if ( !pressing_feel ( piece, spot, pose_point_back ( at, point ), run.reach, normal, apart ) )
			continue;

		flow_wall& made = run.walls.emplace ( );
		float part = stock::max ( apart, 0.0f ) / run.reach;

		normal = pose_vector ( at, normal );
		made.point = spot.touch;
		made.body = piece.body;
		made.arm = point - normal * apart - pose_point ( one.place, one.local_center );
		made.slope = normal * ( flowing_beyond_slope ( part ) * run.wall / ( run.reach * run.rest ) );
		made.weight = flowing_beyond ( part ) * run.wall / run.rest;
		run.shared [ piece.body ]++;

	}

	float mass = flowing_mass ( rule );

	for ( const flow_wall& wall : run.walls ) {

		flow_edge& edge = run.edges [ wall.point ];
		float square = stock::dot ( wall.slope, wall.slope );

		edge.weight += wall.weight;
		edge.slope = edge.slope + wall.slope;

		if ( square > 0.0f )
			edge.held += square * mass * static_cast < float > ( run.shared [ wall.body ] ) * pressing_light ( soft.bodies [ wall.body ], wall.arm, wall.slope / stock::sqrt ( square ) );

	}

}

void physics::flowing_press_block ( flow_run& run, int32_t block ) {

	flow_block& of = run.blocks [ block ];
	const soft_point* points = run.soft.points.data ( );

	for ( int32_t k = 0; k + 1 < of.firsts.count ( ); k++ ) {

		int32_t i = block * FLOWING_GRAIN + k;
		const flow_edge& edge = run.edges [ i ];
		float full = 1.0f / run.rest + edge.weight;
		float held = edge.held;
		stock::vector3 slope = edge.slope;

		for ( int32_t n = of.firsts [ k ]; n < of.firsts [ k + 1 ]; n++ ) {

			flow_near& near = of.near [ n ];
			stock::vector3 away = points [ i ].at - points [ near.point ].at;
			float apart = stock::length ( away );
			float room = stock::max ( 1.0f - apart / run.reach, 0.0f );
			stock::vector3 way = apart > FRAMES_TINY ? away / apart : stock::vector3 { 0.0f, i < near.point ? 1.0f : -1.0f, 0.0f };

			near.slope = way * ( -3.0f * room * room / ( run.reach * run.rest ) );
			near.weight = room * room * room / run.rest;
			full += near.weight;
			slope = slope + near.slope;
			held += stock::dot ( near.slope, near.slope );

		}

		held += stock::dot ( slope, slope ) + FLOWING_EVEN / ( run.reach * run.reach );
		run.presses [ i ] = stock::max ( full - 1.0f, 0.0f ) / held;

	}

}

void physics::flowing_move_block ( flow_run& run, int32_t block ) {

	const flow_block& of = run.blocks [ block ];

	for ( int32_t k = 0; k + 1 < of.firsts.count ( ); k++ ) {

		int32_t i = block * FLOWING_GRAIN + k;
		stock::vector3 move;

		for ( int32_t n = of.firsts [ k ]; n < of.firsts [ k + 1 ]; n++ )
			move = move - of.near [ n ].slope * ( run.presses [ i ] + run.presses [ of.near [ n ].point ] );

		run.moves [ i ] = move;

	}

}

void physics::flowing_push ( const flow_rule& rule, flow_run& run ) {

	float mass = flowing_mass ( rule );

	for ( int32_t i = 0; i < run.moves.count ( ); i++ )
		run.soft.points [ i ].at = run.soft.points [ i ].at + run.moves [ i ];

	for ( const flow_wall& wall : run.walls )
		if ( run.presses [ wall.point ] > 0.0f )
			pressing_push ( pressing_touch ( run.form, wall.point ), wall.slope * ( -run.presses [ wall.point ] * mass ), wall.arm, run.soft.bodies [ wall.body ], run.soft );

}

void physics::flowing_drag ( const flow_rule& rule, flow_run& run ) {

	soft_run& soft = run.soft;
	float mass = flowing_mass ( rule );
	float taken = stock::min ( rule.thick * soft.slice, 1.0f );

	for ( const flow_wall& wall : run.walls ) {

		soft_body& one = soft.bodies [ wall.body ];
		stock::vector3 moved = soft.points [ wall.point ].at - soft.start [ wall.point ].at - ( one.velocity + stock::cross ( one.spin, wall.arm ) ) * soft.slice;
		stock::vector3 normal = stock::normalize ( wall.slope );
		stock::vector3 slid = moved - normal * stock::dot ( moved, normal );
		float far = stock::length ( slid );

		if ( far > FRAMES_TINY )
			pressing_push ( pressing_touch ( run.form, wall.point ), slid * ( -taken * wall.weight / ( 1.0f / mass + pressing_light ( one, wall.arm, slid / far ) * static_cast < float > ( run.shared [ wall.body ] ) ) ), wall.arm, one, soft );

	}

}

void physics::flowing_rub_block ( const flow_rule& rule, const soft_state& of, flow_run& run, int32_t block ) {

	const flow_block& found = run.blocks [ block ];
	const soft_point* points = run.soft.points.data ( );
	float taken = stock::min ( rule.thick * run.soft.slice, 1.0f );
	float pull = rule.cling * run.soft.slice;
	float calming = stock::min ( FLOWING_CALMING * run.soft.slice, 1.0f );

	for ( int32_t k = 0; k + 1 < found.firsts.count ( ); k++ ) {

		int32_t i = block * FLOWING_GRAIN + k;
		stock::vector3 change;

		for ( int32_t n = found.firsts [ k ]; n < found.firsts [ k + 1 ]; n++ ) {

			const flow_near& near = found.near [ n ];

			change = change + ( of.velocities [ near.point ] - of.velocities [ i ] ) * ( near.weight * taken );

			if ( !( pull > 0.0f ) )
				continue;

			stock::vector3 toward = points [ near.point ].at - points [ i ].at;
			float apart = stock::length ( toward );
			float part = apart / run.reach;

			if ( part > FLOWING_PULLS && part < 1.0f )
				change = change + toward * ( pull * 16.0f * ( 1.0f - part ) * ( part - FLOWING_PULLS ) / apart );

		}

		float fast = stock::length ( of.velocities [ i ] + change );

		if ( fast < run.calm )
			change = change - ( of.velocities [ i ] + change ) * ( calming * ( 1.0f - fast / run.calm ) );

		run.moves [ i ] = change;

	}

}