#include "physics/breaking/cuts/cuts.h"
#include "stock/containers/sorting/sorting.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/trigonometry/trigonometry.h"
#include "stock/numbers/random/random.h"

bool physics::cuts_build ( const fill_surface& from, const stock::list < cut_step >& steps, shard_set& out, stock::text& why ) {

	shard_piece whole;
	stock::list < shard_piece > pieces;
	int32_t sides = 0;

	out = shard_set ( );
	shards_faces ( from, whole.faces );

	if ( whole.faces.empty ( ) ) {

		why = stock::text ( "the shape has no surface to break" );

		return false;

	}

	cuts_lumps ( whole, pieces );

	for ( const shard_piece& piece : pieces )
		out.box = bounds_join ( out.box, piece.box );

	for ( const cut_step& step : steps ) {

		if ( step.way == cut_way::JOIN ) {

			cuts_join ( pieces, step.piece, step.with );

			continue;

		}

		int32_t count = pieces.count ( );

		for ( int32_t i = 0; i < count; i++ )
			if ( ( step.piece < 0 || step.piece == i ) && !pieces [ i ].faces.empty ( ) )
				cuts_split ( pieces, i, step, sides );

	}

	for ( int32_t i = 0; i < pieces.count ( ); i++ ) {

		if ( pieces [ i ].faces.empty ( ) )
			continue;

		pieces [ i ].number = i;
		out.volume += pieces [ i ].volume;
		out.pieces.push ( stock::move ( pieces [ i ] ) );

	}

	cuts_neighbors ( out );

	if ( out.pieces.empty ( ) )
		why = stock::text ( "the shape is too thin to break" );

	return !out.pieces.empty ( );

}

void physics::cuts_split ( stock::list < shard_piece >& pieces, int32_t which, const cut_step& how, int32_t& sides ) {

	stock::list < shard_piece > made;
	stock::list < cut_cell > cells;
	int32_t alive = -1;

	if ( how.way == cut_way::SHARDS ) {

		stock::list < stock::vector3 > seeds;
		shard_rule rule;

		rule.pieces = how.count;
		rule.seed = how.seed + static_cast < uint32_t > ( which ) * SHARDS_MOST;
		shards_seeds ( pieces [ which ].box, rule, seeds );

		for ( int32_t i = 0; i < seeds.count ( ); i++ ) {

			shard_piece part;

			shards_cell ( pieces [ which ].faces, seeds, i, sides, part.faces );

			for ( shard_face& face : part.faces ) {

				int32_t other = face.side - sides;

				if ( other >= 0 )
					face.side = sides + stock::min ( i, other ) * seeds.count ( ) + stock::max ( i, other );

			}

			cuts_lumps ( part, made );

		}

		sides += seeds.count ( ) * seeds.count ( );

	} else {

		cuts_cells ( pieces [ which ], how, sides, cells );

		for ( const cut_cell& cell : cells ) {

			shard_piece part;

			part.faces = pieces [ which ].faces;

			for ( const cut_plane& plane : cell.planes )
				shards_cut ( part.faces, plane.normal, plane.offset, plane.side );

			cuts_lumps ( part, made );

		}

	}

	for ( const shard_piece& piece : pieces )
		alive += piece.faces.empty ( ) ? 0 : 1;

	if ( made.count ( ) < 2 || alive + made.count ( ) > SHARDS_MOST )
		return;

	pieces [ which ] = stock::move ( made [ 0 ] );

	for ( int32_t i = 1; i < made.count ( ); i++ )
		pieces.push ( stock::move ( made [ i ] ) );

}

bool physics::cuts_join ( stock::list < shard_piece >& pieces, int32_t a, int32_t b ) {

	if ( a == b || a < 0 || b < 0 || a >= pieces.count ( ) || b >= pieces.count ( ) || pieces [ a ].faces.empty ( ) || pieces [ b ].faces.empty ( ) )
		return false;

	shard_piece& into = pieces [ a ];
	shard_piece& other = pieces [ b ];
	stock::list < int32_t > gone;
	stock::list < shard_face > kept;
	const stock::list < shard_face >* both_faces [ 2 ] = { &into.faces, &other.faces };

	for ( const shard_face& face : into.faces ) {

		if ( face.side == SHARDS_OUTSIDE || gone.find ( face.side ) >= 0 )
			continue;

		stock::vector3 normal = stock::normalize ( cuts_across ( face ) );
		float mine = cuts_shared ( into.faces, into.faces, face.side, normal );
		float theirs = cuts_shared ( other.faces, other.faces, face.side, normal );
		float both = cuts_shared ( into.faces, other.faces, face.side, normal );

		if ( both > 0.0f && stock::abs ( mine - both ) <= mine * CUTS_ALIKE && stock::abs ( theirs - both ) <= theirs * CUTS_ALIKE )
			gone.push ( face.side );

	}

	for ( const stock::list < shard_face >* faces : both_faces )
		for ( const shard_face& face : *faces )
			if ( face.side == SHARDS_OUTSIDE || gone.find ( face.side ) < 0 )
				kept.push ( face );

	into.center = ( into.center * into.volume + other.center * other.volume ) / ( into.volume + other.volume );
	into.volume += other.volume;
	into.box = bounds_join ( into.box, other.box );
	stock::swap ( into.faces, kept );

	for ( hull& solid : other.solids )
		into.solids.push ( stock::move ( solid ) );

	other = shard_piece ( );

	return true;

}

void physics::cuts_cells ( const shard_piece& of, const cut_step& how, int32_t& sides, stock::list < cut_cell >& out ) {

	stock::vector3 along = stock::normalize ( how.along );

	if ( !( stock::length_squared ( along ) > 0.0f ) )
		along = { 0.0f, 1.0f, 0.0f };

	switch ( how.way ) {

		case cut_way::SLABS:
			return cuts_slabs ( cuts_span ( of, along ), along, how, sides, out );

		case cut_way::WEDGES:
			return cuts_wedges ( of, how, sides, out );

		case cut_way::BRICKS:
			return cuts_bricks ( of, how, sides, out );

		default:
			break;

	}

	float offset = stock::dot ( along, how.at );

	out.emplace ( ).planes.push ( { along, offset, sides } );
	out.emplace ( ).planes.push ( { along * -1.0f, -offset, sides } );
	sides++;

}

void physics::cuts_slabs ( const cut_span& span, stock::vector3 along, const cut_step& how, int32_t& sides, stock::list < cut_cell >& out ) {

	stock::random_state luck = stock::random_seeded ( how.seed, 0 );
	int32_t count = stock::clamp ( how.count, 1, SHARDS_MOST );
	float wide = ( span.high - span.low ) / static_cast < float > ( count );
	float before = 0.0f;

	for ( int32_t i = 0; i < count; i++ ) {

		cut_cell& cell = out.emplace ( );
		float stray = ( stock::random_unit ( luck ) - 0.5f ) * stock::clamp ( how.uneven, 0.0f, 1.0f ) * CUTS_JITTER;
		float end = span.low + wide * ( static_cast < float > ( i + 1 ) + stray );

		if ( i > 0 )
			cell.planes.push ( { along * -1.0f, -before, sides + i - 1 } );

		if ( i + 1 < count )
			cell.planes.push ( { along, end, sides + i } );

		before = end;

	}

	sides += count;

}

void physics::cuts_wedges ( const shard_piece& of, const cut_step& how, int32_t& sides, stock::list < cut_cell >& out ) {

	stock::random_state luck = stock::random_seeded ( how.seed, 0 );
	stock::quaternion turn = stock::rotation_between ( { 0.0f, 1.0f, 0.0f }, stock::normalize ( how.along ) );
	int32_t count = stock::clamp ( how.count, 3, SHARDS_MOST );
	stock::vector3 middle = ( of.box.least + of.box.most ) * 0.5f + how.at;
	stock::list < cut_plane > spokes;

	for ( int32_t i = 0; i < count; i++ ) {

		float stray = ( stock::random_unit ( luck ) - 0.5f ) * stock::clamp ( how.uneven, 0.0f, 1.0f ) * CUTS_JITTER;
		float angle = stock::pi_float * 2.0f * ( static_cast < float > ( i ) + stray ) / static_cast < float > ( count );
		stock::vector3 normal = stock::rotate ( turn, { -stock::sin ( angle ), 0.0f, stock::cos ( angle ) } );

		spokes.push ( { normal, stock::dot ( normal, middle ), sides + i } );

	}

	for ( int32_t i = 0; i < count; i++ ) {

		cut_cell& cell = out.emplace ( );
		const cut_plane& first = spokes [ i ];

		cell.planes.push ( { first.normal * -1.0f, -first.offset, first.side } );
		cell.planes.push ( spokes [ ( i + 1 ) % count ] );

	}

	sides += count;

}

void physics::cuts_bricks ( const shard_piece& of, const cut_step& how, int32_t& sides, stock::list < cut_cell >& out ) {

	stock::quaternion turn = stock::rotation_between ( { 0.0f, 1.0f, 0.0f }, stock::normalize ( how.along ) );
	stock::vector3 axes [ 3 ] = { stock::rotate ( turn, { 1.0f, 0.0f, 0.0f } ), stock::rotate ( turn, { 0.0f, 1.0f, 0.0f } ), stock::rotate ( turn, { 0.0f, 0.0f, 1.0f } ) };
	const float sizes [ 3 ] = { how.size.x, how.size.y, how.size.z };
	cut_span spans [ 3 ];
	int32_t counts [ 3 ] = { };

	for ( int32_t i = 0; i < 3; i++ ) {

		if ( !( sizes [ i ] > 0.0f ) )
			return;

		spans [ i ] = cuts_span ( of, axes [ i ] );
		counts [ i ] = cuts_whole ( ( spans [ i ].high - spans [ i ].low ) / sizes [ i ] );

	}

	float slip = stock::clamp ( how.shift, 0.0f, 1.0f ) * sizes [ 0 ];

	counts [ 0 ] += slip > 0.0f ? 1 : 0;

	if ( static_cast < int64_t > ( counts [ 0 ] ) * counts [ 1 ] * counts [ 2 ] > SHARDS_MOST * 2 )
		return;

	int32_t deep = sides + counts [ 1 ];
	int32_t upright = deep + counts [ 2 ];

	for ( int32_t row = 0; row < counts [ 1 ]; row++ ) {

		for ( int32_t column = 0; column < counts [ 0 ]; column++ ) {

			for ( int32_t layer = 0; layer < counts [ 2 ]; layer++ ) {

				cut_cell& cell = out.emplace ( );
				const int32_t at [ 3 ] = { column, row, layer };
				const int32_t first [ 3 ] = { upright + row * counts [ 0 ], sides, deep };

				for ( int32_t i = 0; i < 3; i++ ) {

					float start = spans [ i ].low - ( i == 0 && row % 2 == 1 ? slip : 0.0f );

					if ( at [ i ] > 0 )
						cell.planes.push ( { axes [ i ] * -1.0f, -( start + sizes [ i ] * static_cast < float > ( at [ i ] ) ), first [ i ] + at [ i ] - 1 } );

					if ( at [ i ] + 1 < counts [ i ] )
						cell.planes.push ( { axes [ i ], start + sizes [ i ] * static_cast < float > ( at [ i ] + 1 ), first [ i ] + at [ i ] } );

				}

			}

		}

	}

	sides = upright + counts [ 0 ] * counts [ 1 ];

}

physics::cut_span physics::cuts_span ( const shard_piece& of, stock::vector3 along ) {

	cut_span made = { stock::float_most, -stock::float_most };

	for ( const shard_face& face : of.faces ) {

		for ( const shard_corner& corner : face.corners ) {

			float far = stock::dot ( along, corner.at );

			made.low = stock::min ( made.low, far );
			made.high = stock::max ( made.high, far );

		}

	}

	return made;

}

int32_t physics::cuts_whole ( float far ) {

	float most = stock::min ( far, static_cast < float > ( SHARDS_MOST * 2 ) );
	int32_t whole = static_cast < int32_t > ( most );

	return stock::max ( whole + ( most - static_cast < float > ( whole ) > CUTS_ALIKE ? 1 : 0 ), 1 );

}

void physics::cuts_lumps ( shard_piece& of, stock::list < shard_piece >& out ) {

	stock::list < int32_t > order;
	stock::list < int32_t > roots;
	stock::list < int32_t > firsts;
	stock::list < shard_piece > lumps;
	int32_t count = of.faces.count ( );

	auto place = [ & ] ( int32_t corner ) {

		return of.faces [ corner / 3 ].corners [ corner % 3 ].at;

	};

	auto root = [ & ] ( int32_t face ) {

		while ( roots [ face ] != face ) {

			roots [ face ] = roots [ roots [ face ] ];
			face = roots [ face ];

		}

		return face;

	};

	for ( int32_t i = 0; i < count; i++ )
		roots.push ( i );

	for ( int32_t i = 0; i < count * 3; i++ )
		order.push ( i );

	stock::sort_stable ( order, [ & ] ( int32_t a, int32_t b ) {

		return shards_before ( place ( a ), place ( b ) );

	} );

	for ( int32_t i = 1; i < order.count ( ); i++ ) {

		if ( !( place ( order [ i ] ) == place ( order [ i - 1 ] ) ) )
			continue;

		int32_t a = root ( order [ i ] / 3 );
		int32_t b = root ( order [ i - 1 ] / 3 );

		roots [ stock::max ( a, b ) ] = stock::min ( a, b );

	}

	for ( int32_t i = 0; i < count; i++ ) {

		int32_t at = firsts.find ( root ( i ) );

		if ( at < 0 ) {

			at = firsts.count ( );
			firsts.push ( root ( i ) );
			lumps.emplace ( );

		}

		lumps [ at ].faces.push ( of.faces [ i ] );

	}

	int32_t first = out.count ( );

	for ( shard_piece& lump : lumps )
		if ( shards_finish ( lump ) )
			out.push ( stock::move ( lump ) );

	for ( shard_piece& lump : lumps ) {

		if ( !( lump.volume < 0.0f ) )
			continue;

		for ( int32_t i = first; i < out.count ( ); i++ ) {

			if ( !bounds_contains ( out [ i ].box, lump.box ) )
				continue;

			for ( const shard_face& face : lump.faces )
				out [ i ].faces.push ( face );

			shards_finish ( out [ i ] );

			break;

		}

	}

}

void physics::cuts_neighbors ( shard_set& of ) {

	stock::list < cut_meeting > all;
	float least = SHARDS_TOUCHING * stock::length_squared ( of.box.most - of.box.least );

	for ( int32_t i = 0; i < of.pieces.count ( ); i++ ) {

		int32_t first = all.count ( );

		for ( const shard_face& face : of.pieces [ i ].faces ) {

			if ( face.side == SHARDS_OUTSIDE )
				continue;

			stock::vector3 across = cuts_across ( face );
			int32_t at = first;

			while ( at < all.count ( ) && ( all [ at ].side != face.side || stock::dot ( all [ at ].across, across ) < 0.0f ) )
				at++;

			if ( at == all.count ( ) )
				all.push ( { face.side, i, 0.0f, across } );

			if ( stock::length_squared ( across ) > stock::length_squared ( all [ at ].across ) )
				all [ at ].across = across;

			all [ at ].area += stock::length ( across ) * 0.5f;

		}

	}

	stock::sort_stable ( all, [ ] ( const cut_meeting& a, const cut_meeting& b ) {

		return a.side < b.side;

	} );

	for ( int32_t first = 0; first < all.count ( ); ) {

		int32_t last = first;

		while ( last < all.count ( ) && all [ last ].side == all [ first ].side )
			last++;

		for ( int32_t a = first; a < last; a++ ) {

			for ( int32_t b = first; b < last; b++ ) {

				stock::list < int32_t >& next = of.pieces [ all [ a ].piece ].next;

				if ( stock::dot ( all [ a ].across, all [ b ].across ) >= 0.0f || all [ a ].piece == all [ b ].piece || next.find ( all [ b ].piece ) >= 0 )
					continue;

				float area = stock::min ( all [ a ].area, all [ b ].area );

				if ( last - first > 2 ) {

					const cut_meeting& wider = stock::length_squared ( all [ a ].across ) > stock::length_squared ( all [ b ].across ) ? all [ a ] : all [ b ];

					area = cuts_shared ( of.pieces [ all [ a ].piece ].faces, of.pieces [ all [ b ].piece ].faces, all [ a ].side, stock::normalize ( wider.across ) );

				}

				if ( area > least )
					next.push ( all [ b ].piece );

			}

		}

		first = last;

	}

	for ( shard_piece& piece : of.pieces )
		stock::sort_stable ( piece.next, [ ] ( int32_t a, int32_t b ) {

			return a < b;

		} );

}

float physics::cuts_shared ( const stock::list < shard_face >& a, const stock::list < shard_face >& b, int32_t side, stock::vector3 normal ) {

	stock::vector3 across = stock::any_perpendicular ( normal );
	stock::vector3 up = stock::cross ( normal, across );
	float area = 0.0f;

	auto flat = [ & ] ( const shard_face& face, stock::vector2* out ) {

		for ( int32_t c = 0; c < 3; c++ )
			out [ c ] = { stock::dot ( across, face.corners [ c ].at ), stock::dot ( up, face.corners [ c ].at ) };

	};

	for ( const shard_face& one : a ) {

		stock::vector2 first [ 3 ];

		if ( one.side != side )
			continue;

		flat ( one, first );

		for ( const shard_face& other : b ) {

			stock::vector2 second [ 3 ];

			if ( other.side != side )
				continue;

			flat ( other, second );
			area += cuts_overlap ( first, second );

		}

	}

	return area;

}

float physics::cuts_overlap ( const stock::vector2* a, const stock::vector2* b ) {

	stock::vector2 kept [ CUTS_CORNERS ] = { a [ 0 ], a [ 1 ], a [ 2 ] };
	int32_t count = 3;
	float turn = ( b [ 1 ].x - b [ 0 ].x ) * ( b [ 2 ].y - b [ 0 ].y ) - ( b [ 1 ].y - b [ 0 ].y ) * ( b [ 2 ].x - b [ 0 ].x );
	float area = 0.0f;

	for ( int32_t e = 0; e < 3; e++ ) {

		stock::vector2 from = b [ e ];
		stock::vector2 along = b [ ( e + 1 ) % 3 ] - from;
		stock::vector2 left [ CUTS_CORNERS ];
		int32_t taken = 0;

		auto within = [ & ] ( stock::vector2 point ) {

			float far = along.x * ( point.y - from.y ) - along.y * ( point.x - from.x );

			return turn < 0.0f ? -far : far;

		};

		for ( int32_t i = 0; i < count; i++ ) {

			stock::vector2 here = kept [ i ];
			stock::vector2 next = kept [ ( i + 1 ) % count ];
			float now = within ( here );
			float then = within ( next );

			if ( now >= 0.0f && taken < CUTS_CORNERS )
				left [ taken++ ] = here;

			if ( ( now >= 0.0f ) != ( then >= 0.0f ) && taken < CUTS_CORNERS )
				left [ taken++ ] = here + ( next - here ) * ( now / ( now - then ) );

		}

		count = taken;

		for ( int32_t i = 0; i < count; i++ )
			kept [ i ] = left [ i ];

		if ( count == 0 )
			return 0.0f;

	}

	for ( int32_t i = 0; i < count; i++ )
		area += kept [ i ].x * kept [ ( i + 1 ) % count ].y - kept [ i ].y * kept [ ( i + 1 ) % count ].x;

	return stock::abs ( area ) * 0.5f;

}

stock::vector3 physics::cuts_across ( const shard_face& face ) {

	return stock::cross ( face.corners [ 1 ].at - face.corners [ 0 ].at, face.corners [ 2 ].at - face.corners [ 0 ].at );

}