#include "workshop/tilerules/tilerules.h"
#include "stock/containers/sorting/sorting.h"
#include "stock/essentials/basics/basics.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/trigonometry/trigonometry.h"
#include "stock/strings/writer/writer.h"

bool workshop::tilerules_make ( const maps::map_tileset& set, const double* cell, double aside, play::tilework_rules& out, bool& rough ) {

	bool shaped = false;

	out = play::tilework_rules ( );
	rough = false;

	for ( const maps::map_tile& tile : set.tiles )
		shaped = shaped || tilerules_shaped ( tile );

	for ( int32_t i = 1; shaped && i <= stock::min ( set.count, TILEWORK_TILE_MOST ); i++ )
		play::tilework_at ( out, static_cast < uint32_t > ( i ) ).open = true;

	for ( const maps::map_tile& tile : set.tiles ) {

		play::tilework_form form;

		if ( tile.id < 0 || tile.id >= stock::min ( set.count, TILEWORK_TILE_MOST ) )
			continue;

		tilerules_steps ( set, tile, out );

		if ( !tilerules_shaped ( tile ) || !tilerules_form ( set, tile, cell, aside, form, rough ) )
			continue;

		play::tilework_tile& one = play::tilework_at ( out, static_cast < uint32_t > ( tile.id + 1 ) );

		one.open = false;

		if ( tilerules_whole ( form ) )
			continue;

		one.form = out.forms.count ( );
		out.forms.push ( form );

	}

	return shaped || !out.runs.empty ( );

}

stock::text workshop::tilerules_name ( const stock::text& given ) {

	stock::writer out;

	for ( int32_t i = 0; i < given.size ( ); i++ ) {

		char letter = given [ i ];
		bool plain = ( letter >= 'a' && letter <= 'z' ) || ( letter >= 'A' && letter <= 'Z' ) || ( letter >= '0' && letter <= '9' ) || letter == '-' || static_cast < uint8_t > ( letter ) >= 0x80;

		out.letter ( plain ? letter : '_' );

	}

	return given.empty ( ) ? stock::text ( "tiles" ) : out.take ( );

}

bool workshop::tilerules_shaped ( const maps::map_tile& tile ) {

	for ( const maps::map_object& one : tile.shapes )
		if ( one.shape == maps::map_shape::RECTANGLE || one.shape == maps::map_shape::ELLIPSE || one.shape == maps::map_shape::POLYGON )
			return true;

	return false;

}

bool workshop::tilerules_solid ( const maps::map_tileset& set, const stock::list < uint32_t >& cells ) {

	stock::list < bool > shaped;

	for ( const maps::map_tile& tile : set.tiles ) {

		if ( tile.id < 0 || tile.id >= TILEWORK_TILE_MOST || !tilerules_shaped ( tile ) )
			continue;

		while ( shaped.count ( ) <= tile.id )
			shaped.push ( false );

		shaped [ static_cast < int32_t > ( tile.id ) ] = true;

	}

	for ( uint32_t gid : cells ) {

		int64_t local = static_cast < int64_t > ( gid & MAP_GID_MASK ) - set.first;

		if ( local >= 0 && local < shaped.count ( ) && local < set.count && shaped [ static_cast < int32_t > ( local ) ] )
			return true;

	}

	return false;

}

void workshop::tilerules_points ( const maps::map_object& shape, stock::list < maps::map_point >& out ) {

	double turn = shape.rotation * stock::radians_per_degree;
	double c = stock::cos ( turn );
	double s = stock::sin ( turn );
	stock::list < maps::map_point > points;

	if ( shape.shape == maps::map_shape::POLYGON )
		points = shape.points;

	if ( shape.shape == maps::map_shape::RECTANGLE ) {

		points.push ( { 0.0, 0.0 } );
		points.push ( { shape.width, 0.0 } );
		points.push ( { shape.width, shape.height } );
		points.push ( { 0.0, shape.height } );

	}

	for ( int32_t i = 0; shape.shape == maps::map_shape::ELLIPSE && i < TILERULES_ROUND; i++ ) {

		double at = ( i + 0.5 ) * 2.0 * stock::pi / TILERULES_ROUND;

		points.push ( { shape.width * ( 0.5 + 0.5 * stock::cos ( at ) ), shape.height * ( 0.5 + 0.5 * stock::sin ( at ) ) } );

	}

	for ( const maps::map_point& one : points )
		out.push ( { shape.x + one.x * c - one.y * s, shape.y + one.x * s + one.y * c } );

}

void workshop::tilerules_clip ( stock::list < stock::vector2 >& points, int32_t axis, bool over ) {

	stock::list < stock::vector2 > kept;
	float line = over ? 1.0f : 0.0f;

	for ( int32_t i = 0; i < points.count ( ); i++ ) {

		stock::vector2 a = points [ i ];
		stock::vector2 b = points [ ( i + 1 ) % points.count ( ) ];
		float from = axis ? a.y : a.x;
		float to = axis ? b.y : b.x;
		bool inside = over ? from <= line : from >= line;
		bool next = over ? to <= line : to >= line;

		if ( inside )
			kept.push ( a );

		if ( inside == next )
			continue;

		float along = ( line - from ) / ( to - from );
		float other = axis ? a.x + ( b.x - a.x ) * along : a.y + ( b.y - a.y ) * along;

		kept.push ( axis ? stock::vector2 { other, line } : stock::vector2 { line, other } );

	}

	points = stock::move ( kept );

}

double workshop::tilerules_turn ( stock::vector2 a, stock::vector2 b, stock::vector2 c ) {

	return ( static_cast < double > ( b.x ) - a.x ) * ( static_cast < double > ( c.y ) - a.y ) - ( static_cast < double > ( b.y ) - a.y ) * ( static_cast < double > ( c.x ) - a.x );

}

double workshop::tilerules_area ( const stock::list < stock::vector2 >& points ) {

	double area = 0.0;

	for ( int32_t i = 1; i + 1 < points.count ( ); i++ )
		area += tilerules_turn ( points [ 0 ], points [ i ], points [ i + 1 ] );

	return stock::abs ( area ) * 0.5;

}

void workshop::tilerules_around ( stock::list < stock::vector2 >& points ) {

	stock::list < stock::vector2 > made;

	stock::sort_stable ( points, [ ] ( const stock::vector2& a, const stock::vector2& b ) { return a.x < b.x || ( a.x == b.x && a.y < b.y ); } );

	for ( int32_t side = 0; side < 2; side++ ) {

		int32_t base = made.count ( );

		for ( int32_t i = 0; i < points.count ( ); i++ ) {

			stock::vector2 point = points [ side ? points.count ( ) - 1 - i : i ];

			while ( made.count ( ) >= base + 2 && tilerules_turn ( made [ made.count ( ) - 2 ], made.back ( ), point ) <= TILERULES_NEAR * TILERULES_NEAR )
				made.pop ( );

			made.push ( point );

		}

		if ( !made.empty ( ) )
			made.pop ( );

	}

	points = stock::move ( made );

}

void workshop::tilerules_thin ( stock::list < stock::vector2 >& points ) {

	while ( points.count ( ) > TILEWORK_CORNERS_MOST ) {

		int32_t count = points.count ( );
		int32_t least = 0;
		double size = 1e9;

		for ( int32_t i = 0; i < count; i++ ) {

			double cut = tilerules_turn ( points [ ( i + count - 1 ) % count ], points [ i ], points [ ( i + 1 ) % count ] );

			if ( cut >= size )
				continue;

			size = cut;
			least = i;

		}

		points.remove ( least );

	}

}

bool workshop::tilerules_form ( const maps::map_tileset& set, const maps::map_tile& tile, const double* cell, double aside, play::tilework_form& out, bool& rough ) {

	stock::list < stock::vector2 > all;
	double areas = 0.0;

	for ( const maps::map_object& shape : tile.shapes ) {

		stock::list < maps::map_point > points;
		stock::list < stock::vector2 > placed;

		tilerules_points ( shape, points );

		for ( const maps::map_point& one : points )
			placed.push ( { static_cast < float > ( ( one.x - aside ) / cell [ 0 ] ), static_cast < float > ( ( set.tile_height - one.y ) / cell [ 1 ] ) } );

		for ( int32_t i = 0; i < 4 && !placed.empty ( ); i++ )
			tilerules_clip ( placed, i / 2, i % 2 == 1 );

		areas += tilerules_area ( placed );

		for ( const stock::vector2& one : placed )
			all.push ( one );

	}

	tilerules_around ( all );

	int32_t corners = all.count ( );

	tilerules_thin ( all );

	if ( all.count ( ) < 3 )
		return false;

	rough = rough || corners > TILEWORK_CORNERS_MOST || stock::abs ( tilerules_area ( all ) - areas ) > 0.01;
	out.count = all.count ( );

	for ( int32_t i = 0; i < out.count; i++ )
		out.corners [ i ] = { stock::clamp ( stock::round ( all [ i ].x * 10000.0f ) / 10000.0f, 0.0f, 1.0f ), stock::clamp ( stock::round ( all [ i ].y * 10000.0f ) / 10000.0f, 0.0f, 1.0f ) };

	return play::tilework_convex ( out );

}

bool workshop::tilerules_whole ( const play::tilework_form& form ) {

	bool whole = form.count == 4;

	for ( int32_t i = 0; i < form.count; i++ )
		whole = whole && ( form.corners [ i ].x == 0.0f || form.corners [ i ].x == 1.0f ) && ( form.corners [ i ].y == 0.0f || form.corners [ i ].y == 1.0f );

	return whole;

}

void workshop::tilerules_steps ( const maps::map_tileset& set, const maps::map_tile& tile, play::tilework_rules& out ) {

	play::tilework_run made;
	int32_t beat = 0;
	int64_t beats = 0;
	bool even = true;

	for ( const maps::map_step& one : tile.steps ) {

		int32_t rest = one.time;

		if ( one.tile < 0 || one.tile >= stock::min ( set.count, TILEWORK_TILE_MOST ) )
			return;

		while ( rest > 0 ) {

			int32_t left = beat % rest;

			beat = rest;
			rest = left;

		}

	}

	if ( tile.steps.empty ( ) || beat <= 0 )
		return;

	beat = stock::max ( beat, TILERULES_BEAT_LEAST );

	for ( const maps::map_step& one : tile.steps )
		beats += stock::max ( 1, ( one.time + beat / 2 ) / beat );

	while ( beats > TILEWORK_STEPS_MOST ) {

		beat *= 2;
		beats = 0;

		for ( const maps::map_step& one : tile.steps )
			beats += stock::max ( 1, ( one.time + beat / 2 ) / beat );

	}

	for ( const maps::map_step& one : tile.steps )
		for ( int32_t i = 0; i < stock::max ( 1, ( one.time + beat / 2 ) / beat ); i++ )
			made.steps.push ( static_cast < uint32_t > ( one.tile + 1 ) );

	for ( int32_t i = 0; i < made.steps.count ( ); i++ )
		even = even && made.steps [ i ] == static_cast < uint32_t > ( tile.id + 1 + i );

	made.first = static_cast < uint32_t > ( tile.id + 1 );
	made.last = even ? made.steps.back ( ) : made.first;
	made.rate = static_cast < float > ( 1000.0 / beat );

	if ( even )
		made.steps.clear ( );

	play::tilework_at ( out, made.first ).run = out.runs.count ( );
	out.runs.push ( stock::move ( made ) );

}