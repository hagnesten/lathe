#include "play/spatial/echoes/echoes.h"
#include "physics/dynamics/queries/queries.h"
#include "physics/dynamics/space/space.h"
#include "play/drawing/drawing.h"
#include "stock/containers/lookup/lookup.h"
#include "stock/math/exponential/exponential.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/trigonometry/trigonometry.h"
#include "stock/memory/bytes/bytes.h"
#include "world/queries/queries.h"

float play::echoes_soaks ( uint32_t kind, int32_t band ) {

	const float shares [ 9 ] [ BANDS_COUNT ] = {
		{ 0.02f, 0.03f, 0.05f },
		{ 0.03f, 0.04f, 0.07f },
		{ 0.15f, 0.10f, 0.08f },
		{ 0.10f, 0.05f, 0.04f },
		{ 0.25f, 0.10f, 0.04f },
		{ 0.02f, 0.03f, 0.05f },
		{ 0.30f, 0.60f, 0.70f },
		{ 0.01f, 0.01f, 0.02f },
		{ 0.15f, 0.60f, 0.70f }
	};

	return shares [ kind <= lathe::SURFACE_CLOTH ? kind : lathe::SURFACE_STONE ] [ band ];

}

float play::echoes_chance ( uint64_t& turn ) {

	turn++;

	return static_cast < float > ( stock::lookup_mix ( turn ) >> 40 ) * ( 1.0f / 16777216.0f );

}

stock::vector3 play::echoes_aim ( uint64_t& turn ) {

	float up = echoes_chance ( turn ) * 2.0f - 1.0f;
	float angle = echoes_chance ( turn ) * 2.0f * stock::pi_float;
	float wide = stock::sqrt ( stock::max ( 1.0f - up * up, 0.0f ) );

	return { wide * stock::cos ( angle ), up, wide * stock::sin ( angle ) };

}

void play::echoes_trace ( const walls& between, stock::vector3 from, int32_t rays, uint64_t& turn, echo_tally& into ) {

	physics::query_filter filter;

	for ( int32_t r = 0; r < rays; r++ ) {

		stock::vector3 at = from;
		stock::vector3 way = echoes_aim ( turn );

		for ( int32_t bounce = 0; bounce < ECHOES_BOUNCES; bounce++ ) {

			physics::query_hit found;

			if ( !physics::queries_ray ( *between.space, at, at + way * ECHOES_REACH, filter, found ) ) {

				into.escaped += 1.0;

				break;

			}

			double run = static_cast < double > ( found.fraction * ECHOES_REACH );

			into.hits += 1.0;
			into.lengths += run;

			if ( bounce == 0 ) {

				into.firsts += 1.0;
				into.cubes += run * run * run;

			}

			for ( int32_t b = 0; b < BANDS_COUNT; b++ )
				into.soaked [ b ] += static_cast < double > ( echoes_soaks ( between.kinds [ found.body ], b ) );

			at = found.point + found.normal * ECHOES_OFF_WALL;
			way = stock::normalize ( found.normal * 1.0001f + echoes_aim ( turn ) );

		}

	}

}

void play::echoes_fade ( echo_tally& tally, double kept ) {

	tally.hits *= kept;
	tally.escaped *= kept;
	tally.lengths *= kept;
	tally.firsts *= kept;
	tally.cubes *= kept;

	for ( double& one : tally.soaked )
		one *= kept;

}

play::echo_facts play::echoes_sum ( const echo_tally& tally, const air& around ) {

	echo_facts made;

	if ( !( tally.hits > 0.0 ) || !( tally.firsts > 0.0 ) || !( tally.lengths > 0.0 ) )
		return made;

	double run = tally.lengths / tally.hits;
	double all = tally.hits + tally.escaped;
	double room = 4.0 / 3.0 * stock::pi * tally.cubes / tally.firsts;
	double skin = 4.0 * room / run;

	made.any = true;
	made.span = static_cast < float > ( run );

	for ( int32_t b = 0; b < BANDS_COUNT; b++ ) {

		double soaked = stock::clamp ( ( tally.soaked [ b ] + tally.escaped ) / all, 0.0001, 0.9999 );
		double air_share = static_cast < double > ( around.loss [ b ] ) * run * stock::log ( 10.0 ) * 0.1;
		double decay = 6.0 * stock::log ( 10.0 ) * run / ( static_cast < double > ( around.speed ) * ( air_share - stock::log ( 1.0 - soaked ) ) );

		made.decay [ b ] = stock::clamp ( static_cast < float > ( decay ), ECHOES_DECAY_LEAST, ECHOES_DECAY_MOST );

		if ( b == 1 )
			made.level = stock::clamp ( static_cast < float > ( 10.0 * stock::log10 ( 16.0 * stock::pi * ( 1.0 - soaked ) / ( skin * soaked ) ) ), ECHOES_LEVEL_LEAST, ECHOES_LEVEL_MOST );

	}

	return made;

}

play::echo_facts play::echoes_points ( world::world& in, const walls& between, const stock::vector3d& ear ) {

	world::query_walk walk;
	world::query_chunk chunk;
	echo_facts made;
	stock::vector3 here = stock::relative ( ear, stock::vector3d ( ) );
	world::entity around = walls_holding ( between, here, world::entity ( ) );
	float weights = 0.0f;
	float level = 0.0f;

	made.span = 0.0f;

	while ( world::query_each ( in, in.types.echo_point_3d, walk, chunk ) ) {

		for ( int32_t r = 0; r < chunk.count; r++ ) {

			lathe::echo_point_3d point;

			stock::bytes_copy ( &point, world::world_read ( in, chunk.ids [ r ], in.types.echo_point_3d ), sizeof ( point ) );

			if ( !point.baked )
				continue;

			stock::vector3 place = stock::relative ( drawing_place ( in, chunk.ids [ r ] ).position, stock::vector3d ( ) );
			float away = stock::length ( place - here );
			float weight = ( walls_clear ( between, here, place, chunk.ids [ r ], around ) ? 1.0f : ECHOES_HIDDEN ) / ( away * away + ECHOES_NEAR );

			weights += weight;
			made.decay [ 0 ] += point.low * weight;
			made.decay [ 1 ] += point.middle * weight;
			made.decay [ 2 ] += point.high * weight;
			made.span += point.span * weight;
			level += point.level * weight;

		}

	}

	if ( !( weights > 0.0f ) )
		return echo_facts ( );

	made.any = true;
	made.span /= weights;
	made.level = level / weights;

	for ( float& one : made.decay )
		one /= weights;

	return made;

}

play::echo_facts play::echoes_live ( echoes& state, const walls& between, const stock::vector3d& ear, const air& around, double seconds ) {

	bool first = !( state.heard.hits + state.heard.escaped > 0.0 );

	echoes_fade ( state.heard, stock::exp2 ( -seconds / ECHOES_FORGET ) );
	echoes_trace ( between, stock::relative ( ear, stock::vector3d ( ) ), first ? ECHOES_RAYS_FIRST : ECHOES_RAYS_EACH, state.turn, state.heard );

	return echoes_sum ( state.heard, around );

}

lathe::echo_point_3d play::echoes_bake ( const walls& between, const stock::vector3d& place, const air& around ) {

	echo_tally tally;
	uint64_t turn = 0;
	lathe::echo_point_3d made;

	echoes_trace ( between, stock::relative ( place, stock::vector3d ( ) ), ECHOES_RAYS_BAKED, turn, tally );

	echo_facts facts = echoes_sum ( tally, around );

	made.baked = true;

	if ( !facts.any )
		return made;

	made.low = facts.decay [ 0 ];
	made.middle = facts.decay [ 1 ];
	made.high = facts.decay [ 2 ];
	made.span = facts.span;
	made.level = facts.level;

	return made;

}