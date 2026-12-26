#include "workshop/webmaking/webmaking.h"
#include "physics/geometry/outlines/outlines.h"
#include "stock/essentials/basics/basics.h"
#include "stock/math/scalar/scalar.h"

void workshop::webmaking_spread ( stock::list < uint8_t >& cells, int32_t width, int32_t height, int32_t reach ) {

	stock::list < uint8_t > made;

	for ( int32_t way = 0; way < 2; way++ ) {

		int32_t lines = way == 0 ? height : width;
		int32_t along = way == 0 ? width : height;
		int32_t step = way == 0 ? 1 : width;
		int32_t next = way == 0 ? width : 1;

		made.clear ( );
		made.fill ( cells.count ( ), 0 );

		for ( int32_t line = 0; line < lines; line++ ) {

			int32_t last = -reach - 1;

			for ( int32_t i = 0; i < along + reach; i++ ) {

				if ( i < along && cells [ line * next + i * step ] )
					last = i;

				if ( i >= reach && i - reach < along && last >= i - reach * 2 && last >= 0 )
					made [ line * next + ( i - reach ) * step ] = 1;

			}

		}

		cells = stock::move ( made );

	}

}

bool workshop::webmaking_mask ( const image::picture& from, const image::silhouette_window& window, int32_t reach, image::picture& out ) {

	stock::list < uint8_t > cells;
	bool any = false;

	for ( int32_t y = 0; y < window.height; y++ ) {

		const uint8_t* row = from.row ( window.y + y ) + window.x * 4;

		for ( int32_t x = 0; x < window.width; x++ ) {

			bool seen = row [ x * 4 + 3 ] > WEBMAKING_SEEN;

			cells.push ( seen ? 1 : 0 );
			any = any || seen;

		}

	}

	if ( !any || !out.create ( window.width, window.height, image::layout::RGBA8 ) )
		return false;

	webmaking_spread ( cells, window.width, window.height, reach );

	for ( int32_t i = 0; i < cells.count ( ); i++ )
		out.pixels [ i * 4 + 3 ] = cells [ i ] ? 255 : 0;

	return true;

}

bool workshop::webmaking_island ( const stock::list < stock::vector2 >& traced, float tolerance, int32_t width, int32_t height, animation::web& out ) {

	float most = static_cast < float > ( stock::max ( width, height ) );

	for ( float reach = tolerance; reach <= stock::max ( most, tolerance ); reach *= WEBMAKING_COARSER ) {

		stock::list < stock::vector2 > fitted;
		stock::list < int32_t > chain;
		int32_t first = out.points.count ( );
		int32_t corners = out.corners.count ( );

		image::silhouette_simplify ( traced, reach, fitted );
		physics::outlines_clean ( fitted, true );

		if ( fitted.count ( ) < 3 )
			return false;

		if ( first + fitted.count ( ) > WEBMAKING_EDGE_MOST || physics::outlines_cross ( fitted ) )
			continue;

		for ( stock::vector2& point : fitted )
			point = { point.x / static_cast < float > ( width ), 1.0f - point.y / static_cast < float > ( height ) };

		if ( physics::outlines_area ( fitted ) < 0.0f )
			physics::outlines_reverse ( fitted );

		for ( int32_t i = 0; i < fitted.count ( ); i++ )
			chain.push ( first + i );

		out.points.add ( fitted.data ( ), fitted.count ( ) );
		animation::webs_clip ( out, chain, true );

		if ( chain.empty ( ) )
			return true;

		out.points.cut ( first );
		out.corners.cut ( corners );

	}

	return false;

}

void workshop::webmaking_divide ( animation::web& of, float spacing ) {

	stock::list < animation::web_side > sides;

	animation::webs_sides ( of, sides );

	for ( const animation::web_side& side : sides ) {

		stock::vector2 a = of.points [ side.from ];
		stock::vector2 b = of.points [ side.to ];
		stock::vector2 way = b - a;
		int32_t parts = static_cast < int32_t > ( stock::ceil ( stock::length ( way * stock::vector2 { of.stretch, 1.0f } ) / spacing - 0.25f ) );
		int32_t from = side.from;

		for ( int32_t i = 1; i < parts && of.points.count ( ) < WEBMAKING_POINTS_MOST; i++ ) {

			animation::web_share share;

			share.from [ 0 ] = side.beyond;
			share.from [ 1 ] = from;
			share.from [ 2 ] = side.to;
			share.part [ 0 ] = 0.0f;
			share.part [ 1 ] = 0.5f;
			share.part [ 2 ] = 0.5f;
			from = of.points.count ( );
			of.points.push ( a + way * ( static_cast < float > ( i ) / static_cast < float > ( parts ) ) );
			animation::webs_split ( of, 0, share );

		}

	}

}

float workshop::webmaking_edge ( const animation::web& of, const stock::list < animation::web_side >& sides, stock::vector2 at ) {

	stock::vector2 wide = { of.stretch, 1.0f };
	float nearest = stock::float_most;

	for ( const animation::web_side& side : sides )
		nearest = stock::min ( nearest, image::silhouette_off ( at * wide, of.points [ side.from ] * wide, of.points [ side.to ] * wide ) );

	return nearest;

}

void workshop::webmaking_fill ( animation::web& of, float spacing ) {

	stock::list < animation::web_side > sides;
	int32_t rows = static_cast < int32_t > ( 1.0f / ( spacing * WEBMAKING_ROWS ) );
	int32_t columns = static_cast < int32_t > ( of.stretch / spacing ) + 1;

	animation::webs_sides ( of, sides );

	for ( int32_t row = 0; row <= rows; row++ ) {

		for ( int32_t column = 0; column <= columns; column++ ) {

			stock::vector2 at = { ( static_cast < float > ( column ) + ( row % 2 ? 0.5f : 0.0f ) ) * spacing / of.stretch, static_cast < float > ( row ) * spacing * WEBMAKING_ROWS };
			animation::web_share share;
			stock::text why;

			if ( of.points.count ( ) >= WEBMAKING_POINTS_MOST )
				return;

			if ( animation::webs_find ( of, at, share ) >= 0 && webmaking_edge ( of, sides, at ) > spacing * 0.5f )
				animation::webs_add ( of, at, share, why );

		}

	}

}

bool workshop::webmaking_outline ( const image::picture& from, const image::silhouette_window& window, const webmaking_wish& wish, animation::web& out, stock::text& why ) {

	image::picture mask;
	stock::list < int32_t > labels;
	stock::list < image::silhouette_island > islands;
	image::silhouette_window whole;
	int32_t reach = wish.margin + static_cast < int32_t > ( stock::ceil ( wish.tolerance ) );

	out = animation::web ( );
	out.stretch = wish.stretch;

	if ( window.width < 1 || window.height < 1 || !webmaking_mask ( from, window, reach, mask ) ) {

		why = stock::text ( "the picture shows nothing here" );

		return false;

	}

	whole.width = window.width;
	whole.height = window.height;
	image::silhouette_label ( mask, whole, labels, islands );

	int32_t used = 0;

	for ( int32_t i = 0; i < islands.count ( ) && used < WEBMAKING_ISLANDS_MOST; i++ ) {

		stock::list < stock::vector2 > traced;

		if ( islands [ i ].pixels < WEBMAKING_SMALLEST )
			continue;

		image::silhouette_walk ( labels, whole, i + 1, islands [ i ].start, traced );

		if ( webmaking_island ( traced, wish.tolerance, whole.width, whole.height, out ) )
			used++;

	}

	if ( used == 0 ) {

		why = stock::text ( "the picture is too small or too thin for a mesh around it" );

		return false;

	}

	float high = static_cast < float > ( whole.height );
	float spacing = wish.spacing > 0.0f ? wish.spacing / high : stock::max ( out.stretch, 1.0f ) / WEBMAKING_PARTS;

	spacing = stock::max ( spacing, stock::sqrt ( out.stretch / static_cast < float > ( WEBMAKING_POINTS_MOST ) ) );
	animation::webs_relax ( out );
	webmaking_divide ( out, spacing );
	animation::webs_relax ( out );
	webmaking_fill ( out, spacing );

	return animation::webs_sound ( out, why );

}