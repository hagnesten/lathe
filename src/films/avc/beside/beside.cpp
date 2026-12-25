#include "films/avc/beside/beside.h"

void films::avc_beside_find ( const avc_decoder& of, avc_walk& in ) {

	int32_t across = of.now.across;
	int32_t high = of.mixed ? 2 : 1;
	int32_t row = of.mixed ? in.y & ~1 : in.y;
	int32_t at = of.first + row * across + in.x;
	bool left = in.x > 0;
	bool above = row > 0;
	bool right = in.x < across - 1;

	in.beside [ AVC_LEFT ] = left ? at - 1 : -1;
	in.beside [ AVC_ABOVE ] = above ? at - high * across : -1;
	in.beside [ AVC_ABOVE_RIGHT ] = above && right ? at - high * across + 1 : -1;
	in.beside [ AVC_ABOVE_LEFT ] = above && left ? at - high * across - 1 : -1;

	for ( int32_t& one : in.beside )
		if ( one >= 0 && of.squares [ one ].slice != in.slice )
			one = -1;

}

films::avc_spot films::avc_beside ( const avc_decoder& of, const avc_walk& in, int32_t x, int32_t y, int32_t wide, int32_t high ) {

	if ( y >= 0 && x >= 0 )
		return avc_spot { x < wide ? in.at : -1, x, y };

	if ( of.mixed )
		return avc_beside_mixed ( of, in, x, y, wide, high );

	if ( y >= 0 )
		return avc_spot { in.beside [ AVC_LEFT ], x + wide, y };

	if ( x < 0 )
		return avc_spot { in.beside [ AVC_ABOVE_LEFT ], x + wide, y + high };

	if ( x < wide )
		return avc_spot { in.beside [ AVC_ABOVE ], x, y + high };

	return avc_spot { in.beside [ AVC_ABOVE_RIGHT ], x - wide, y + high };

}

films::avc_spot films::avc_beside_mixed ( const avc_decoder& of, const avc_walk& in, int32_t x, int32_t y, int32_t wide, int32_t high ) {

	int32_t across = of.now.across;
	bool low = ( in.y & 1 ) != 0;
	int32_t column = ( x + wide ) % wide;
	int32_t pair = -1;
	bool second = false;
	int32_t row = y;

	if ( y < 0 && !in.field && low ) {

		if ( x >= wide )
			return avc_spot { };

		if ( x >= 0 )
			return avc_spot { in.at - across, x, y + high };

		pair = in.beside [ AVC_LEFT ];

		if ( pair < 0 )
			return avc_spot { };

		if ( of.squares [ pair ].field )
			return avc_spot { pair + across, column, ( y + high ) >> 1 };

		return avc_spot { pair, column, y + high };

	}

	if ( y < 0 ) {

		pair = in.beside [ x < 0 ? AVC_ABOVE_LEFT : x < wide ? AVC_ABOVE : AVC_ABOVE_RIGHT ];

		if ( pair < 0 )
			return avc_spot { };

		if ( in.field && !low ) {

			second = !of.squares [ pair ].field;
			row = second ? 2 * y : y;

		} else
			second = true;

		return avc_spot { pair + ( second ? across : 0 ), column, row + high };

	}

	pair = in.beside [ AVC_LEFT ];

	if ( pair < 0 )
		return avc_spot { };

	bool field = of.squares [ pair ].field;

	if ( field == in.field )
		return avc_spot { pair + ( low ? across : 0 ), column, y };

	if ( field ) {

		second = ( y & 1 ) != 0;
		row = ( y + ( low ? high : 0 ) ) >> 1;

	} else {

		second = y >= high / 2;
		row = 2 * y + ( low ? 1 : 0 ) - ( second ? high : 0 );

	}

	return avc_spot { pair + ( second ? across : 0 ), column, row };

}