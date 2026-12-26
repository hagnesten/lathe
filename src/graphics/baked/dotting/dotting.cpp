#include "graphics/baked/dotting/dotting.h"
#include "gpu/formats/formats.h"
#include "stock/math/exponential/exponential.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/trigonometry/trigonometry.h"
#include "stock/memory/bytes/bytes.h"

void graphics::dotting_count ( stock::vector3 size, float apart, int32_t* count ) {

	const float sides [ 3 ] = { size.x, size.y, size.z };

	apart = stock::max ( apart, DOTTING_LEAST_APART );

	for ( ;; apart *= DOTTING_COARSER ) {

		double points = 1.0;

		for ( int32_t i = 0; i < 3; i++ )
			points *= stock::max ( stock::ceil ( sides [ i ] / apart - 0.001f ), 1.0f );

		if ( points <= DOTTING_POINTS_MOST )
			break;

	}

	for ( int32_t i = 0; i < 3; i++ )
		count [ i ] = static_cast < int32_t > ( stock::max ( stock::ceil ( sides [ i ] / apart - 0.001f ), 1.0f ) );

}

int64_t graphics::dotting_points ( const baked_grid& grid ) {

	return static_cast < int64_t > ( grid.count [ 0 ] ) * grid.count [ 1 ] * grid.count [ 2 ];

}

stock::vector3 graphics::dotting_way ( const baked_grid& grid, int32_t axis ) {

	return stock::rotate ( grid.turned, { axis == 0 ? 1.0f : 0.0f, axis == 1 ? 1.0f : 0.0f, axis == 2 ? 1.0f : 0.0f } );

}

float graphics::dotting_apart ( const baked_grid& grid, int32_t axis ) {

	return ( axis == 0 ? grid.size.x : axis == 1 ? grid.size.y : grid.size.z ) / static_cast < float > ( grid.count [ axis ] );

}

stock::vector3 graphics::dotting_place ( const baked_grid& grid, const double* origin, int64_t number ) {

	const int64_t at [ 3 ] = { number % grid.count [ 0 ], number / grid.count [ 0 ] % grid.count [ 1 ], number / grid.count [ 0 ] / grid.count [ 1 ] };
	stock::vector3 out = { static_cast < float > ( grid.place.x - origin [ 0 ] ), static_cast < float > ( grid.place.y - origin [ 1 ] ), static_cast < float > ( grid.place.z - origin [ 2 ] ) };

	for ( int32_t i = 0; i < 3; i++ )
		out = out + dotting_way ( grid, i ) * ( ( static_cast < float > ( at [ i ] ) + 0.5f - static_cast < float > ( grid.count [ i ] ) * 0.5f ) * dotting_apart ( grid, i ) );

	return out;

}

void graphics::dotting_lay ( baking& work ) {

	baked_light& out = *work.out;
	int64_t words = 0;

	for ( const baked_grid& one : work.order->grids ) {

		if ( out.grids.count ( ) >= DOTTING_GRIDS_MOST )
			break;

		baked_grid made = one;

		made.first = static_cast < int32_t > ( words );
		words += dotting_points ( made ) * DOTTING_WORDS;
		out.grids.push ( made );

	}

	out.dots.resize ( static_cast < int32_t > ( words ) );

}

bool graphics::dotting_buried ( const baking& work, stock::vector3 at, stock::random_state& random ) {

	int32_t behind = 0;

	for ( int32_t i = 0; i < DOTTING_PROBES; i++ ) {

		path_place met;
		float up = 1.0f - 2.0f * ( static_cast < float > ( i ) + 0.5f ) / DOTTING_PROBES;
		float wide = stock::sqrt ( stock::max ( 1.0f - up * up, 0.0f ) );
		float turn = static_cast < float > ( i ) * DOTTING_TURN;

		behind += paths_meet ( work.scene, work.strengths, at, { wide * stock::cos ( turn ), up, wide * stock::sin ( turn ) }, random, met ) && met.inside ? 1 : 0;

	}

	return behind > DOTTING_PROBES * DOTTING_BEHIND;

}

uint32_t graphics::dotting_walls ( const baking& work, const baked_grid& grid, stock::vector3 at, stock::random_state& random ) {

	uint32_t out = 0;

	for ( int32_t i = 0; i < DOTTING_SIDES; i++ ) {

		path_place met;
		stock::vector3 way = dotting_way ( grid, i / 2 ) * ( i % 2 == 0 ? 1.0f : -1.0f );
		float away = 1.0f;

		if ( paths_meet ( work.scene, work.strengths, at, way, random, met ) )
			away = stock::min ( stock::length ( met.at - at ) / dotting_apart ( grid, i / 2 ), 1.0f );

		out |= static_cast < uint32_t > ( away * DOTTING_WALL_OPEN ) << ( i * DOTTING_WALL_BITS );

	}

	return out;

}

void graphics::dotting_gather ( baking& work, const baked_grid& grid, int64_t number ) {

	const bake_order& order = *work.order;
	uint32_t* into = work.out->dots.data ( ) + grid.first + number * DOTTING_WORDS;
	stock::random_state random = stock::random_seeded ( order.seed ^ static_cast < uint64_t > ( DOTTING_WORDS ), static_cast < uint64_t > ( grid.first + number ) );
	stock::vector3 at = dotting_place ( grid, order.light.origin, number );
	stock::vector3 ways [ 3 ] = { dotting_way ( grid, 0 ), dotting_way ( grid, 1 ), dotting_way ( grid, 2 ) };
	stock::vector3 sums [ DOTTING_SIDES ];
	float shares [ DOTTING_SIDES ] = { };
	int32_t rays = stock::max ( order.samples, DOTTING_LEAST_RAYS ) * 2;
	path_settings how;
	path_rows rows;

	for ( int32_t i = 0; i < DOTTING_WORDS; i++ )
		into [ i ] = 0;

	if ( dotting_buried ( work, at, random ) ) {

		into [ DOTTING_SIDES ] = DOTTING_DEAD;

		return;

	}

	how.bounces = stock::max ( order.bounces - 1, 0 );
	rows.scene = &work.scene;
	rows.how = &how;
	rows.strengths = work.strengths;
	rows.matte = true;

	float begun = stock::random_unit ( random ) * 2.0f * stock::pi_float;

	for ( int32_t i = 0; i < rays; i++ ) {

		float up = 1.0f - 2.0f * ( static_cast < float > ( i ) + stock::random_unit ( random ) ) / static_cast < float > ( rays );
		float wide = stock::sqrt ( stock::max ( 1.0f - up * up, 0.0f ) );
		float turn = begun + static_cast < float > ( i ) * DOTTING_TURN;
		stock::vector3 way = { wide * stock::cos ( turn ), up, wide * stock::sin ( turn ) };
		stock::vector3 seen = paths_follow ( rows, at, way, random );

		for ( int32_t k = 0; k < DOTTING_SIDES; k++ ) {

			float facing = stock::dot ( way, ways [ k / 2 ] ) * ( k % 2 == 0 ? 1.0f : -1.0f );

			if ( facing <= 0.0f )
				continue;

			sums [ k ] = sums [ k ] + seen * facing;
			shares [ k ] += facing;

		}

	}

	for ( int32_t k = 0; k < DOTTING_SIDES; k++ ) {

		stock::vector3 lit = sums [ k ] / stock::max ( shares [ k ], 0.0001f );
		gpu::clear_value color;

		color.real [ 0 ] = lit.x;
		color.real [ 1 ] = lit.y;
		color.real [ 2 ] = lit.z;
		gpu::format_encode ( gpu::format::RGB9E5_FLOAT, color, reinterpret_cast < uint8_t* > ( into + k ) );

	}

	into [ DOTTING_SIDES ] = dotting_walls ( work, grid, at, random );

}

void graphics::bake_dots::operator ( ) ( const jobs::piece& part ) const {

	int64_t passed = 0;

	for ( const baked_grid& grid : work->out->grids ) {

		int64_t layers = grid.count [ 1 ] * static_cast < int64_t > ( grid.count [ 2 ] );

		for ( int64_t row = stock::max ( part.begin, passed ); row < stock::min ( part.end, passed + layers ); row++ ) {

			for ( int64_t x = 0; x < grid.count [ 0 ]; x++ ) {

				if ( work->order->stopping.load ( ) != 0 )
					return;

				dotting_gather ( *work, grid, ( row - passed ) * grid.count [ 0 ] + x );

			}

			work->order->done.add ( 1 );

		}

		passed += layers;

	}

}

void graphics::dotting_make ( baking& work, jobs::pool& on ) {

	bake_dots dots;
	int64_t rows = 0;

	for ( const baked_grid& grid : work.out->grids )
		rows += grid.count [ 1 ] * static_cast < int64_t > ( grid.count [ 2 ] );

	dots.work = &work;

	if ( rows > 0 )
		jobs::parallel_for ( on, rows, 1, dots );

}

int64_t graphics::dotting_bytes ( const stock::list < baked_grid >& grids ) {

	return static_cast < int64_t > ( grids.count ( ) ) * DOTTING_ROW_FLOATS * 4;

}

void graphics::dotting_write ( const stock::list < baked_grid >& grids, int64_t corners, const double* origin, float strength, float* into ) {

	for ( int32_t i = 0; i < grids.count ( ); i++ ) {

		const baked_grid& one = grids [ i ];
		float* row = into + i * DOTTING_ROW_FLOATS;
		stock::vector3 middle = { static_cast < float > ( one.place.x - origin [ 0 ] ), static_cast < float > ( one.place.y - origin [ 1 ] ), static_cast < float > ( one.place.z - origin [ 2 ] ) };

		for ( int32_t k = 0; k < 3; k++ ) {

			stock::vector3 way = dotting_way ( one, k ) / dotting_apart ( one, k );

			row [ k * 4 ] = way.x;
			row [ k * 4 + 1 ] = way.y;
			row [ k * 4 + 2 ] = way.z;
			row [ k * 4 + 3 ] = static_cast < float > ( one.count [ k ] ) * 0.5f - 0.5f - stock::dot ( way, middle );
			row [ 12 + k ] = static_cast < float > ( one.count [ k ] );
			row [ 16 + k ] = dotting_apart ( one, k );

		}

		row [ 15 ] = static_cast < float > ( corners * 2 + one.first );
		row [ 19 ] = strength;

	}

}