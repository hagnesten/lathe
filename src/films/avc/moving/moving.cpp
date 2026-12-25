#include "films/avc/moving/moving.h"
#include "films/avc/beside/beside.h"
#include "stock/essentials/basics/basics.h"
#include "stock/math/scalar/scalar.h"

films::avc_near films::avc_near_at ( const avc_decoder& of, const avc_walk& in, int32_t list, int32_t x, int32_t y ) {

	avc_spot spot = avc_beside ( of, in, x, y, 16, 16 );

	if ( spot.square < 0 )
		return avc_near { };

	const avc_square& square = of.squares [ spot.square ];
	avc_near made { square.moves [ list ] [ ( spot.y >> 2 ) * 4 + ( spot.x >> 2 ) ], square.refs [ list ] [ ( spot.y >> 3 ) * 2 + ( spot.x >> 3 ) ] };

	if ( !of.mixed || made.ref < 0 || square.field == in.field )
		return made;

	if ( in.field ) {

		made.ref *= 2;
		made.move.y = static_cast < int16_t > ( made.move.y / 2 );

	} else {

		made.ref >>= 1;
		made.move.y = static_cast < int16_t > ( made.move.y * 2 );

	}

	return made;

}

void films::avc_near_three ( const avc_decoder& of, const avc_walk& in, int32_t list, int32_t x, int32_t y, int32_t wide, avc_near* out ) {

	bool later = y > 0 && x + wide < 16 && avc_block_at ( ( x + wide ) >> 2, ( y - 1 ) >> 2 ) > avc_block_at ( x >> 2, y >> 2 );

	out [ 0 ] = avc_near_at ( of, in, list, x - 1, y );
	out [ 1 ] = avc_near_at ( of, in, list, x, y - 1 );
	out [ 2 ] = later ? avc_near { } : avc_near_at ( of, in, list, x + wide, y - 1 );

	if ( out [ 2 ].ref == -2 )
		out [ 2 ] = avc_near_at ( of, in, list, x - 1, y - 1 );

}

films::avc_move films::avc_move_middle ( const avc_near* near, int32_t ref ) {

	if ( near [ 1 ].ref == -2 && near [ 2 ].ref == -2 && near [ 0 ].ref != -2 )
		return near [ 0 ].move;

	int32_t same = 0;
	int32_t which = 0;

	for ( int32_t i = 0; i < 3; i++ ) {

		if ( near [ i ].ref == ref ) {

			same++;
			which = i;

		}

	}

	if ( same == 1 )
		return near [ which ].move;

	avc_move a = near [ 0 ].move;
	avc_move b = near [ 1 ].move;
	avc_move c = near [ 2 ].move;

	return avc_move { stock::max ( stock::min ( a.x, b.x ), stock::min ( stock::max ( a.x, b.x ), c.x ) ), stock::max ( stock::min ( a.y, b.y ), stock::min ( stock::max ( a.y, b.y ), c.y ) ) };

}

films::avc_move films::avc_move_guess ( const avc_decoder& of, const avc_walk& in, int32_t list, int32_t ref, int32_t x, int32_t y, int32_t wide, avc_shape shape ) {

	avc_near near [ 3 ];

	avc_near_three ( of, in, list, x, y, wide, near );

	int32_t favored = shape == avc_shape::ROWS ? y == 0 ? 1 : 0 : shape == avc_shape::COLUMNS ? x == 0 ? 0 : 2 : -1;

	if ( favored >= 0 && near [ favored ].ref == ref )
		return near [ favored ].move;

	return avc_move_middle ( near, ref );

}

void films::avc_move_fill ( avc_square& to, int32_t list, int32_t x, int32_t y, int32_t wide, int32_t high, avc_move move ) {

	for ( int32_t row = y >> 2; row < ( y + high ) >> 2; row++ )
		for ( int32_t column = x >> 2; column < ( x + wide ) >> 2; column++ )
			to.moves [ list ] [ row * 4 + column ] = move;

}

void films::avc_skip_move ( const avc_decoder& of, avc_walk& in ) {

	avc_near left = avc_near_at ( of, in, 0, -1, 0 );
	avc_near above = avc_near_at ( of, in, 0, 0, -1 );
	avc_move still;
	bool stays = left.ref == -2 || above.ref == -2 || ( left.ref == 0 && left.move == still ) || ( above.ref == 0 && above.move == still );
	avc_move move = stays ? still : avc_move_guess ( of, in, 0, 0, 0, 0, 16, avc_shape::WHOLE );

	for ( int8_t& ref : in.square->refs [ 0 ] )
		ref = 0;

	avc_move_fill ( *in.square, 0, 0, 0, 16, 16, move );

}

films::avc_source films::avc_ref_source ( const avc_decoder& of, const avc_walk& in, int32_t list, int32_t ref ) {

	if ( !of.mixed || !in.field )
		return in.rules->lists [ list ] [ ref ];

	avc_source made = in.rules->lists [ list ] [ ref >> 1 ];
	int32_t own = in.y & 1 ? AVC_BOTTOM : AVC_TOP;

	made.parts = ref & 1 ? AVC_BOTH - own : own;

	return made;

}

int32_t films::avc_ref_who ( const avc_decoder& of, const avc_walk& in, int32_t list, int32_t ref ) {

	avc_source source = avc_ref_source ( of, in, list, ref );

	return source.picture < 0 ? -1 : of.pictures [ source.picture ].serial * 4 + source.parts;

}

void films::avc_who_fill ( const avc_decoder& of, avc_walk& in ) {

	avc_square& square = *in.square;

	for ( int32_t list = 0; list < 2; list++ )
		for ( int32_t part = 0; part < 4; part++ )
			square.who [ list ] [ part ] = square.refs [ list ] [ part ] < 0 ? -1 : avc_ref_who ( of, in, list, square.refs [ list ] [ part ] );

}

int32_t films::avc_nearer_half ( const avc_decoder& of, const avc_picture& picture ) {

	int64_t now = of.pictures [ of.current ].order ( AVC_BOTH );
	int64_t top = stock::abs ( picture.orders [ 0 ] - now );
	int64_t bottom = stock::abs ( picture.orders [ 1 ] - now );

	return top < bottom ? 0 : 1;

}

films::avc_twin films::avc_twin_find ( const avc_decoder& of, const avc_walk& in, int32_t x, int32_t y ) {

	const avc_source& source = in.rules->lists [ 1 ] [ 0 ];

	if ( source.picture < 0 || of.pictures [ source.picture ].coding == avc_coding::NONE )
		return avc_twin { };

	const avc_picture& picture = of.pictures [ source.picture ];
	int32_t across = of.now.across;
	int32_t half = of.now.down / 2;
	int32_t low = y >> 1;
	int32_t row = in.y;
	int32_t block = y;
	int32_t turn = 0;
	bool frame = !in.field;

	if ( of.parts != AVC_BOTH ) {

		int32_t second = of.parts == AVC_BOTTOM ? 1 : 0;

		if ( picture.coding == avc_coding::FIELDS )
			row += source.parts == AVC_BOTTOM ? half : 0;
		else if ( picture.coding == avc_coding::MIXED && picture.squares [ row * 2 * across + in.x ].field )
			row = row * 2 + second;
		else {

			row = row * 2 + low;
			block = ( y * 2 ) & 3;
			turn = 1;

		}

	} else if ( picture.coding == avc_coding::FIELDS ) {

		if ( frame ) {

			block = ( row & 1 ) * 2 + low;
			row = row / 2 + avc_nearer_half ( of, picture ) * half;
			turn = 2;

		} else
			row = row / 2 + ( row & 1 ) * half;

	} else if ( of.mixed ) {

		bool field = picture.squares [ ( row & ~1 ) * across + in.x ].field;

		if ( frame && field ) {

			block = ( row & 1 ) * 2 + low;
			row = ( row & ~1 ) + avc_nearer_half ( of, picture );
			turn = 2;

		} else if ( !frame && !field ) {

			row = ( row & ~1 ) + low;
			block = ( y * 2 ) & 3;
			turn = 1;

		}

	}

	return avc_twin { &picture.squares [ row * across + in.x ], block * 4 + x, turn };

}

void films::avc_guess_whole ( const avc_decoder& of, avc_walk& in, int32_t parts ) {

	in.square->guessed = static_cast < uint8_t > ( parts );

	if ( in.rules->head.far )
		avc_guess_between ( of, in, parts );
	else
		avc_guess_beside ( of, in, parts );

}

bool films::avc_twin_still ( const avc_decoder& of, const avc_walk& in, const avc_twin& twin ) {

	const avc_source& source = in.rules->lists [ 1 ] [ 0 ];

	if ( !twin.square || twin.square->inside ( ) || ( of.pictures [ source.picture ].far & source.parts ) != 0 )
		return false;

	int32_t part = ( twin.block >> 3 ) * 2 + ( ( twin.block & 3 ) >> 1 );
	int32_t list = twin.square->refs [ 0 ] [ part ] < 0 ? 1 : 0;
	avc_move move = twin.square->moves [ list ] [ twin.block ];

	return twin.square->refs [ list ] [ part ] == 0 && move.x >= -1 && move.x <= 1 && move.y >= -1 && move.y <= 1;

}

void films::avc_guess_beside ( const avc_decoder& of, avc_walk& in, int32_t parts ) {

	avc_square& square = *in.square;
	int32_t refs [ 2 ] = { -1, -1 };
	avc_move moves [ 2 ];
	avc_move still;

	for ( int32_t list = 0; list < 2; list++ ) {

		avc_near near [ 3 ];

		avc_near_three ( of, in, list, 0, 0, 16, near );

		for ( const avc_near& one : near )
			if ( one.ref >= 0 && ( refs [ list ] < 0 || one.ref < refs [ list ] ) )
				refs [ list ] = one.ref;

		if ( refs [ list ] >= 0 )
			moves [ list ] = avc_move_middle ( near, refs [ list ] );

	}

	bool none = refs [ 0 ] < 0 && refs [ 1 ] < 0;

	for ( int32_t& ref : refs )
		if ( none )
			ref = 0;

	for ( int32_t part = 0; part < 4; part++ ) {

		if ( ( ( parts >> part ) & 1 ) == 0 )
			continue;

		for ( int32_t i = 0; i < 4; i++ ) {

			int32_t x = ( part & 1 ) * 2 + ( i & 1 );
			int32_t y = ( part >> 1 ) * 2 + ( i >> 1 );
			int32_t from_x = of.now.coarse ? ( part & 1 ) * 3 : x;
			int32_t from_y = of.now.coarse ? ( part >> 1 ) * 3 : y;
			bool stays = !none && ( refs [ 0 ] == 0 || refs [ 1 ] == 0 ) && avc_twin_still ( of, in, avc_twin_find ( of, in, from_x, from_y ) );

			for ( int32_t list = 0; list < 2; list++ )
				square.moves [ list ] [ y * 4 + x ] = none || ( stays && refs [ list ] == 0 ) ? still : moves [ list ];

		}

		square.refs [ 0 ] [ part ] = static_cast < int8_t > ( refs [ 0 ] );
		square.refs [ 1 ] [ part ] = static_cast < int8_t > ( refs [ 1 ] );

	}

}

int32_t films::avc_twin_ref ( const avc_decoder& of, const avc_walk& in, int32_t who, int32_t turn ) {

	int32_t own = of.parts != AVC_BOTH ? of.parts : in.y & 1 ? AVC_BOTTOM : AVC_TOP;
	int32_t wanted = turn == 0 ? who : ( who & ~3 ) + ( turn == 1 ? own : AVC_BOTH );
	int32_t count = in.rules->head.counts [ 0 ] * ( of.mixed && in.field ? 2 : 1 );

	for ( int32_t ref = 0; ref < count; ref++ )
		if ( avc_ref_who ( of, in, 0, ref ) == wanted )
			return ref;

	return 0;

}

int32_t films::avc_order_near ( const avc_decoder& of, const avc_walk& in ) {

	int32_t parts = of.mixed && in.field ? in.y & 1 ? AVC_BOTTOM : AVC_TOP : of.parts;

	return of.pictures [ of.current ].order ( parts );

}

int32_t films::avc_order_between ( int32_t now, int32_t before, int32_t after ) {

	int32_t near = static_cast < int32_t > ( stock::clamp < int64_t > ( static_cast < int64_t > ( now ) - before, -128, 127 ) );
	int32_t whole = static_cast < int32_t > ( stock::clamp < int64_t > ( static_cast < int64_t > ( after ) - before, -128, 127 ) );

	if ( whole == 0 )
		return 256;

	int32_t turned = ( 16384 + stock::abs ( whole / 2 ) ) / whole;

	return stock::clamp ( ( near * turned + 32 ) >> 6, -1024, 1023 );

}

void films::avc_guess_between ( const avc_decoder& of, avc_walk& in, int32_t parts ) {

	avc_square& square = *in.square;
	avc_source after = avc_ref_source ( of, in, 1, 0 );

	for ( int32_t part = 0; part < 4; part++ ) {

		if ( ( ( parts >> part ) & 1 ) == 0 )
			continue;

		for ( int32_t i = 0; i < 4; i++ ) {

			int32_t x = ( part & 1 ) * 2 + ( i & 1 );
			int32_t y = ( part >> 1 ) * 2 + ( i >> 1 );
			avc_twin twin = avc_twin_find ( of, in, of.now.coarse ? ( part & 1 ) * 3 : x, of.now.coarse ? ( part >> 1 ) * 3 : y );
			avc_move move;
			int32_t ref = 0;

			if ( twin.square && !twin.square->inside ( ) ) {

				int32_t from = ( twin.block >> 3 ) * 2 + ( ( twin.block & 3 ) >> 1 );
				int32_t list = twin.square->refs [ 0 ] [ from ] < 0 ? 1 : 0;

				move = twin.square->moves [ list ] [ twin.block ];
				ref = avc_twin_ref ( of, in, twin.square->who [ list ] [ from ], twin.turn );

				if ( twin.turn == 1 )
					move.y = static_cast < int16_t > ( move.y / 2 );
				else if ( twin.turn == 2 )
					move.y = static_cast < int16_t > ( move.y * 2 );

			}

			avc_source before = avc_ref_source ( of, in, 0, ref );
			avc_move first = move;
			avc_move second;

			if ( before.picture >= 0 && after.picture >= 0 && ( of.pictures [ before.picture ].far & before.parts ) == 0 ) {

				int32_t from = of.pictures [ before.picture ].order ( before.parts );
				int32_t to = of.pictures [ after.picture ].order ( after.parts );

				if ( from != to ) {

					int32_t scale = avc_order_between ( avc_order_near ( of, in ), from, to );

					first = avc_move { static_cast < int16_t > ( ( scale * move.x + 128 ) >> 8 ), static_cast < int16_t > ( ( scale * move.y + 128 ) >> 8 ) };
					second = avc_move { static_cast < int16_t > ( first.x - move.x ), static_cast < int16_t > ( first.y - move.y ) };

				}

			}

			square.moves [ 0 ] [ y * 4 + x ] = first;
			square.moves [ 1 ] [ y * 4 + x ] = second;
			square.refs [ 0 ] [ part ] = static_cast < int8_t > ( ref );
			square.refs [ 1 ] [ part ] = 0;

		}

	}

}