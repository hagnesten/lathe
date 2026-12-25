#include "films/hevc/offsets/offsets.h"
#include "films/hevc/asking/asking.h"
#include "films/hevc/beside/beside.h"
#include "stock/essentials/basics/basics.h"

void films::hevc_offset_told ( const hevc_decoder& of, hevc_walk& in, int32_t plane ) {

	hevc_offset& made = in.tree->offsets [ plane ];
	int32_t most = ( 1 << ( stock::min ( of.now.depth, 10 ) - 5 ) ) - 1;
	int32_t scale = of.look.offset_scales [ plane == 0 ? 0 : 1 ];

	if ( plane == 2 )
		made.kind = in.tree->offsets [ 1 ].kind;
	else if ( avc_bin ( in.chances, HEVC_CHANCE_OFFSET_KIND ) )
		made.kind = avc_even_bin ( in.chances ) ? hevc_offset_kind::EDGE : hevc_offset_kind::BAND;

	if ( made.kind == hevc_offset_kind::NONE )
		return;

	for ( int32_t i = 1; i < 5; i++ )
		made.values [ i ] = static_cast < int16_t > ( hevc_even_run ( in, most ) << scale );

	if ( made.kind == hevc_offset_kind::BAND ) {

		for ( int32_t i = 1; i < 5; i++ )
			if ( made.values [ i ] != 0 && avc_even_bin ( in.chances ) )
				made.values [ i ] = static_cast < int16_t > ( -made.values [ i ] );

		made.band = static_cast < uint8_t > ( hevc_even_bins ( in, 5 ) );

		return;

	}

	made.values [ 3 ] = static_cast < int16_t > ( -made.values [ 3 ] );
	made.values [ 4 ] = static_cast < int16_t > ( -made.values [ 4 ] );
	made.way = plane == 2 ? in.tree->offsets [ 1 ].way : static_cast < uint8_t > ( hevc_even_bins ( in, 2 ) );

}

void films::hevc_offsets_read ( const hevc_decoder& of, hevc_walk& in ) {

	const hevc_head& head = in.rules->head;
	int32_t beside [ 2 ] = { in.tree_x > 0 ? in.at - 1 : -1, in.tree_y > 0 ? in.at - of.now.across : -1 };

	if ( !head.offsets_luma && !head.offsets_chroma )
		return;

	for ( int32_t from : beside ) {

		if ( from < 0 || of.trees [ from ].address != in.address || of.tiles [ from ] != of.tiles [ in.at ] )
			continue;

		if ( !avc_bin ( in.chances, HEVC_CHANCE_OFFSET_MERGE ) )
			continue;

		for ( int32_t plane = 0; plane < 3; plane++ )
			in.tree->offsets [ plane ] = of.trees [ from ].offsets [ plane ];

		return;

	}

	for ( int32_t plane = 0; plane < ( of.now.chroma == 0 ? 1 : 3 ); plane++ )
		if ( plane == 0 ? head.offsets_luma : head.offsets_chroma )
			hevc_offset_told ( of, in, plane );

}

bool films::hevc_offset_open ( const hevc_decoder& of, int32_t x, int32_t y, int32_t to_x, int32_t to_y ) {

	if ( to_x < 0 || to_y < 0 || to_x >= of.now.across || to_y >= of.now.down )
		return false;

	int32_t mine = y * of.now.across + x;
	int32_t theirs = to_y * of.now.across + to_x;
	const hevc_tree& tree = of.trees [ mine ];
	const hevc_tree& other = of.trees [ theirs ];

	if ( of.tiles [ mine ] != of.tiles [ theirs ] && !of.look.across_tiles )
		return false;

	if ( tree.address == other.address )
		return true;

	if ( other.slice < 0 )
		return false;

	return of.slices [ of.tile_place [ mine ] > of.tile_place [ theirs ] ? tree.slice : other.slice ]->head.across;

}

void films::hevc_offset_bands ( const hevc_decoder& of, const hevc_offset& from, int32_t plane, int32_t x, int32_t y, uint16_t* out ) {

	int32_t across = plane == 0 ? 0 : of.shift_across;
	int32_t down = plane == 0 ? 0 : of.shift_down;
	int32_t wide = stock::min ( ( 1 << of.now.unit ) >> across, ( of.now.width >> across ) - x );
	int32_t high = stock::min ( ( 1 << of.now.unit ) >> down, ( of.now.height >> down ) - y );
	int32_t stride = of.strides [ plane ];
	int32_t shift = of.now.depth - 5;
	int32_t most = ( 1 << of.now.depth ) - 1;
	int32_t bands [ 32 ] = { };

	for ( int32_t i = 0; i < 4; i++ )
		bands [ ( from.band + i ) & 31 ] = from.values [ i + 1 ];

	for ( int32_t row = 0; row < high; row++ ) {

		uint16_t* at = out + static_cast < int64_t > ( y + row ) * stride + x;

		for ( int32_t i = 0; i < wide; i++ )
			at [ i ] = static_cast < uint16_t > ( stock::clamp ( at [ i ] + bands [ at [ i ] >> shift ], 0, most ) );

	}

}

void films::hevc_offset_edges ( const hevc_decoder& of, const hevc_offset& from, int32_t plane, int32_t x, int32_t y, uint16_t* out ) {

	const int8_t ways [ 4 ] [ 2 ] = { { 1, 0 }, { 0, 1 }, { 1, 1 }, { -1, 1 } };
	int32_t across = plane == 0 ? 0 : of.shift_across;
	int32_t down = plane == 0 ? 0 : of.shift_down;
	int32_t full_wide = ( 1 << of.now.unit ) >> across;
	int32_t full_high = ( 1 << of.now.unit ) >> down;
	int32_t picture_wide = of.now.width >> across;
	int32_t picture_high = of.now.height >> down;
	int32_t wide = stock::min ( full_wide, picture_wide - x );
	int32_t high = stock::min ( full_high, picture_high - y );
	int32_t stride = of.strides [ plane ];
	int32_t most = ( 1 << of.now.depth ) - 1;
	int32_t step_x = ways [ from.way ] [ 0 ];
	int32_t step_y = ways [ from.way ] [ 1 ];
	int32_t step = step_y * stride + step_x;
	int32_t changes [ 5 ] = { from.values [ 1 ], from.values [ 2 ], 0, from.values [ 3 ], from.values [ 4 ] };
	const uint16_t* source = of.before [ plane ].data ( );
	bool open [ 3 ] [ 3 ] = { };

	for ( int32_t i = 0; i < 9; i++ )
		open [ i / 3 ] [ i % 3 ] = i == 4 || hevc_offset_open ( of, x / full_wide, y / full_high, x / full_wide + i % 3 - 1, y / full_high + i / 3 - 1 );

	for ( int32_t row = 0; row < high; row++ ) {

		int64_t first = static_cast < int64_t > ( y + row ) * stride + x;

		for ( int32_t i = 0; i < wide; i++ ) {

			if ( row == 0 || i == 0 || row == high - 1 || i == wide - 1 ) {

				bool all = true;

				for ( int32_t way = -1; way < 2; way += 2 ) {

					int32_t to_x = i + step_x * way;
					int32_t to_y = row + step_y * way;

					all = all && x + to_x < picture_wide && y + to_y < picture_high && open [ to_y < 0 ? 0 : to_y < full_high ? 1 : 2 ] [ to_x < 0 ? 0 : to_x < full_wide ? 1 : 2 ];

				}

				if ( !all )
					continue;

			}

			const uint16_t* at = source + first + i;
			int32_t value = at [ 0 ];
			int32_t one = at [ -step ];
			int32_t other = at [ step ];
			int32_t kind = 2 + ( value > one ? 1 : 0 ) - ( value < one ? 1 : 0 ) + ( value > other ? 1 : 0 ) - ( value < other ? 1 : 0 );

			out [ first + i ] = static_cast < uint16_t > ( stock::clamp ( value + changes [ kind ], 0, most ) );

		}

	}

}

void films::hevc_offset_keep ( const hevc_decoder& of, int32_t plane, int32_t x, int32_t y, uint16_t* out ) {

	int32_t across = plane == 0 ? 0 : of.shift_across;
	int32_t down = plane == 0 ? 0 : of.shift_down;
	int32_t side = 1 << of.now.unit;
	int32_t stride = of.strides [ plane ];
	const uint16_t* source = of.before [ plane ].data ( );

	for ( int32_t row = 0; row < side && y + row < of.now.height; row += 4 ) {

		for ( int32_t i = 0; i < side && x + i < of.now.width; i += 4 ) {

			if ( ( hevc_spot_at ( of, x + i, y + row ).marks & HEVC_SPOT_EXACT ) == 0 )
				continue;

			for ( int32_t to_y = 0; to_y < 4 >> down; to_y++ ) {

				int64_t first = static_cast < int64_t > ( ( ( y + row ) >> down ) + to_y ) * stride + ( ( x + i ) >> across );

				for ( int32_t to_x = 0; to_x < 4 >> across; to_x++ )
					out [ first + to_x ] = source [ first + to_x ];

			}

		}

	}

}

void films::hevc_offsets_draw ( hevc_decoder& of, int32_t x, int32_t y ) {

	const hevc_tree& tree = of.trees [ y * of.now.across + x ];

	if ( tree.slice < 0 )
		return;

	for ( int32_t plane = 0; plane < ( of.now.chroma == 0 ? 1 : 3 ); plane++ ) {

		const hevc_offset& from = tree.offsets [ plane ];
		uint16_t* out = of.pictures [ of.current ].planes [ plane ].data ( );
		int32_t first_x = x << of.now.unit;
		int32_t first_y = y << of.now.unit;
		int32_t to_x = first_x >> ( plane == 0 ? 0 : of.shift_across );
		int32_t to_y = first_y >> ( plane == 0 ? 0 : of.shift_down );

		if ( from.kind == hevc_offset_kind::NONE )
			continue;

		if ( from.kind == hevc_offset_kind::BAND )
			hevc_offset_bands ( of, from, plane, to_x, to_y, out );
		else
			hevc_offset_edges ( of, from, plane, to_x, to_y, out );

		if ( tree.exact )
			hevc_offset_keep ( of, plane, first_x, first_y, out );

	}

}