#include "films/av1/residue/residue.h"
#include "films/av1/heading/heading.h"
#include "films/av1/tables/light/light.h"
#include "films/av1/tables/shapes/shapes.h"
#include "films/av1/tables/strong/strong.h"
#include "films/av1/walks/walks.h"
#include "stock/essentials/basics/basics.h"
#include "stock/memory/bytes/bytes.h"

int32_t films::av1_types_set ( const av1_decoder& of, bool inter, int32_t tx ) {

	int32_t small = av1_tx_small [ tx ];
	int32_t large = av1_tx_large [ tx ];

	if ( large > AV1_TX_32X32 )
		return 0;

	if ( inter )
		return of.head.few_types || large == AV1_TX_32X32 ? 3 : small == AV1_TX_16X16 ? 2 : 1;

	if ( large == AV1_TX_32X32 )
		return 0;

	return of.head.few_types || small == AV1_TX_16X16 ? 2 : 1;

}

int32_t films::av1_type_read ( const av1_decoder& of, av1_tile& tile, int32_t tx ) {

	const uint8_t filled_modes [ 5 ] = { 0, 1, 2, 6, 0 };
	const av1_block& now = *tile.now;
	av1_chances& chances = tile.chances;
	int32_t set = av1_types_set ( of, now.inter, tx );
	int32_t small = av1_tx_small [ tx ];

	if ( set == 0 || av1_segment_quant ( of, now.segment, of.head.quant ) == 0 )
		return AV1_TYPE_DCT;

	if ( now.inter ) {

		if ( set == 1 )
			return av1_types_inter [ 0 ] [ av1_take ( tile.bits, chances.type_inter_16 [ small ], 16 ) ];

		if ( set == 2 )
			return av1_types_inter [ 1 ] [ av1_take ( tile.bits, chances.type_inter_12, 12 ) ];

		return av1_types_inter [ 2 ] [ av1_take ( tile.bits, chances.type_inter_2 [ small ], 2 ) ];

	}

	int32_t mode = tile.filled >= 0 ? filled_modes [ tile.filled ] : now.mode;

	if ( set == 1 )
		return av1_types_intra [ 0 ] [ av1_take ( tile.bits, chances.type_intra_7 [ small ] [ mode ], 7 ) ];

	return av1_types_intra [ 1 ] [ av1_take ( tile.bits, chances.type_intra_5 [ small ] [ mode ], 5 ) ];

}

int32_t films::av1_type_of ( const av1_decoder& of, const av1_tile& tile, int32_t plane, int32_t tx, int32_t x, int32_t y ) {

	const av1_block& now = *tile.now;

	if ( tile.lossless || av1_tx_large [ tx ] > AV1_TX_32X32 )
		return AV1_TYPE_DCT;

	if ( plane == 0 )
		return tile.types [ y & 31 ] [ x & 31 ];

	int32_t set = av1_types_set ( of, now.inter, tx );

	if ( !now.inter ) {

		int32_t type = av1_type_of_mode [ now.color_mode ];

		return av1_types_allowed_intra [ set ] [ type ] ? type : AV1_TYPE_DCT;

	}

	int32_t col = stock::max ( tile.col, x << of.sequence.across );
	int32_t row = stock::max ( tile.row, y << of.sequence.down );
	int32_t type = tile.types [ row & 31 ] [ col & 31 ];

	return av1_types_allowed_inter [ set ] [ type ] ? type : AV1_TYPE_DCT;

}

int32_t films::av1_near_none ( const av1_decoder& of, const av1_tile& tile, int32_t plane, int32_t tx, int32_t x, int32_t y ) {

	const uint8_t* above = tile.above_levels [ plane ].data ( ) + x;
	const uint8_t* left = tile.left_levels [ plane ] + y;
	int32_t wide = 1 << ( av1_tx_wide_log [ tx ] - 2 );
	int32_t high = 1 << ( av1_tx_high_log [ tx ] - 2 );
	int32_t up = 0;
	int32_t back = 0;

	if ( plane == 0 ) {

		if ( tile.wide == wide && tile.high == high )
			return 0;

		for ( int32_t i = 0; i < wide; i++ )
			up = stock::max < int32_t > ( up, above [ i ] );

		for ( int32_t i = 0; i < high; i++ )
			back = stock::max < int32_t > ( back, left [ i ] );

		int32_t most = stock::max ( up, back );
		int32_t least = stock::min ( up, back );

		if ( most == 0 )
			return 1;

		if ( least == 0 )
			return most > 3 ? 3 : 2;

		return most <= 3 ? 4 : least <= 3 ? 5 : 6;

	}

	const uint8_t* above_signs = tile.above_signs [ plane ].data ( ) + x;
	const uint8_t* left_signs = tile.left_signs [ plane ] + y;
	int32_t size = av1_plane_size [ tile.now->size ] [ of.sequence.across ] [ of.sequence.down ];

	for ( int32_t i = 0; i < wide; i++ )
		up |= above [ i ] | above_signs [ i ];

	for ( int32_t i = 0; i < high; i++ )
		back |= left [ i ] | left_signs [ i ];

	return 7 + ( up ? 1 : 0 ) + ( back ? 1 : 0 ) + ( av1_wide_4 [ size ] * av1_high_4 [ size ] > wide * high ? 3 : 0 );

}

int32_t films::av1_near_sign ( const av1_tile& tile, int32_t plane, int32_t tx, int32_t x, int32_t y ) {

	const uint8_t* above = tile.above_signs [ plane ].data ( ) + x;
	const uint8_t* left = tile.left_signs [ plane ] + y;
	int32_t sum = 0;

	for ( int32_t i = 0; i < 1 << ( av1_tx_wide_log [ tx ] - 2 ); i++ )
		sum += above [ i ] == 1 ? -1 : above [ i ] == 2 ? 1 : 0;

	for ( int32_t i = 0; i < 1 << ( av1_tx_high_log [ tx ] - 2 ); i++ )
		sum += left [ i ] == 1 ? -1 : left [ i ] == 2 ? 1 : 0;

	return sum < 0 ? 1 : sum > 0 ? 2 : 0;

}

int32_t films::av1_end_read ( av1_tile& tile, int32_t group, int32_t color, int32_t tx, bool flat ) {

	av1_level_chances& chances = tile.chances.levels;
	av1_bits& bits = tile.bits;
	int32_t one = flat ? 1 : 0;
	int32_t part = 0;

	switch ( stock::min < int32_t > ( av1_tx_wide_log [ tx ], 5 ) + stock::min < int32_t > ( av1_tx_high_log [ tx ], 5 ) - 4 ) {

		case 0:
			part = av1_take ( bits, chances.end_16 [ color ] [ one ], 5 );
			break;

		case 1:
			part = av1_take ( bits, chances.end_32 [ color ] [ one ], 6 );
			break;

		case 2:
			part = av1_take ( bits, chances.end_64 [ color ] [ one ], 7 );
			break;

		case 3:
			part = av1_take ( bits, chances.end_128 [ color ] [ one ], 8 );
			break;

		case 4:
			part = av1_take ( bits, chances.end_256 [ color ] [ one ], 9 );
			break;

		case 5:
			part = av1_take ( bits, chances.end_512 [ color ], 10 );
			break;

		default:
			part = av1_take ( bits, chances.end_1024 [ color ], 11 );
			break;

	}

	if ( part < 2 )
		return part + 1;

	int32_t end = ( 1 << ( part - 1 ) ) + 1;

	if ( av1_flag ( bits, chances.end_more [ group ] [ color ] [ part - 2 ] ) )
		end += 1 << ( part - 2 );

	return part > 2 ? end + av1_number ( bits, part - 2 ) : end;

}

int32_t films::av1_near_base ( const uint8_t* at, int32_t kind, int32_t row, int32_t col, int32_t wide, int32_t high ) {

	int32_t sum = stock::min < int32_t > ( at [ 1 ], 3 ) + stock::min < int32_t > ( at [ AV1_LEVEL_STRIDE ], 3 );

	if ( kind == AV1_CLASS_BOTH ) {

		sum += stock::min < int32_t > ( at [ AV1_LEVEL_STRIDE + 1 ], 3 ) + stock::min < int32_t > ( at [ 2 ], 3 ) + stock::min < int32_t > ( at [ 2 * AV1_LEVEL_STRIDE ], 3 );

		int32_t near = stock::min ( ( sum + 1 ) >> 1, 4 );
		int32_t slant = row + col;

		if ( slant == 0 )
			return 0;

		if ( high > wide && row < 2 )
			return near + 11;

		if ( wide > high && col < 2 )
			return near + 16;

		return near + ( slant < 2 ? 1 : slant < 4 ? 6 : 21 );

	}

	int32_t step = kind == AV1_CLASS_ACROSS ? 1 : AV1_LEVEL_STRIDE;

	sum += stock::min < int32_t > ( at [ 2 * step ], 3 ) + stock::min < int32_t > ( at [ 3 * step ], 3 ) + stock::min < int32_t > ( at [ 4 * step ], 3 );

	return stock::min ( ( sum + 1 ) >> 1, 4 ) + 26 + 5 * stock::min ( kind == AV1_CLASS_DOWN ? row : col, 2 );

}

int32_t films::av1_near_more ( const uint8_t* at, int32_t kind, int32_t row, int32_t col ) {

	int32_t third = kind == AV1_CLASS_BOTH ? AV1_LEVEL_STRIDE + 1 : kind == AV1_CLASS_ACROSS ? 2 : 2 * AV1_LEVEL_STRIDE;
	int32_t near = stock::min ( ( at [ 1 ] + at [ AV1_LEVEL_STRIDE ] + at [ third ] + 1 ) >> 1, 6 );

	if ( ( row | col ) == 0 )
		return near;

	bool close = kind == AV1_CLASS_BOTH ? row < 2 && col < 2 : kind == AV1_CLASS_ACROSS ? col == 0 : row == 0;

	return near + ( close ? 7 : 14 );

}

void films::av1_levels_walk ( av1_tile& tile, int32_t group, int32_t color, int32_t tx, int32_t kind, int32_t end ) {

	int32_t kept = av1_tx_kept [ tx ];
	int32_t wide_log = av1_tx_wide_log [ kept ];
	int32_t high_log = av1_tx_high_log [ kept ];
	int32_t count = 1 << ( wide_log + high_log );
	const uint16_t* walk = av1_walks [ tx ];
	av1_level_chances& chances = tile.chances.levels;
	uint16_t ( &base ) [ 42 ] [ 5 ] = chances.base [ group ] [ color ];
	uint16_t ( &more ) [ 21 ] [ 5 ] = chances.more [ stock::min < int32_t > ( group, AV1_TX_32X32 ) ] [ color ];

	for ( int32_t i = end - 1; i >= 0; i-- ) {

		int32_t place = av1_walk_place ( walk, kind, wide_log, high_log, i );
		int32_t row = place >> wide_log;
		int32_t col = place - ( row << wide_log );
		uint8_t* at = tile.seen + row * AV1_LEVEL_STRIDE + col;
		int32_t level = 0;

		if ( i == end - 1 )
			level = av1_take ( tile.bits, chances.last [ group ] [ color ] [ i == 0 ? 0 : i <= count / 8 ? 1 : i <= count / 4 ? 2 : 3 ], 3 ) + 1;
		else
			level = av1_take ( tile.bits, base [ av1_near_base ( at, kind, row, col, av1_tx_wide_log [ tx ], av1_tx_high_log [ tx ] ) ], 4 );

		if ( level > AV1_LEVEL_PLAIN ) {

			uint16_t* by = more [ av1_near_more ( at, kind, row, col ) ];

			for ( int32_t k = 0; k < 4; k++ ) {

				int32_t step = av1_take ( tile.bits, by, 4 );

				level += step;

				if ( step < 3 )
					break;

			}

		}

		*at = static_cast < uint8_t > ( level );

	}

}

int32_t films::av1_golomb_read ( av1_tile& tile ) {

	int32_t length = 1;

	while ( !av1_bit ( tile.bits ) )
		if ( ++length > AV1_GOLOMB_MOST ) {

			tile.problem = "an AV1 frame holds a value that is too large";
			return 0;

		}

	return ( 1 << ( length - 1 ) ) | av1_number ( tile.bits, length - 1 );

}

int32_t films::av1_levels_scale ( const av1_decoder& of, av1_tile& tile, int32_t plane, int32_t tx, int32_t type, int32_t kind, int32_t end, int32_t near_sign ) {

	int32_t kept = av1_tx_kept [ tx ];
	int32_t wide_log = av1_tx_wide_log [ kept ];
	int32_t high_log = av1_tx_high_log [ kept ];
	int32_t area = av1_tx_wide_log [ tx ] + av1_tx_high_log [ tx ];
	int32_t shift = area > 10 ? 2 : area > 8 ? 1 : 0;
	int32_t top = ( 1 << ( 7 + of.sequence.depth ) ) - 1;
	int32_t matrix = tile.lossless || !of.head.matrices || type >= AV1_TYPE_NONE ? 15 : of.head.matrix [ plane ];
	const uint8_t* weights = nullptr;
	const uint16_t* walk = av1_walks [ tx ];
	int64_t sum = 0;
	int32_t sign_kind = 0;

	if ( matrix < 15 )
		weights = ( matrix < 8 ? av1_matrices_strong [ matrix ] [ plane ? 1 : 0 ] : av1_matrices_light [ matrix - 8 ] [ plane ? 1 : 0 ] ) + av1_matrix_places [ tx ];

	tile.level_rows = 0;
	tile.level_cols = 0;

	for ( int32_t i = 0; i < end; i++ ) {

		int32_t place = av1_walk_place ( walk, kind, wide_log, high_log, i );
		int32_t row = place >> wide_log;
		int32_t col = place - ( row << wide_log );
		int32_t level = tile.seen [ row * AV1_LEVEL_STRIDE + col ];

		if ( level == 0 )
			continue;

		bool minus = i == 0 ? av1_flag ( tile.bits, tile.chances.levels.sign [ plane ? 1 : 0 ] [ near_sign ] ) : av1_bit ( tile.bits ) != 0;

		if ( level > AV1_LEVEL_TOP )
			level = ( av1_golomb_read ( tile ) + AV1_LEVEL_TOP ) & 0xFFFFF;

		if ( place == 0 )
			sign_kind = minus ? 1 : 2;

		int32_t by = tile.quants [ plane ] [ place ? 1 : 0 ];

		if ( weights )
			by = ( by * weights [ place ] + 16 ) >> 5;

		int32_t value = static_cast < int32_t > ( ( static_cast < int64_t > ( level ) * by ) & 0xFFFFFF ) >> shift;

		sum += level;
		tile.levels [ place ] = minus ? -stock::min ( value, top + 1 ) : stock::min ( value, top );
		tile.level_rows = stock::max ( tile.level_rows, row + 1 );
		tile.level_cols = stock::max ( tile.level_cols, col + 1 );

	}

	return static_cast < int32_t > ( stock::min < int64_t > ( sum, 63 ) ) | ( sign_kind << 8 );

}

int32_t films::av1_levels_read ( const av1_decoder& of, av1_tile& tile, int32_t plane, int32_t tx, int32_t x, int32_t y, int32_t& type ) {

	int32_t across = plane ? of.sequence.across : 0;
	int32_t down = plane ? of.sequence.down : 0;
	int32_t near_y = y & ( 31 >> down );
	int32_t wide = 1 << ( av1_tx_wide_log [ tx ] - 2 );
	int32_t high = 1 << ( av1_tx_high_log [ tx ] - 2 );
	int32_t group = ( av1_tx_small [ tx ] + av1_tx_large [ tx ] + 1 ) >> 1;
	int32_t color = plane ? 1 : 0;
	int32_t end = 0;
	int32_t sums = 0;
	bool none = av1_flag ( tile.bits, tile.chances.levels.none [ group ] [ av1_near_none ( of, tile, plane, tx, x, near_y ) ] );

	if ( plane == 0 ) {

		uint8_t picked = static_cast < uint8_t > ( none ? AV1_TYPE_DCT : av1_type_read ( of, tile, tx ) );

		for ( int32_t i = 0; i < high; i++ )
			stock::bytes_fill ( tile.types [ ( y + i ) & 31 ] + ( x & 31 ), picked, wide );

	}

	if ( !none ) {

		type = av1_type_of ( of, tile, plane, tx, x, y );

		int32_t kind = av1_type_class ( type );
		int32_t near_sign = av1_near_sign ( tile, plane, tx, x, near_y );

		end = av1_end_read ( tile, group, color, tx, kind != AV1_CLASS_BOTH );
		av1_levels_walk ( tile, group, color, tx, kind, end );
		sums = av1_levels_scale ( of, tile, plane, tx, type, kind, end, near_sign );
		stock::bytes_zero ( tile.seen, tile.level_rows * AV1_LEVEL_STRIDE );

	}

	int32_t room_wide = stock::clamp ( ( of.head.cols >> across ) - x, 0, wide );
	int32_t room_high = stock::clamp ( ( of.head.rows >> down ) - y, 0, high );
	uint8_t* above = tile.above_levels [ plane ].data ( ) + x;
	uint8_t* above_signs = tile.above_signs [ plane ].data ( ) + x;
	uint8_t* left = tile.left_levels [ plane ] + near_y;
	uint8_t* left_signs = tile.left_signs [ plane ] + near_y;

	stock::bytes_zero ( above, wide );
	stock::bytes_zero ( above_signs, wide );
	stock::bytes_zero ( left, high );
	stock::bytes_zero ( left_signs, high );
	stock::bytes_fill ( above, static_cast < uint8_t > ( sums & 63 ), room_wide );
	stock::bytes_fill ( above_signs, static_cast < uint8_t > ( sums >> 8 ), room_wide );
	stock::bytes_fill ( left, static_cast < uint8_t > ( sums & 63 ), room_high );
	stock::bytes_fill ( left_signs, static_cast < uint8_t > ( sums >> 8 ), room_high );

	return end;

}