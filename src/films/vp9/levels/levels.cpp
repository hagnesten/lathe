#include "films/vp9/levels/levels.h"
#include "films/vp9/tables/tables.h"
#include "stock/essentials/basics/basics.h"

void films::vp9_levels_start ( vp9_decoder& of ) {

	for ( int32_t chance = 1; chance < 256; chance++ )
		for ( int32_t i = 0; i < 8; i++ ) {

			int32_t at = ( chance - 1 ) / 2;

			of.spread [ chance ] [ i ] = chance & 1 ? vp9_pareto [ at ] [ i ] : static_cast < uint8_t > ( ( vp9_pareto [ at ] [ i ] + vp9_pareto [ at + 1 ] [ i ] ) >> 1 );

		}

	for ( int32_t tx = 0; tx < 4; tx++ )
		for ( int32_t type = 0; type < ( tx == 3 ? 1 : 3 ); type++ ) {

			const int16_t* scan = vp9_levels_scan ( tx, type );
			stock::list < int16_t >& near = of.near_levels [ tx ] [ type ];
			int32_t side = 4 << tx;
			int32_t count = side * side;

			near.fill ( count * 2, static_cast < int16_t > ( 0 ) );

			for ( int32_t c = 1; c < count; c++ ) {

				int32_t row = scan [ c ] / side;
				int32_t col = scan [ c ] % side;
				int32_t above = scan [ c ] - side;
				int32_t left = scan [ c ] - 1;

				near [ c * 2 ] = static_cast < int16_t > ( row > 0 && ( col == 0 || type != 1 ) ? above : left );
				near [ c * 2 + 1 ] = static_cast < int16_t > ( col > 0 && ( row == 0 || type != 2 ) ? left : above );

			}

		}

}

const int16_t* films::vp9_levels_scan ( int32_t tx, int32_t type ) {

	const int16_t* const scans [ 3 ] [ 3 ] = {

		{ vp9_scan_4_plain, vp9_scan_4_across, vp9_scan_4_down },
		{ vp9_scan_8_plain, vp9_scan_8_across, vp9_scan_8_down },
		{ vp9_scan_16_plain, vp9_scan_16_across, vp9_scan_16_down }

	};

	return tx == 3 ? vp9_scan_32 : scans [ tx ] [ type == 3 ? 0 : type ];

}

int32_t films::vp9_level_size ( vp9_tile& tile, const uint8_t* spread, int32_t depth ) {

	const uint8_t bits [ 5 ] [ 5 ] = { { 159 }, { 165, 145 }, { 173, 148, 140 }, { 176, 155, 140, 135 }, { 180, 157, 141, 134, 130 } };
	const uint8_t most [ 14 ] = { 254, 254, 254, 252, 249, 243, 230, 196, 177, 153, 140, 133, 130, 129 };
	const uint8_t bases [ 5 ] = { 5, 7, 11, 19, 35 };
	vp9_bits& from = tile.bits;

	if ( !vp9_take ( from, spread [ 0 ] ) ) {

		if ( !vp9_take ( from, spread [ 1 ] ) )
			return 2;

		return vp9_take ( from, spread [ 2 ] ) ? 4 : 3;

	}

	int32_t kind = 0;

	if ( !vp9_take ( from, spread [ 3 ] ) )
		kind = vp9_take ( from, spread [ 4 ] ) ? 1 : 0;
	else if ( !vp9_take ( from, spread [ 5 ] ) )
		kind = vp9_take ( from, spread [ 6 ] ) ? 3 : 2;
	else
		kind = vp9_take ( from, spread [ 7 ] ) ? 5 : 4;

	int32_t more = 0;

	if ( kind < 5 ) {

		for ( int32_t i = 0; i <= kind; i++ )
			more = ( more << 1 ) | ( vp9_take ( from, bits [ kind ] [ i ] ) ? 1 : 0 );

		return bases [ kind ] + more;

	}

	for ( int32_t i = 8; i < depth; i++ )
		more = ( more << 1 ) | ( vp9_take ( from, 255 ) ? 1 : 0 );

	for ( uint8_t chance : most )
		more = ( more << 1 ) | ( vp9_take ( from, chance ) ? 1 : 0 );

	return 67 + more;

}

int32_t films::vp9_levels_read ( vp9_decoder& of, vp9_tile& tile, int32_t plane, int32_t tx, int32_t type, int32_t context ) {

	const uint8_t bands_4 [ 16 ] = { 0, 1, 1, 2, 2, 2, 3, 3, 3, 3, 4, 4, 4, 5, 5, 5 };
	const uint8_t bands [ 21 ] = { 0, 1, 1, 2, 2, 2, 3, 3, 3, 3, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4 };
	const uint8_t weights [ 5 ] = { 0, 1, 2, 3, 3 };
	int32_t inter = tile.now->refs [ 0 ] > 0 ? 1 : 0;
	const uint8_t ( &chances ) [ 6 ] [ 6 ] [ 3 ] = of.chances.coefs [ tx ] [ plane > 0 ] [ inter ];
	uint32_t ( &tokens ) [ 6 ] [ 6 ] [ 3 ] = tile.counts.tokens [ tx ] [ plane > 0 ] [ inter ];
	uint32_t ( &more ) [ 6 ] [ 6 ] [ 2 ] = tile.counts.more [ tx ] [ plane > 0 ] [ inter ];
	const int32_t ( &quants ) [ 2 ] = of.quants [ tile.now->segment ] [ plane > 0 ];
	const int16_t* scan = vp9_levels_scan ( tx, type );
	const int16_t* near = of.near_levels [ tx ] [ type == 3 ? 0 : type ].data ( );
	const int64_t limit = ( 1ll << ( 7 + of.kept.depth ) ) - 1;
	int32_t log = tx + 2;
	int32_t side = 1 << log;
	int32_t count = side * side;
	int32_t at = 0;
	bool ask = true;

	tile.last_row = 0;
	tile.last_col = 0;

	for ( ; at < count; at++ ) {

		int32_t band = tx == 0 ? bands_4 [ at ] : at < 21 ? bands [ at ] : 5;
		int32_t place = scan [ at ];

		if ( at > 0 )
			context = ( 1 + tile.sizes [ near [ at * 2 ] ] + tile.sizes [ near [ at * 2 + 1 ] ] ) >> 1;

		const uint8_t* by = chances [ band ] [ context ];

		if ( ask ) {

			bool go = vp9_take ( tile.bits, by [ 0 ] );

			more [ band ] [ context ] [ go ]++;

			if ( !go )
				break;

		}

		if ( !vp9_take ( tile.bits, by [ 1 ] ) ) {

			tokens [ band ] [ context ] [ 0 ]++;
			tile.sizes [ place ] = 0;
			ask = false;
			continue;

		}

		int32_t size = 1;

		if ( vp9_take ( tile.bits, by [ 2 ] ) ) {

			tokens [ band ] [ context ] [ 2 ]++;
			size = vp9_level_size ( tile, of.spread [ by [ 2 ] ], of.kept.depth );
			tile.sizes [ place ] = size < 5 ? weights [ size ] : size < 11 ? 4 : 5;

		} else {

			tokens [ band ] [ context ] [ 1 ]++;
			tile.sizes [ place ] = 1;

		}

		int64_t value = static_cast < int64_t > ( size ) * quants [ at > 0 ];

		if ( tx == 3 )
			value >>= 1;

		int32_t level = static_cast < int32_t > ( stock::min ( value, limit ) );
		int32_t row = place >> log;
		int32_t col = place & ( side - 1 );

		tile.levels [ ( col << log ) + row ] = vp9_take ( tile.bits, 128 ) ? -level : level;
		tile.last_row = stock::max ( tile.last_row, row );
		tile.last_col = stock::max ( tile.last_col, col );
		ask = true;

	}

	return at;

}