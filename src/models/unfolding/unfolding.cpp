#include "models/unfolding/unfolding.h"
#include "stock/containers/sorting/sorting.h"
#include "stock/math/exponential/exponential.h"
#include "stock/math/scalar/scalar.h"

bool models::unfold_places_before::operator ( ) ( int32_t a, int32_t b ) const {

	const stock::vector3& one = at [ a ];
	const stock::vector3& two = at [ b ];

	if ( one.x != two.x )
		return one.x < two.x;

	if ( one.y != two.y )
		return one.y < two.y;

	return one.z != two.z ? one.z < two.z : a < b;

}

bool models::unfold_faces_before::operator ( ) ( int32_t a, int32_t b ) const {

	return faces [ a ].area != faces [ b ].area ? faces [ a ].area > faces [ b ].area : a < b;

}

bool models::unfolding_edge_before ( const unfold_edge& a, const unfold_edge& b ) {

	if ( a.low != b.low )
		return a.low < b.low;

	return a.high != b.high ? a.high < b.high : a.corner < b.corner;

}

bool models::unfolding_make ( float turn, const stock::list < stock::vector3 >& corners, unfolded& out ) {

	unfolding work;
	stock::list < int32_t > order;
	int32_t faces = corners.count ( ) / 3;
	int32_t solid = 0;
	double whole = 0.0;

	out = { };

	if ( faces == 0 || corners.count ( ) % 3 != 0 )
		return false;

	work.at = corners.data ( );
	work.turn = stock::max ( turn, UNFOLDING_TURN_LEAST );
	work.out = &out;
	work.faces.resize ( faces );

	for ( int32_t i = 0; i < faces; i++ ) {

		stock::vector3 wide = stock::cross ( corners [ i * 3 + 1 ] - corners [ i * 3 ], corners [ i * 3 + 2 ] - corners [ i * 3 ] );
		float twice = stock::sqrt ( stock::length_squared ( wide ) );

		if ( twice > UNFOLDING_FLAT ) {

			work.faces [ i ].normal = wide / twice;
			work.faces [ i ].area = twice * 0.5f;
			whole += twice * 0.5;
			solid++;

		}

		order.push ( i );

	}

	if ( solid == 0 )
		return false;

	int32_t slots = 1024;

	while ( slots < faces * 4 )
		slots *= 2;

	work.cell = stock::sqrt ( static_cast < float > ( whole / solid ) * 2.0f );
	work.heads.fill ( slots, UNFOLDING_NONE );
	out.piece_of.fill ( faces, UNFOLDING_NONE );
	unfolding_weld ( work, corners.count ( ) );
	unfolding_join ( work );
	stock::sort_in_place ( order, unfold_faces_before { work.faces.data ( ) } );

	for ( int32_t i = 0; i < solid; i++ )
		if ( out.piece_of [ order [ i ] ] == UNFOLDING_NONE )
			unfolding_grow ( work, order [ i ] );

	for ( int32_t i = 0; i < out.pieces.count ( ); i++ )
		unfolding_turn ( work, out.pieces [ i ], i );

	unfolding_adopt ( work );

	return true;

}

void models::unfolding_weld ( unfolding& work, int32_t corners ) {

	stock::list < int32_t > order;

	for ( int32_t i = 0; i < corners; i++ )
		order.push ( i );

	stock::sort_in_place ( order, unfold_places_before { work.at } );
	work.places.resize ( corners );

	for ( int32_t i = 0; i < corners; i++ )
		work.places [ order [ i ] ] = i > 0 && work.at [ order [ i ] ] == work.at [ order [ i - 1 ] ] ? work.places [ order [ i - 1 ] ] : order [ i ];

}

void models::unfolding_join ( unfolding& work ) {

	stock::list < unfold_edge > edges;

	for ( int32_t i = 0; i < work.places.count ( ); i++ ) {

		unfold_edge one;
		int32_t from = work.places [ i ];
		int32_t to = work.places [ i % 3 == 2 ? i - 2 : i + 1 ];

		one.low = stock::min ( from, to );
		one.high = stock::max ( from, to );
		one.corner = i;

		if ( from != to )
			edges.push ( one );

	}

	stock::sort_in_place ( edges, unfolding_edge_before );

	for ( int32_t i = 0; i < edges.count ( ); ) {

		int32_t end = i + 1;

		while ( end < edges.count ( ) && edges [ end ].low == edges [ i ].low && edges [ end ].high == edges [ i ].high )
			end++;

		int32_t a = edges [ i ].corner;
		int32_t b = edges [ end - 1 ].corner;

		if ( end == i + 2 && work.places [ a ] != work.places [ b ] ) {

			work.faces [ a / 3 ].beside [ a % 3 ] = b / 3;
			work.faces [ b / 3 ].beside [ b % 3 ] = a / 3;

		}

		i = end;

	}

}

void models::unfolding_grow ( unfolding& work, int32_t seed ) {

	unfolded& out = *work.out;
	int32_t number = out.pieces.count ( );
	unfold_piece piece;
	stock::vector2 flat [ 3 ];

	piece.facing = work.faces [ seed ].normal;
	piece.across = stock::normalize ( work.at [ seed * 3 + 1 ] - work.at [ seed * 3 ] );
	piece.up = stock::cross ( piece.facing, piece.across );
	piece.first = out.order.count ( );

	for ( int32_t i = 0; i < UNFOLDING_BINS; i++ )
		work.waiting [ i ].clear ( );

	work.waiting [ 0 ].push ( seed );

	for ( int32_t bin = 0; bin < UNFOLDING_BINS; ) {

		if ( work.waiting [ bin ].empty ( ) ) {

			bin++;
			continue;

		}

		int32_t face = work.waiting [ bin ].back ( );

		work.waiting [ bin ].pop ( );

		if ( out.piece_of [ face ] != UNFOLDING_NONE )
			continue;

		unfolding_flat ( work, piece, face, flat );

		if ( !unfolding_free ( work, piece, number, flat ) )
			continue;

		out.piece_of [ face ] = number;
		out.order.push ( face );
		unfolding_mark ( work, number, face, flat );

		for ( int32_t i = 0; i < 3; i++ )
			unfolding_ask ( work, piece, work.faces [ face ].beside [ i ] );

		bin = 0;

	}

	piece.count = out.order.count ( ) - piece.first;
	out.pieces.push ( piece );

}

void models::unfolding_ask ( unfolding& work, const unfold_piece& piece, int32_t face ) {

	if ( face == UNFOLDING_NONE || work.out->piece_of [ face ] != UNFOLDING_NONE || work.faces [ face ].area <= 0.0f )
		return;

	float along = stock::dot ( work.faces [ face ].normal, piece.facing );

	if ( along < work.turn )
		return;

	float off = ( 1.0f - along ) / stock::max ( 1.0f - work.turn, 0.0001f );

	work.waiting [ stock::clamp ( static_cast < int32_t > ( off * UNFOLDING_BINS ), 0, UNFOLDING_BINS - 1 ) ].push ( face );

}

void models::unfolding_flat ( const unfolding& work, const unfold_piece& piece, int32_t face, stock::vector2* out ) {

	for ( int32_t i = 0; i < 3; i++ )
		out [ i ] = { stock::dot ( work.at [ face * 3 + i ], piece.across ), stock::dot ( work.at [ face * 3 + i ], piece.up ) };

}

uint32_t models::unfolding_slot ( const unfolding& work, int32_t piece, int32_t x, int32_t y ) {

	uint32_t mixed = static_cast < uint32_t > ( x ) * 73856093u ^ static_cast < uint32_t > ( y ) * 19349663u ^ static_cast < uint32_t > ( piece ) * 83492791u;

	mixed ^= mixed >> 15;

	return mixed & static_cast < uint32_t > ( work.heads.count ( ) - 1 );

}

void models::unfolding_cells ( const unfolding& work, const stock::vector2* flat, int32_t* low, int32_t* high ) {

	float least [ 2 ] = { stock::min ( flat [ 0 ].x, stock::min ( flat [ 1 ].x, flat [ 2 ].x ) ), stock::min ( flat [ 0 ].y, stock::min ( flat [ 1 ].y, flat [ 2 ].y ) ) };
	float most [ 2 ] = { stock::max ( flat [ 0 ].x, stock::max ( flat [ 1 ].x, flat [ 2 ].x ) ), stock::max ( flat [ 0 ].y, stock::max ( flat [ 1 ].y, flat [ 2 ].y ) ) };

	for ( int32_t i = 0; i < 2; i++ ) {

		low [ i ] = static_cast < int32_t > ( stock::floor ( least [ i ] / work.cell ) );
		high [ i ] = static_cast < int32_t > ( stock::floor ( most [ i ] / work.cell ) );

	}

}

bool models::unfolding_apart ( const stock::vector2* a, const stock::vector2* b, float touch ) {

	for ( int32_t i = 0; i < 3; i++ ) {

		stock::vector2 way = a [ ( i + 1 ) % 3 ] - a [ i ];
		float wide = stock::sqrt ( stock::length_squared ( way ) );
		bool out = true;

		for ( int32_t k = 0; k < 3; k++ )
			out = out && stock::cross ( way, b [ k ] - a [ i ] ) <= touch * wide;

		if ( out )
			return true;

	}

	return false;

}

bool models::unfolding_free ( const unfolding& work, const unfold_piece& piece, int32_t number, const stock::vector2* flat ) {

	int32_t low [ 2 ];
	int32_t high [ 2 ];
	float touch = work.cell * UNFOLDING_TOUCH;
	stock::vector2 other [ 3 ];

	unfolding_cells ( work, flat, low, high );

	if ( high [ 0 ] - low [ 0 ] > UNFOLDING_CELLS || high [ 1 ] - low [ 1 ] > UNFOLDING_CELLS ) {

		for ( int32_t i = piece.first; i < work.out->order.count ( ); i++ ) {

			unfolding_flat ( work, piece, work.out->order [ i ], other );

			if ( !unfolding_apart ( flat, other, touch ) && !unfolding_apart ( other, flat, touch ) )
				return false;

		}

		return true;

	}

	for ( int32_t y = low [ 1 ]; y <= high [ 1 ]; y++ ) {

		for ( int32_t x = low [ 0 ]; x <= high [ 0 ]; x++ ) {

			for ( int32_t at = work.heads [ static_cast < int32_t > ( unfolding_slot ( work, number, x, y ) ) ]; at != UNFOLDING_NONE; at = work.marks [ at ].next ) {

				const unfold_mark& mark = work.marks [ at ];

				if ( mark.piece != number || mark.x != x || mark.y != y )
					continue;

				unfolding_flat ( work, piece, mark.face, other );

				if ( !unfolding_apart ( flat, other, touch ) && !unfolding_apart ( other, flat, touch ) )
					return false;

			}

		}

	}

	for ( int32_t at = work.heads [ static_cast < int32_t > ( unfolding_slot ( work, number, UNFOLDING_FAR, UNFOLDING_FAR ) ) ]; at != UNFOLDING_NONE; at = work.marks [ at ].next ) {

		const unfold_mark& mark = work.marks [ at ];

		if ( mark.piece != number || mark.x != UNFOLDING_FAR || mark.y != UNFOLDING_FAR )
			continue;

		unfolding_flat ( work, piece, mark.face, other );

		if ( !unfolding_apart ( flat, other, touch ) && !unfolding_apart ( other, flat, touch ) )
			return false;

	}

	return true;

}

void models::unfolding_mark ( unfolding& work, int32_t number, int32_t face, const stock::vector2* flat ) {

	int32_t low [ 2 ];
	int32_t high [ 2 ];

	unfolding_cells ( work, flat, low, high );

	if ( high [ 0 ] - low [ 0 ] > UNFOLDING_CELLS || high [ 1 ] - low [ 1 ] > UNFOLDING_CELLS )
		low [ 0 ] = low [ 1 ] = high [ 0 ] = high [ 1 ] = UNFOLDING_FAR;

	for ( int64_t y = low [ 1 ]; y <= high [ 1 ]; y++ ) {

		for ( int64_t x = low [ 0 ]; x <= high [ 0 ]; x++ ) {

			unfold_mark one;

			one.piece = number;
			one.face = face;
			one.x = static_cast < int32_t > ( x );
			one.y = static_cast < int32_t > ( y );

			int32_t& head = work.heads [ static_cast < int32_t > ( unfolding_slot ( work, number, one.x, one.y ) ) ];

			one.next = head;
			head = work.marks.count ( );
			work.marks.push ( one );

		}

	}

}

void models::unfolding_bounds ( const unfolding& work, const unfold_piece& piece, stock::vector2 along, stock::vector2& low, stock::vector2& high ) {

	stock::vector2 flat [ 3 ];

	for ( int32_t i = 0; i < piece.count; i++ ) {

		unfolding_flat ( work, piece, work.out->order [ piece.first + i ], flat );

		for ( int32_t k = 0; k < 3; k++ ) {

			stock::vector2 at = { stock::dot ( flat [ k ], along ), stock::cross ( along, flat [ k ] ) };

			low = i + k == 0 ? at : stock::vector2 { stock::min ( low.x, at.x ), stock::min ( low.y, at.y ) };
			high = i + k == 0 ? at : stock::vector2 { stock::max ( high.x, at.x ), stock::max ( high.y, at.y ) };

		}

	}

}

void models::unfolding_turn ( const unfolding& work, unfold_piece& piece, int32_t number ) {

	stock::list < stock::vector2 > ways;
	stock::vector2 flat [ 3 ];
	stock::vector2 low;
	stock::vector2 high;
	stock::vector2 best = { 1.0f, 0.0f };
	float least = 0.0f;

	for ( int32_t i = 0; i < piece.count; i++ ) {

		int32_t face = work.out->order [ piece.first + i ];

		unfolding_flat ( work, piece, face, flat );

		for ( int32_t k = 0; k < 3; k++ ) {

			int32_t beside = work.faces [ face ].beside [ k ];
			stock::vector2 way = flat [ ( k + 1 ) % 3 ] - flat [ k ];

			if ( ( beside == UNFOLDING_NONE || work.out->piece_of [ beside ] != number ) && stock::length_squared ( way ) > UNFOLDING_FLAT )
				ways.push ( stock::normalize ( way ) );

		}

	}

	int32_t tries = stock::min ( ways.count ( ), UNFOLDING_TURNS );

	for ( int32_t i = -1; i < tries; i++ ) {

		stock::vector2 way = i < 0 ? best : ways [ static_cast < int32_t > ( static_cast < int64_t > ( i ) * ways.count ( ) / tries ) ];

		unfolding_bounds ( work, piece, way, low, high );

		float size = ( high.x - low.x ) * ( high.y - low.y );

		if ( i < 0 || size < least * 0.9999f ) {

			least = size;
			best = way;

		}

	}

	stock::vector3 across = piece.across * best.x + piece.up * best.y;

	piece.up = piece.up * best.x - piece.across * best.y;
	piece.across = across;
	unfolding_bounds ( work, piece, { 1.0f, 0.0f }, low, high );
	piece.low = low;
	piece.size = high - low;

}

void models::unfolding_adopt ( unfolding& work ) {

	for ( int32_t i = 0; i < work.faces.count ( ); i++ )
		for ( int32_t k = 0; k < 3 && work.out->piece_of [ i ] == UNFOLDING_NONE; k++ )
			if ( work.faces [ i ].beside [ k ] != UNFOLDING_NONE )
				work.out->piece_of [ i ] = work.out->piece_of [ work.faces [ i ].beside [ k ] ];

}

stock::vector2 models::unfolding_wide ( const unfold_piece& piece, const stock::matrix4& place ) {

	return { stock::length ( stock::transform_vector ( place, piece.across ) ), stock::length ( stock::transform_vector ( place, piece.up ) ) };

}

void models::unfolding_rect ( const unfold_piece& piece, stock::vector2 fine, pack_rect& out ) {

	out.width = static_cast < int32_t > ( stock::ceil ( stock::min ( piece.size.x * fine.x, UNFOLDING_WIDEST ) - UNFOLDING_TOUCH ) ) + 1;
	out.height = static_cast < int32_t > ( stock::ceil ( stock::min ( piece.size.y * fine.y, UNFOLDING_WIDEST ) - UNFOLDING_TOUCH ) ) + 1;

}

stock::vector2 models::unfolding_corner ( const unfold_piece& piece, const pack_rect& rect, stock::vector2 fine, stock::vector3 at ) {

	float x = stock::clamp ( stock::dot ( at, piece.across ) - piece.low.x, 0.0f, piece.size.x ) * fine.x;
	float y = stock::clamp ( stock::dot ( at, piece.up ) - piece.low.y, 0.0f, piece.size.y ) * fine.y;

	if ( rect.turned )
		return { rect.x + 0.5f + piece.size.y * fine.y - y, rect.y + 0.5f + x };

	return { rect.x + 0.5f + x, rect.y + 0.5f + y };

}

void models::unfolding_split ( const unfolded& from, stock::list < uint32_t >& indices, int32_t vertices, stock::list < int32_t >& added ) {

	stock::list < int32_t > owner;
	stock::list < int32_t > next;

	owner.fill ( vertices, UNFOLDING_NONE );
	next.fill ( vertices, UNFOLDING_NONE );
	added.clear ( );

	for ( int32_t i = 0; i < indices.count ( ) && i / 3 < from.piece_of.count ( ); i++ ) {

		int32_t piece = from.piece_of [ i / 3 ];
		int32_t first = static_cast < int32_t > ( indices [ i ] );
		int32_t at = first;

		while ( owner [ at ] != UNFOLDING_NONE && owner [ at ] != piece && next [ at ] != UNFOLDING_NONE )
			at = next [ at ];

		if ( owner [ at ] != UNFOLDING_NONE && owner [ at ] != piece ) {

			next [ at ] = owner.count ( );
			at = owner.count ( );
			owner.push ( piece );
			next.push ( UNFOLDING_NONE );
			added.push ( first );

		}

		owner [ at ] = piece;
		indices [ i ] = static_cast < uint32_t > ( at );

	}

}