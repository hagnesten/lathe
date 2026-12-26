#include "models/splats/squeezed/newer/newer.h"
#include "stock/essentials/basics/basics.h"
#include "stock/essentials/endian/endian.h"

constinit const uint8_t models::newer_returns [ 16 ] [ 16 ] = {

	{ 0, 1, 2, 3, 4, 5, 3, 4, 4, 5, 5, 5, 5, 5, 5, 5 },
	{ 1, 0, 1, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3 },
	{ 2, 1, 2, 4, 4, 4, 4, 4, 4, 4, 4, 3, 3, 3, 3, 3 },
	{ 3, 3, 4, 5, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4 },
	{ 4, 3, 4, 4, 5, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4 },
	{ 5, 3, 4, 4, 4, 5, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4 },
	{ 3, 3, 4, 4, 4, 4, 5, 4, 4, 4, 4, 4, 4, 4, 4, 4 },
	{ 4, 3, 4, 4, 4, 4, 4, 5, 4, 4, 4, 4, 4, 4, 4, 4 },
	{ 4, 3, 4, 4, 4, 4, 4, 4, 5, 4, 4, 4, 4, 4, 4, 4 },
	{ 5, 3, 4, 4, 4, 4, 4, 4, 4, 5, 4, 4, 4, 4, 4, 4 },
	{ 5, 3, 4, 4, 4, 4, 4, 4, 4, 4, 5, 4, 4, 4, 4, 4 },
	{ 5, 3, 3, 4, 4, 4, 4, 4, 4, 4, 4, 5, 5, 4, 4, 4 },
	{ 5, 3, 3, 4, 4, 4, 4, 4, 4, 4, 4, 5, 5, 5, 4, 4 },
	{ 5, 3, 3, 4, 4, 4, 4, 4, 4, 4, 4, 4, 5, 5, 5, 4 },
	{ 5, 3, 3, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 5, 5, 5 },
	{ 5, 3, 3, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 5, 5 }

};

void models::newer_channel::start ( const newer_channel& from ) {

	used = true;
	timed = false;
	which = from.which;
	count = from.count;
	flags = from.flags;
	bright = from.bright;

	for ( int32_t c = 0; c < 3; c++ )
		place [ c ] = from.place [ c ];

	for ( int32_t i = 0; i < 8; i++ ) {

		brights [ i ] = bright;
		heights [ i ] = place [ 2 ];

	}

	brightness.start ( 16, 4 );
	x.start ( 32, 2 );
	y.start ( 32, 22 );
	z.start ( 32, 20 );

}

void models::newer_point::start ( const uint8_t* first ) {

	newer_channel seen;

	for ( int32_t c = 0; c < 3; c++ )
		seen.place [ c ] = static_cast < int32_t > ( stock::read_le32 ( first + c * 4 ) );

	seen.bright = stock::read_le16 ( first + 12 );
	seen.which = first [ 14 ] & 15;
	seen.count = first [ 14 ] >> 4;
	seen.flags = ( first [ 15 ] & 15 ) | ( first [ 15 ] >> 6 ) << 4;
	now = ( first [ 15 ] >> 4 ) & 3;
	channels [ now ].start ( seen );
	passed = now;

}

void models::newer_point::next ( ) {

	squeezed_stream& from = layers [ 0 ];
	const newer_channel& before = channels [ now ];
	int32_t changed = from.symbol ( channels [ now ].changes [ ( before.which == 1 ? 1 : 0 ) + ( before.which >= before.count ? 2 : 0 ) + ( before.timed ? 4 : 0 ) ], 128 );

	if ( ( changed & 64 ) != 0 ) {

		int32_t to = ( now + from.symbol ( channels [ now ].hop, 3 ) + 1 ) & 3;

		if ( !channels [ to ].used )
			channels [ to ].start ( channels [ now ] );

		now = to;

	}

	passed = mended || ( changed & 64 ) != 0 ? now : 0;

	newer_channel& one = channels [ now ];
	int32_t timed = ( changed & 16 ) != 0 ? 1 : 0;

	if ( ( changed & 4 ) != 0 )
		one.count = from.symbol ( one.counts [ one.count ], 16 );

	switch ( changed & 3 ) {

		case 1: one.which = ( one.which + 1 ) & 15; break;
		case 2: one.which = ( one.which + 15 ) & 15; break;
		case 3: one.which = timed ? from.symbol ( one.returns [ one.which ], 16 ) : ( one.which + from.symbol ( one.returns_same, 13 ) + 2 ) & 15; break;

	}

	int32_t level = stock::min ( one.count > one.which ? one.count - one.which : one.which - one.count, 7 );
	int32_t seen = newer_returns [ one.count ] [ one.which ] * 2 + timed;
	int32_t ends = ( one.which == 1 ? 2 : 0 ) + ( one.which >= one.count ? 1 : 0 );
	int32_t only = one.count == 1 ? 1 : 0;
	int32_t step = one.x.next ( from, one.across [ seen ].middle ( ), only );

	one.place [ 0 ] = squeezed_moved ( one.place [ 0 ], step );
	one.across [ seen ].add ( step );
	step = one.y.next ( from, one.along [ seen ].middle ( ), only + ( one.x.size < 20 ? one.x.size & ~1 : 20 ) );
	one.place [ 1 ] = squeezed_moved ( one.place [ 1 ], step );
	one.along [ seen ].add ( step );

	int32_t wide = ( one.x.size + one.y.size ) / 2;

	if ( layers [ 1 ].at ) {

		one.place [ 2 ] = one.z.next ( layers [ 1 ], one.heights [ level ], only + ( wide < 18 ? wide & ~1 : 18 ) );
		one.heights [ level ] = one.place [ 2 ];

	}

	if ( layers [ 3 ].at )
		one.flags = layers [ 3 ].symbol ( one.flagged [ one.flags ], 64 );

	if ( layers [ 4 ].at ) {

		one.bright = one.brightness.next ( layers [ 4 ], one.brights [ ends * 2 + timed ], ends );
		one.brights [ ends * 2 + timed ] = one.bright;

	}

	one.timed = timed != 0;

}

void models::newer_color::start ( const uint8_t* first, int32_t channel ) {

	channels [ channel ].start ( first );
	used [ channel ] = true;
	now = channel;
	shown = channel;

}

void models::newer_color::next ( int32_t channel ) {

	shown = now;

	if ( now != channel ) {

		now = channel;

		if ( !used [ channel ] ) {

			for ( int32_t c = 0; c < 3; c++ )
				channels [ channel ].last [ c ] = channels [ shown ].last [ c ];

			used [ channel ] = true;
			shown = channel;

		}

		shown = mended ? channel : shown;

	}

	if ( layer.at )
		channels [ now ].next ( layer, channels [ shown ].last );

}