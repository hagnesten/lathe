#include "films/av1/moving/moving.h"
#include "films/av1/guessing/guessing.h"
#include "films/av1/masking/masking.h"
#include "films/av1/placing/placing.h"
#include "films/av1/tables/filters/filters.h"
#include "films/av1/tables/shapes/shapes.h"
#include "films/av1/warping/warping.h"
#include "stock/essentials/basics/basics.h"
#include "stock/memory/bytes/bytes.h"

void films::av1_scale_set ( const av1_head& head, const raw_picture& from, av1_scale& out ) {

	int32_t whole = 1 << AV1_SCALE_PLACES;

	out.from = &from;
	out.across = ( ( from.width << AV1_SCALE_PLACES ) + head.width / 2 ) / head.width;
	out.down = ( ( from.height << AV1_SCALE_PLACES ) + head.height / 2 ) / head.height;
	out.scaled = out.across != whole || out.down != whole;
	out.step_across = ( out.across + 8 ) >> 4;
	out.step_down = ( out.down + 8 ) >> 4;

}

void films::av1_sample_row ( const uint16_t* from, int16_t* to, int32_t count, int32_t first, int32_t step, const int16_t ( &taps ) [ 16 ] [ 8 ], int32_t shift ) {

	int16_t* __restrict out = to;
	const int32_t half = 1 << ( shift - 1 );

	if ( step == AV1_STEP_WHOLE ) {

		const int16_t* by = taps [ first >> 6 ];
		const uint16_t* in = from - AV1_TAPS_BEFORE;

		if ( first >> 6 == 0 ) {

			for ( int32_t i = 0; i < count; i++ )
				out [ i ] = static_cast < int16_t > ( from [ i ] << ( 7 - shift ) );

			return;

		}

		const int32_t a = by [ 0 ];
		const int32_t b = by [ 1 ];
		const int32_t c = by [ 2 ];
		const int32_t d = by [ 3 ];
		const int32_t e = by [ 4 ];
		const int32_t f = by [ 5 ];
		const int32_t g = by [ 6 ];
		const int32_t h = by [ 7 ];

		for ( int32_t i = 0; i < count; i++ ) {

			int32_t sum = in [ i ] * a + in [ i + 1 ] * b + in [ i + 2 ] * c + in [ i + 3 ] * d + in [ i + 4 ] * e + in [ i + 5 ] * f + in [ i + 6 ] * g + in [ i + 7 ] * h;

			out [ i ] = static_cast < int16_t > ( ( sum + half ) >> shift );

		}

		return;

	}

	for ( int32_t i = 0; i < count; i++ ) {

		int32_t place = first + i * step;
		const int16_t* by = taps [ ( place >> 6 ) & 15 ];
		const uint16_t* in = from + ( place >> 10 ) - AV1_TAPS_BEFORE;
		int32_t sum = 0;

		for ( int32_t t = 0; t < AV1_TAPS; t++ )
			sum += in [ t ] * by [ t ];

		out [ i ] = static_cast < int16_t > ( ( sum + half ) >> shift );

	}

}

void films::av1_sample_column ( const int16_t* from, int16_t* to, int32_t count, const int16_t* taps, int32_t shift ) {

	int16_t* __restrict out = to;
	const int16_t* in = from;
	const int32_t half = 1 << ( shift - 1 );
	const int32_t a = taps [ 0 ];
	const int32_t b = taps [ 1 ];
	const int32_t c = taps [ 2 ];
	const int32_t d = taps [ 3 ];
	const int32_t e = taps [ 4 ];
	const int32_t f = taps [ 5 ];
	const int32_t g = taps [ 6 ];
	const int32_t h = taps [ 7 ];
	const int32_t line = AV1_SQUARE;

	for ( int32_t i = 0; i < count; i++ ) {

		int32_t sum = in [ i ] * a + in [ i + line ] * b + in [ i + 2 * line ] * c + in [ i + 3 * line ] * d + in [ i + 4 * line ] * e + in [ i + 5 * line ] * f + in [ i + 6 * line ] * g + in [ i + 7 * line ] * h;

		out [ i ] = static_cast < int16_t > ( ( sum + half ) >> shift );

	}

}

void films::av1_sample_read ( av1_tile& tile, const av1_sample& by, int16_t* to ) {

	int32_t first_x = static_cast < int32_t > ( by.x & 1023 );
	int32_t first_y = static_cast < int32_t > ( by.y & 1023 );
	int64_t x = by.x >> 10;
	int64_t y = by.y >> 10;
	int32_t need_x = ( ( first_x + ( by.wide - 1 ) * by.step_x ) >> 10 ) + AV1_TAPS;
	int32_t need_y = ( ( first_y + ( by.high - 1 ) * by.step_y ) >> 10 ) + AV1_TAPS;
	const uint16_t* from = nullptr;
	int64_t pitch = by.stride;

	if ( x < AV1_TAPS_BEFORE || y < AV1_TAPS_BEFORE || x - AV1_TAPS_BEFORE + need_x > by.last_x + 1 || y - AV1_TAPS_BEFORE + need_y > by.last_y + 1 ) {

		for ( int32_t r = 0; r < need_y; r++ ) {

			const uint16_t* line = by.plane + stock::clamp < int64_t > ( y + r - AV1_TAPS_BEFORE, 0, by.last_y ) * by.stride;
			uint16_t* out = tile.patch + r * AV1_PATCH;

			for ( int32_t c = 0; c < need_x; c++ )
				out [ c ] = line [ stock::clamp < int64_t > ( x + c - AV1_TAPS_BEFORE, 0, by.last_x ) ];

		}

		from = tile.patch + AV1_TAPS_BEFORE;
		pitch = AV1_PATCH;

	} else
		from = by.plane + ( y - AV1_TAPS_BEFORE ) * by.stride + x;

	for ( int32_t r = 0; r < need_y; r++ )
		av1_sample_row ( from + r * pitch, tile.half + r * AV1_SQUARE, by.wide, first_x, by.step_x, av1_taps [ by.filter_x ], by.round_first );

	for ( int32_t r = 0; r < by.high; r++ ) {

		int32_t place = first_y + r * by.step_y;

		av1_sample_column ( tile.half + ( place >> 10 ) * AV1_SQUARE, to + r * AV1_SQUARE, by.wide, av1_taps [ by.filter_y ] [ ( place >> 6 ) & 15 ], by.round_second );

	}

}

films::av1_sample films::av1_sample_of ( const av1_decoder& of, const av1_tile& tile, const av1_region& at, const av1_block& like, int32_t list, bool pair ) {

	const uint8_t thin [ 4 ] = { 4, 5, 4, 3 };
	int32_t across = at.plane ? of.sequence.across : 0;
	int32_t down = at.plane ? of.sequence.down : 0;
	const av1_move& move = like.moves [ list ];
	const av1_scale& scale = of.scales [ tile.copied ? 0 : like.refs [ list ] ];
	const raw_picture& from = *scale.from;
	int32_t wide = tile.copied ? of.head.cols * 4 : from.width;
	int32_t high = tile.copied ? of.head.rows * 4 : from.height;
	av1_sample by;

	by.plane = from.planes [ at.plane ].data ( );
	by.stride = from.strides [ at.plane ];
	by.last_x = ( ( wide + across ) >> across ) - 1;
	by.last_y = ( ( high + down ) >> down ) - 1;
	by.wide = at.wide;
	by.high = at.high;
	by.filter_x = at.wide <= 4 ? thin [ like.filters [ 1 ] ] : like.filters [ 1 ];
	by.filter_y = at.high <= 4 ? thin [ like.filters [ 0 ] ] : like.filters [ 0 ];
	by.round_first = of.sequence.depth == 12 ? 5 : 3;
	by.round_second = pair ? 7 : of.sequence.depth == 12 ? 9 : 11;

	int64_t x = at.x * 16 + ( ( 2 * move.col ) >> across );
	int64_t y = at.y * 16 + ( ( 2 * move.row ) >> down );

	if ( !scale.scaled ) {

		by.x = x * 64;
		by.y = y * 64;
		return by;

	}

	int64_t half = static_cast < int64_t > ( 8 ) << AV1_SCALE_PLACES;

	by.x = av1_round_even ( ( x + 8 ) * scale.across - half, 8 ) + 32;
	by.y = av1_round_even ( ( y + 8 ) * scale.down - half, 8 ) + 32;
	by.step_x = scale.step_across;
	by.step_y = scale.step_down;

	return by;

}

void films::av1_sample_bend ( av1_tile& tile, const av1_sample& by, const av1_warp& warp, const av1_region& at, int32_t across, int32_t down, int16_t* to ) {

	av1_slant slant;
	const int32_t* terms = warp.terms;

	av1_slant_of ( warp, slant );

	for ( int32_t top = 0; top < at.high; top += 8 )
		for ( int32_t left = 0; left < at.wide; left += 8 ) {

			int64_t from_x = ( at.x + left + 4 ) << across;
			int64_t from_y = ( at.y + top + 4 ) << down;
			int64_t x = ( terms [ 2 ] * from_x + terms [ 3 ] * from_y + terms [ 0 ] ) >> across;
			int64_t y = ( terms [ 4 ] * from_x + terms [ 5 ] * from_y + terms [ 1 ] ) >> down;
			int64_t whole_x = x >> 16;
			int64_t whole_y = y >> 16;
			int32_t part_x = static_cast < int32_t > ( x & 65535 );
			int32_t part_y = static_cast < int32_t > ( y & 65535 );
			int32_t first = 1 << ( by.round_first - 1 );
			int32_t second = 1 << ( by.round_second - 1 );

			for ( int32_t r = -7; r < 8; r++ ) {

				const uint16_t* line = by.plane + stock::clamp < int64_t > ( whole_y + r, 0, by.last_y ) * by.stride;
				int32_t near [ 15 ] = { };

				for ( int32_t c = 0; c < 15; c++ )
					near [ c ] = line [ stock::clamp < int64_t > ( whole_x + c - 7, 0, by.last_x ) ];

				for ( int32_t c = -4; c < 4; c++ ) {

					const int16_t* taps = av1_bent_taps [ ( ( part_x + slant.across_x * c + slant.across_y * r + 512 ) >> 10 ) + 64 ];
					int32_t sum = first;

					for ( int32_t i = 0; i < 8; i++ )
						sum += taps [ i ] * near [ c + 4 + i ];

					tile.half [ ( r + 7 ) * 8 + c + 4 ] = static_cast < int16_t > ( sum >> by.round_first );

				}

			}

			for ( int32_t r = -4; r < 4; r++ )
				for ( int32_t c = -4; c < 4; c++ ) {

					const int16_t* taps = av1_bent_taps [ ( ( part_y + slant.down_x * c + slant.down_y * r + 512 ) >> 10 ) + 64 ];
					int32_t sum = second;

					for ( int32_t i = 0; i < 8; i++ )
						sum += taps [ i ] * tile.half [ ( r + 4 + i ) * 8 + c + 4 ];

					to [ ( top + r + 4 ) * AV1_SQUARE + left + c + 4 ] = static_cast < int16_t > ( sum >> by.round_second );

				}

		}

}

bool films::av1_move_split ( const av1_decoder& of, const av1_tile& tile, int32_t row, int32_t col ) {

	for ( int32_t y = row; y < tile.row + tile.high; y++ )
		for ( int32_t x = col; x < tile.col + tile.wide; x++ ) {

			const av1_block* from = y < of.head.rows && x < of.head.cols ? av1_block_at ( of, y, x ) : tile.now;

			if ( !from || from->refs [ 0 ] <= 0 )
				return false;

		}

	return true;

}

void films::av1_move_still ( av1_decoder& of, av1_tile& tile, int32_t plane ) {

	const uint8_t modes [ 4 ] = { AV1_MODE_FLAT, AV1_MODE_DOWN, AV1_MODE_ACROSS, AV1_MODE_SMOOTH };
	raw_picture& picture = of.frames [ of.now ].picture;
	int32_t across = plane ? of.sequence.across : 0;
	int32_t down = plane ? of.sequence.down : 0;
	int32_t x = ( tile.col >> across ) * 4;
	int32_t y = ( tile.row >> down ) * 4;
	av1_guess_place at = av1_guess_at ( of, tile, plane, x, y, av1_wide_log [ tile.now->size ] + 2 - across, av1_high_log [ tile.now->size ] + 2 - down );

	at.stride = picture.strides [ plane ];
	at.to = picture.planes [ plane ].data ( ) + y * at.stride + x;
	at.mode = modes [ tile.blend_mode ];
	av1_guess ( of, tile, at );

}

void films::av1_move_block ( av1_decoder& of, av1_tile& tile ) {

	if ( tile.motion == av1_motion::WARPED )
		tile.warp_good = av1_warp_fit ( tile );

	for ( int32_t plane = 0; plane < ( tile.has_color ? 3 : 1 ); plane++ ) {

		int32_t across = plane ? of.sequence.across : 0;
		int32_t down = plane ? of.sequence.down : 0;
		int32_t row = ( tile.row >> down ) << down;
		int32_t col = ( tile.col >> across ) << across;
		av1_region at;

		at.plane = plane;
		at.x = ( tile.col >> across ) * 4;
		at.y = ( tile.row >> down ) * 4;
		at.wide = stock::max ( tile.wide * 4 >> across, 4 );
		at.high = stock::max ( tile.high * 4 >> down, 4 );

		if ( tile.blend_mode >= 0 )
			av1_move_still ( of, tile, plane );

		if ( ( row == tile.row && col == tile.col ) || !av1_move_split ( of, tile, row, col ) ) {

			av1_move_region ( of, tile, at, *tile.now );

			if ( tile.motion == av1_motion::OVERLAP )
				av1_move_overlap ( of, tile, at );

			continue;

		}

		int32_t wide = tile.wide * 4 >> across;
		int32_t high = tile.high * 4 >> down;
		av1_region part = at;

		part.wide = wide;
		part.high = high;

		for ( int32_t y = 0; y * high < at.high; y++ )
			for ( int32_t x = 0; x * wide < at.wide; x++ ) {

				part.x = at.x + x * wide;
				part.y = at.y + y * high;
				av1_move_region ( of, tile, part, *av1_block_at ( of, row + y, col + x ) );

			}

	}

}

void films::av1_move_region ( av1_decoder& of, av1_tile& tile, const av1_region& at, const av1_block& like ) {

	const av1_block& now = *tile.now;
	raw_picture& picture = of.frames [ of.now ].picture;
	int32_t across = at.plane ? of.sequence.across : 0;
	int32_t down = at.plane ? of.sequence.down : 0;
	int64_t stride = picture.strides [ at.plane ];
	bool pair = like.refs [ 1 ] > 0;
	bool global = now.mode == AV1_MODE_GLOBAL || now.mode == AV1_MODE_GLOBAL_GLOBAL;

	for ( int32_t list = 0; list < ( pair ? 2 : 1 ); list++ ) {

		av1_sample by = av1_sample_of ( of, tile, at, like, list, pair );
		const av1_warp* warp = nullptr;

		if ( at.wide >= 8 && at.high >= 8 && !of.head.whole_moves ) {

			const av1_warp& whole = of.kept.warps [ like.refs [ list ] ];
			av1_slant slant;

			if ( tile.motion == av1_motion::WARPED && tile.warp_good )
				warp = &tile.warp;
			else if ( global && whole.kind > av1_warp_kind::SHIFT && !of.scales [ like.refs [ list ] ].scaled && av1_slant_of ( whole, slant ) )
				warp = &whole;

		}

		if ( warp )
			av1_sample_bend ( tile, by, *warp, at, across, down, tile.guesses [ list ] );
		else
			av1_sample_read ( tile, by, tile.guesses [ list ] );

	}

	av1_move_join ( of, tile, at, picture.planes [ at.plane ].data ( ) + at.y * stride + at.x, stride );

}

void films::av1_move_distance ( const av1_decoder& of, const av1_block& now, int32_t ( &weights ) [ 2 ] ) {

	int32_t far [ 2 ] = { };

	for ( int32_t i = 0; i < 2; i++ ) {

		int32_t gap = av1_order_gap ( of, of.head.orders [ now.refs [ i ] ], of.head.order );

		far [ i ] = stock::min ( gap < 0 ? -gap : gap, 31 );

	}

	int32_t order = far [ 1 ] <= far [ 0 ] ? 1 : 0;
	int32_t at = 0;

	if ( far [ 0 ] == 0 || far [ 1 ] == 0 )
		at = 3;

	while ( at < 3 ) {

		int32_t first = far [ 1 ] * av1_distance_weights [ at ] [ order ];
		int32_t second = far [ 0 ] * av1_distance_weights [ at ] [ 1 - order ];

		if ( order ? first > second : first < second )
			break;

		at++;

	}

	weights [ 0 ] = av1_distance_shares [ at ] [ order ];
	weights [ 1 ] = av1_distance_shares [ at ] [ 1 - order ];

}

void films::av1_move_join ( const av1_decoder& of, av1_tile& tile, const av1_region& at, uint16_t* to, int64_t stride ) {

	const av1_block& now = *tile.now;
	int32_t depth = of.sequence.depth;
	int32_t most = ( 1 << depth ) - 1;
	int32_t across = at.plane ? of.sequence.across : 0;
	int32_t down = at.plane ? of.sequence.down : 0;
	bool still = tile.blend_mode >= 0;
	int32_t weights [ 2 ] = { 1, 1 };
	int32_t shift = depth == 12 ? 3 : 5;

	if ( tile.blend == av1_blend::INTRA )
		av1_mask_still ( tile, at.wide, at.high );
	else if ( tile.blend == av1_blend::WEDGE && at.plane == 0 )
		av1_mask_wedge ( tile );
	else if ( tile.blend == av1_blend::APART && at.plane == 0 )
		av1_mask_apart ( tile, at.wide, at.high, depth );
	else if ( tile.blend == av1_blend::DISTANCE ) {

		av1_move_distance ( of, now, weights );
		shift += 3;

	}

	int32_t half = 1 << ( shift - 1 );
	int32_t weight_first = weights [ 0 ];
	int32_t weight_second = weights [ 1 ];

	for ( int32_t y = 0; y < at.high; y++ ) {

		uint16_t* __restrict out = to + y * stride;
		const int16_t* first = tile.guesses [ 0 ] + y * AV1_SQUARE;
		const int16_t* second = tile.guesses [ 1 ] + y * AV1_SQUARE;

		if ( still )
			for ( int32_t x = 0; x < at.wide; x++ ) {

				int32_t mask = tile.blend == av1_blend::INTRA ? tile.mask [ y * AV1_SQUARE + x ] : av1_mask_read ( tile.mask, x, y, across, down );

				out [ x ] = static_cast < uint16_t > ( ( mask * out [ x ] + ( AV1_MASK_WHOLE - mask ) * stock::clamp < int32_t > ( first [ x ], 0, most ) + 32 ) >> 6 );

			}
		else if ( now.refs [ 1 ] <= 0 )
			for ( int32_t x = 0; x < at.wide; x++ )
				out [ x ] = static_cast < uint16_t > ( first [ x ] < 0 ? 0 : first [ x ] > most ? most : first [ x ] );
		else if ( tile.blend == av1_blend::EVEN || tile.blend == av1_blend::DISTANCE )
			for ( int32_t x = 0; x < at.wide; x++ ) {

				int32_t value = ( first [ x ] * weight_first + second [ x ] * weight_second + half ) >> shift;

				out [ x ] = static_cast < uint16_t > ( value < 0 ? 0 : value > most ? most : value );

			}
		else
			for ( int32_t x = 0; x < at.wide; x++ ) {

				int32_t mask = av1_mask_read ( tile.mask, x, y, across, down );
				int32_t value = ( mask * first [ x ] + ( AV1_MASK_WHOLE - mask ) * second [ x ] + half * 32 ) >> ( shift + 5 );

				out [ x ] = static_cast < uint16_t > ( stock::clamp ( value, 0, most ) );

			}

	}

}

void films::av1_move_overlap ( av1_decoder& of, av1_tile& tile, const av1_region& at ) {

	const av1_head& head = of.head;
	int32_t across = at.plane ? of.sequence.across : 0;
	int32_t down = at.plane ? of.sequence.down : 0;
	int32_t size = av1_plane_size [ tile.now->size ] [ across ] [ down ];
	int32_t count = 0;

	for ( int32_t col = tile.col; tile.above && size >= AV1_BLOCK_8X8 && count < stock::min < int32_t > ( 4, av1_wide_log [ tile.now->size ] ) && col < stock::min ( head.cols, tile.col + tile.wide ); ) {

		const av1_block* like = av1_block_at ( of, tile.row - 1, col | 1 );
		int32_t step = like ? stock::clamp < int32_t > ( av1_wide_4 [ like->size ], 2, 16 ) : 2;

		if ( like && like->refs [ 0 ] > 0 ) {

			av1_region part = at;

			part.x = ( col * 4 ) >> across;
			part.wide = stock::min ( at.wide, ( step * 4 ) >> across );
			part.high = stock::min ( at.high >> 1, 32 >> down );
			av1_move_overlap_with ( of, tile, part, *like, true );
			count++;

		}

		col += step;

	}

	count = 0;

	for ( int32_t row = tile.row; tile.left && count < stock::min < int32_t > ( 4, av1_high_log [ tile.now->size ] ) && row < stock::min ( head.rows, tile.row + tile.high ); ) {

		const av1_block* like = av1_block_at ( of, row | 1, tile.col - 1 );
		int32_t step = like ? stock::clamp < int32_t > ( av1_high_4 [ like->size ], 2, 16 ) : 2;

		if ( like && like->refs [ 0 ] > 0 ) {

			av1_region part = at;

			part.y = ( row * 4 ) >> down;
			part.wide = stock::min ( at.wide >> 1, 32 >> across );
			part.high = stock::min ( at.high, ( step * 4 ) >> down );
			av1_move_overlap_with ( of, tile, part, *like, false );
			count++;

		}

		row += step;

	}

}

void films::av1_move_overlap_with ( av1_decoder& of, av1_tile& tile, const av1_region& at, const av1_block& like, bool above ) {

	raw_picture& picture = of.frames [ of.now ].picture;
	int64_t stride = picture.strides [ at.plane ];
	uint16_t* to = picture.planes [ at.plane ].data ( ) + at.y * stride + at.x;
	int32_t length = above ? at.high : at.wide;
	int32_t most = ( 1 << of.sequence.depth ) - 1;
	const uint8_t* fade = length == 2 ? av1_overlap_2 : length == 4 ? av1_overlap_4 : length == 8 ? av1_overlap_8 : length == 16 ? av1_overlap_16 : av1_overlap_32;

	av1_sample_read ( tile, av1_sample_of ( of, tile, at, like, 0, false ), tile.guesses [ 1 ] );

	for ( int32_t y = 0; y < at.high; y++ )
		for ( int32_t x = 0; x < at.wide; x++ ) {

			int32_t mask = fade [ above ? y : x ];
			int32_t value = stock::clamp < int32_t > ( tile.guesses [ 1 ] [ y * AV1_SQUARE + x ], 0, most );
			uint16_t& out = to [ y * stride + x ];

			out = static_cast < uint16_t > ( ( mask * out + ( 64 - mask ) * value + 32 ) >> 6 );

		}

}