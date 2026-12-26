#include "models/splats/squeezed/older/older.h"
#include "stock/essentials/basics/basics.h"
#include "stock/essentials/endian/endian.h"
#include "stock/memory/bytes/bytes.h"

constinit const uint8_t models::older_returns [ 8 ] [ 8 ] = {

	{ 15, 14, 13, 12, 11, 10, 9, 8 },
	{ 14, 0, 1, 3, 6, 10, 10, 9 },
	{ 13, 1, 2, 4, 7, 11, 11, 10 },
	{ 12, 3, 4, 5, 8, 12, 12, 11 },
	{ 11, 6, 7, 8, 9, 13, 13, 12 },
	{ 10, 10, 11, 12, 13, 14, 14, 13 },
	{ 9, 10, 11, 12, 13, 14, 15, 14 },
	{ 8, 9, 10, 11, 12, 13, 14, 15 }

};

uint8_t models::older_byte ( int32_t value ) {

	return static_cast < uint8_t > ( stock::clamp ( value, 0, 255 ) );

}

void models::older_point::start ( const uint8_t* first ) {

	stock::bytes_copy ( last, first, OLDER_POINT );

	for ( int32_t c = 0; c < 3; c++ )
		place [ c ] = static_cast < int32_t > ( stock::read_le32 ( first + c * 4 ) );

	stock::write_le16 ( last + 12, 0 );
	brightness.start ( 16, 4 );
	source.start ( 16, 1 );
	x.start ( 32, 2 );
	y.start ( 32, 22 );
	z.start ( 32, 20 );

}

void models::older_point::next ( squeezed_stream& from ) {

	int32_t changed = from.symbol ( changes, 64 );

	if ( ( changed & 32 ) != 0 )
		last [ 14 ] = static_cast < uint8_t > ( from.symbol ( returns [ last [ 14 ] ], 256 ) );

	int32_t which = last [ 14 ] & 7;
	int32_t count = ( last [ 14 ] >> 3 ) & 7;
	int32_t seen = older_returns [ count ] [ which ];
	int32_t level = count > which ? count - which : which - count;
	int32_t only = count == 1 ? 1 : 0;

	if ( ( changed & 16 ) != 0 )
		bright [ seen ] = brightness.next ( from, bright [ seen ], stock::min ( seen, 3 ) );

	if ( changed != 0 )
		stock::write_le16 ( last + 12, static_cast < uint16_t > ( bright [ seen ] ) );

	if ( ( changed & 8 ) != 0 )
		last [ 15 ] = static_cast < uint8_t > ( from.symbol ( kinds [ last [ 15 ] ], 256 ) );

	if ( ( changed & 4 ) != 0 )
		last [ 16 ] = static_cast < uint8_t > ( last [ 16 ] + from.symbol ( angles [ ( last [ 14 ] >> 6 ) & 1 ], 256 ) );

	if ( ( changed & 2 ) != 0 )
		last [ 17 ] = static_cast < uint8_t > ( from.symbol ( user [ last [ 17 ] ], 256 ) );

	if ( ( changed & 1 ) != 0 )
		stock::write_le16 ( last + 18, static_cast < uint16_t > ( source.next ( from, stock::read_le16 ( last + 18 ), 0 ) ) );

	int32_t step = x.next ( from, across [ seen ].middle ( ), only );

	place [ 0 ] = squeezed_moved ( place [ 0 ], step );
	across [ seen ].add ( step );
	step = y.next ( from, along [ seen ].middle ( ), only + ( x.size < 20 ? x.size & ~1 : 20 ) );
	place [ 1 ] = squeezed_moved ( place [ 1 ], step );
	along [ seen ].add ( step );

	int32_t wide = ( x.size + y.size ) / 2;

	place [ 2 ] = z.next ( from, heights [ level ], only + ( wide < 18 ? wide & ~1 : 18 ) );
	heights [ level ] = place [ 2 ];

}

void models::older_time::start ( const uint8_t* first ) {

	times [ 0 ] = stock::read_le64 ( first );
	number.start ( 32, 9 );

}

void models::older_time::whole ( squeezed_stream& from ) {

	newest = ( newest + 1 ) & 3;

	uint32_t high = static_cast < uint32_t > ( number.next ( from, static_cast < int32_t > ( times [ now ] >> 32 ), 8 ) );
	uint32_t low = from.bits ( 16 );

	low |= from.bits ( 16 ) << 16;
	now = newest;
	times [ now ] = static_cast < uint64_t > ( high ) << 32 | low;
	steps [ now ] = 0;
	odd [ now ] = 0;

}

void models::older_time::step ( squeezed_stream& from, int32_t multiple ) {

	int32_t factor = multiple > OLDER_MULTIPLE ? OLDER_MULTIPLE - multiple : multiple;
	int32_t context = multiple == 0 ? 7 : multiple == 1 ? 1 : multiple < 10 ? 2 : multiple < OLDER_MULTIPLE ? 3 : multiple == OLDER_MULTIPLE ? 4 : factor > OLDER_MULTIPLE_LEAST ? 5 : 6;
	uint32_t guess = static_cast < uint32_t > ( factor ) * static_cast < uint32_t > ( steps [ now ] );
	int32_t made = number.next ( from, static_cast < int32_t > ( guess ), context );

	times [ now ] += static_cast < uint64_t > ( static_cast < int64_t > ( made ) );

	if ( context == 1 )
		odd [ now ] = 0;

	if ( ( context != 7 && context != 4 && context != 6 ) || ++odd [ now ] <= 3 )
		return;

	steps [ now ] = made;
	odd [ now ] = 0;

}

void models::older_time::next ( squeezed_stream& from ) {

	while ( !from.cut ) {

		if ( steps [ now ] == 0 ) {

			int32_t way = from.symbol ( starts, 6 );

			if ( way == 1 ) {

				steps [ now ] = number.next ( from, 0, 0 );
				times [ now ] += static_cast < uint64_t > ( static_cast < int64_t > ( steps [ now ] ) );
				odd [ now ] = 0;

			} else if ( way == 2 ) {

				whole ( from );

			}

			if ( way < 3 )
				return;

			now = ( now + way - 2 ) & 3;

			continue;

		}

		int32_t multiple = from.symbol ( multiples, OLDER_MULTIPLES );

		if ( multiple < OLDER_SAME )
			step ( from, multiple );
		else if ( multiple == OLDER_WHOLE )
			whole ( from );

		if ( multiple <= OLDER_WHOLE )
			return;

		now = ( now + multiple - OLDER_WHOLE ) & 3;

	}

}

void models::older_color::start ( const uint8_t* first ) {

	for ( int32_t c = 0; c < 3; c++ )
		last [ c ] = stock::read_le16 ( first + c * 2 );

}

void models::older_color::next ( squeezed_stream& from, uint16_t* color ) {

	int32_t changed = from.symbol ( used, 128 );
	int32_t made [ 3 ] [ 2 ];
	int32_t old [ 3 ] [ 2 ];

	for ( int32_t c = 0; c < 3; c++ ) {

		old [ c ] [ 0 ] = color [ c ] & 255;
		old [ c ] [ 1 ] = color [ c ] >> 8;
		made [ c ] [ 0 ] = old [ c ] [ 0 ];
		made [ c ] [ 1 ] = old [ c ] [ 1 ];

	}

	for ( int32_t half = 0; half < 2; half++ )
		if ( ( changed & ( 1 << half ) ) != 0 )
			made [ 0 ] [ half ] = ( from.symbol ( bytes [ half ], 256 ) + old [ 0 ] [ half ] ) & 255;

	for ( int32_t half = 0; half < 2 && ( changed & 64 ) != 0; half++ ) {

		int32_t step = made [ 0 ] [ half ] - old [ 0 ] [ half ];

		if ( ( changed & ( 4 << half ) ) != 0 )
			made [ 1 ] [ half ] = ( from.symbol ( bytes [ 2 + half ], 256 ) + older_byte ( step + old [ 1 ] [ half ] ) ) & 255;

		step = ( step + made [ 1 ] [ half ] - old [ 1 ] [ half ] ) / 2;

		if ( ( changed & ( 16 << half ) ) != 0 )
			made [ 2 ] [ half ] = ( from.symbol ( bytes [ 4 + half ], 256 ) + older_byte ( step + old [ 2 ] [ half ] ) ) & 255;

	}

	for ( int32_t c = 0; c < 3; c++ ) {

		int32_t from_part = ( changed & 64 ) != 0 ? c : 0;

		color [ c ] = static_cast < uint16_t > ( made [ from_part ] [ 0 ] | made [ from_part ] [ 1 ] << 8 );

	}

}

void models::older_wave::start ( const uint8_t* first ) {

	size = stock::read_le32 ( first + 9 );

	for ( int32_t i = 0; i < 4; i++ )
		numbers [ i ] = static_cast < int32_t > ( stock::read_le32 ( first + 13 + i * 4 ) );

	offset.start ( 32, 1 );
	length.start ( 32, 1 );
	back.start ( 32, 1 );
	places.start ( 32, 3 );

}

void models::older_wave::next ( squeezed_stream& from ) {

	from.symbol ( index, 256 );
	way = from.symbol ( ways [ way ], 4 );

	if ( way == 2 )
		step = offset.next ( from, step, 0 );

	for ( int32_t i = 0; i < 4 && way == 3; i++ )
		from.bits ( 16 );

	size = static_cast < uint32_t > ( length.next ( from, static_cast < int32_t > ( size ), 0 ) );
	numbers [ 0 ] = back.next ( from, numbers [ 0 ], 0 );

	for ( int32_t i = 1; i < 4; i++ )
		numbers [ i ] = places.next ( from, numbers [ i ], i - 1 );

}