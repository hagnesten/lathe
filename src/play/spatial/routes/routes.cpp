#include "play/spatial/routes/routes.h"
#include "play/spatial/air/air.h"
#include "stock/math/exponential/exponential.h"
#include "stock/math/scalar/scalar.h"

bool play::routes_before ( const route_guess& a, const route_guess& b ) {

	return a.total != b.total ? a.total < b.total : a.left != b.left ? a.left < b.left : a.cell < b.cell;

}

const play::route& play::routes_ask ( routes& state, const walls& between, uint64_t key, const route& wanted ) {

	int32_t at = 0;

	while ( at < state.all.count ( ) && state.all [ at ].key != key )
		at++;

	if ( at == state.all.count ( ) ) {

		state.all.push ( wanted );
		state.all [ at ].key = key;

		if ( !state.active ) {

			routes_start ( state, between, state.all [ at ] );
			routes_search ( state, between, ROUTES_CELLS_FIRST );

		}

	}

	route& kept = state.all [ at ];

	kept.source = wanted.source;
	kept.from = wanted.from;
	kept.to = wanted.to;
	kept.most = wanted.most;
	kept.seen = true;

	return kept;

}

void play::routes_follow ( routes& state, const walls& between, double seconds ) {

	int32_t oldest = -1;

	for ( int32_t i = state.all.count ( ) - 1; i >= 0; i-- ) {

		if ( !state.all [ i ].seen ) {

			state.all.remove ( i );

			continue;

		}

		state.all [ i ].seen = false;
		state.all [ i ].age += seconds;

	}

	for ( int32_t i = 0; i < state.all.count ( ); i++ )
		if ( ( !state.all [ i ].known || state.all [ i ].age >= ROUTES_AGAIN ) && ( oldest < 0 || state.all [ i ].age > state.all [ oldest ].age ) )
			oldest = i;

	if ( !between.ready )
		return;

	if ( !state.active && oldest >= 0 )
		routes_start ( state, between, state.all [ oldest ] );

	if ( state.active )
		routes_search ( state, between, ROUTES_CELLS_EACH );

}

void play::routes_start ( routes& state, const walls& between, const route& wanted ) {

	state.wanted = wanted;
	state.searching = wanted.key;
	state.around = walls_holding ( between, wanted.to, wanted.source );
	state.active = true;
	state.cells.clear ( );
	state.open.clear ( );
	routes_reach ( state, 0, 0, 0, -1, 0 );

}

void play::routes_reach ( routes& state, int32_t x, int32_t y, int32_t z, int32_t before, int32_t steps ) {

	const uint64_t mask = 0x1FFFFFull;
	uint64_t key = ( static_cast < uint64_t > ( x ) & mask ) | ( ( static_cast < uint64_t > ( y ) & mask ) << 21 ) | ( ( static_cast < uint64_t > ( z ) & mask ) << 42 );
	int32_t found = state.cells.index_of ( key );

	if ( found >= 0 && ( state.cells.values [ found ].done || state.cells.values [ found ].steps <= steps ) )
		return;

	route_cell made;

	made.x = x;
	made.y = y;
	made.z = z;
	made.before = before;
	made.steps = steps;
	state.cells.set ( key, made );

	stock::vector3 left = ( state.wanted.to - routes_place ( state, made ) ) * ( 1.0f / ROUTES_CELL );
	route_guess guess;

	guess.cell = state.cells.index_of ( key );
	guess.left = static_cast < int32_t > ( stock::abs ( left.x ) + stock::abs ( left.y ) + stock::abs ( left.z ) );
	guess.total = steps + guess.left;
	state.open.push ( guess, routes_before );

}

stock::vector3 play::routes_place ( const routes& state, const route_cell& one ) {

	return state.wanted.from + stock::vector3 { static_cast < float > ( one.x ), static_cast < float > ( one.y ), static_cast < float > ( one.z ) } * ROUTES_CELL;

}

void play::routes_search ( routes& state, const walls& between, int32_t cells ) {

	const int32_t sides [ ROUTES_SIDES ] [ 3 ] = { { 1, 0, 0 }, { -1, 0, 0 }, { 0, 1, 0 }, { 0, -1, 0 }, { 0, 0, 1 }, { 0, 0, -1 } };

	for ( int32_t done = 0; done < cells; done++ ) {

		if ( state.open.empty ( ) || state.cells.count ( ) >= ROUTES_CELLS_MOST ) {

			routes_end ( state, between, -1 );

			return;

		}

		int32_t at = state.open.pop ( routes_before ).cell;

		if ( state.cells.values [ at ].done )
			continue;

		state.cells.values [ at ].done = true;

		route_cell here = state.cells.values [ at ];
		stock::vector3 place = routes_place ( state, here );
		float left = stock::length ( state.wanted.to - place );

		if ( left <= ROUTES_CELL && walls_clear ( between, place, state.wanted.to, state.wanted.source, state.around ) ) {

			routes_end ( state, between, at );

			return;

		}

		for ( const int32_t* side : sides ) {

			route_cell next = here;

			next.x += side [ 0 ];
			next.y += side [ 1 ];
			next.z += side [ 2 ];

			stock::vector3 there = routes_place ( state, next );

			if ( stock::length ( there - state.wanted.from ) + stock::length ( state.wanted.to - there ) < state.wanted.most && walls_clear ( between, place, there, state.wanted.source, state.around ) )
				routes_reach ( state, next.x, next.y, next.z, at, here.steps + 1 );

		}

	}

}

void play::routes_end ( routes& state, const walls& between, int32_t last ) {

	int32_t at = 0;

	state.active = false;

	while ( at < state.all.count ( ) && state.all [ at ].key != state.searching )
		at++;

	if ( at == state.all.count ( ) )
		return;

	route& into = state.all [ at ];
	stock::list < stock::vector3 > points;

	into.known = true;
	into.age = 0.0;
	into.found = last >= 0;

	if ( last < 0 )
		return;

	points.push ( state.wanted.to );

	for ( int32_t i = last; i >= 0; i = state.cells.values [ i ].before )
		points.push ( routes_place ( state, state.cells.values [ i ] ) );

	routes_pull ( state, between, points );
	into.length = 0.0f;

	for ( int32_t i = 1; i < points.count ( ); i++ )
		into.length += stock::length ( points [ i ] - points [ i - 1 ] );

	into.extra = stock::max ( into.length - stock::length ( state.wanted.to - state.wanted.from ), 0.0f );
	into.toward = stock::normalize ( points [ 1 ] - points [ 0 ] );

}

void play::routes_pull ( const routes& state, const walls& between, stock::list < stock::vector3 >& points ) {

	auto clear = [ & ] ( stock::vector3 a, stock::vector3 b ) {

		return walls_clear ( between, a, b, state.wanted.source, state.around );

	};

	int32_t kept = 1;

	for ( int32_t at = 0; at < points.count ( ) - 1; ) {

		int32_t next = points.count ( ) - 1;

		while ( next > at + 1 && !clear ( points [ kept - 1 ], points [ next ] ) )
			next--;

		points [ kept++ ] = points [ next ];
		at = next;

	}

	points.cut ( kept );

	for ( int32_t round = 0; round < ROUTES_TIGHTEN; round++ ) {

		for ( int32_t i = 1; i < points.count ( ) - 1; i++ ) {

			stock::vector3 before = points [ i - 1 ];
			stock::vector3 after = points [ i + 1 ];
			stock::vector3 across = after - before;
			float whole = stock::max ( stock::dot ( across, across ), 0.000001f );
			const stock::vector3 aims [ 3 ] = { before + across * stock::saturate ( stock::dot ( points [ i ] - before, across ) / whole ), before, after };

			for ( const stock::vector3& aim : aims ) {

				stock::vector3 bent = points [ i ];
				float share = 0.5f;
				float moved = 0.0f;

				for ( int32_t h = 0; h < ROUTES_HALVINGS; h++ ) {

					stock::vector3 tried = stock::lerp ( bent, aim, moved + share );

					if ( clear ( before, tried ) && clear ( tried, after ) )
						moved += share;

					share *= 0.5f;

				}

				points [ i ] = stock::lerp ( bent, aim, moved );

			}

		}

	}

}

void play::routes_bend ( float extra, float speed, sound::band_levels& levels ) {

	for ( int32_t b = 0; b < BANDS_COUNT; b++ ) {

		float waves = 2.0f * extra * static_cast < float > ( sound::bands_middle ( b ) ) / speed;

		levels.of [ b ] *= stock::pow ( 10.0f, stock::min ( 10.0f * stock::log10 ( 3.0f + 20.0f * waves ), ROUTES_BEND_MOST ) * -0.05f );

	}

}