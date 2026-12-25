#include "films/avc/drawing/drawing.h"
#include "films/avc/beside/beside.h"
#include "films/avc/keeping/keeping.h"
#include "films/avc/levels/levels.h"
#include "films/avc/moving/moving.h"
#include "films/avc/turning/turning.h"
#include "stock/essentials/basics/basics.h"
#include "stock/memory/bytes/bytes.h"

void films::avc_walk_set ( const avc_decoder& of, avc_walk& in, int32_t x, int32_t y ) {

	in.x = x;
	in.y = y;
	in.at = of.first + y * of.now.across + x;
	in.square = &of.squares [ in.at ];
	in.slice = in.square->slice;
	in.field = in.slice >= 0 ? in.square->field : of.parts != AVC_BOTH;
	in.rules = in.slice >= 0 ? of.slices [ in.slice ] : nullptr;

	if ( in.slice >= 0 )
		avc_beside_find ( of, in );

}

films::avc_page films::avc_page_at ( avc_decoder& of, const avc_walk& in, int32_t plane ) {

	avc_page made;
	int32_t stride = of.strides [ plane ];
	int32_t row = 0;

	made.wide = plane == 0 ? 16 : of.chroma_wide;
	made.high = plane == 0 ? 16 : of.chroma_high;
	made.most = ( 1 << ( plane == 0 ? of.now.depth : of.now.chroma_depth ) ) - 1;
	made.stride = stride;

	if ( of.parts != AVC_BOTH ) {

		row = in.y * made.high * 2 + ( of.parts == AVC_BOTTOM ? 1 : 0 );
		made.stride = stride * 2;

	} else if ( of.mixed && in.field ) {

		row = ( in.y & ~1 ) * made.high + ( in.y & 1 );
		made.stride = stride * 2;

	} else
		row = in.y * made.high;

	made.at = of.pictures [ of.current ].planes [ plane ].data ( ) + static_cast < int64_t > ( row ) * stride + in.x * made.wide;

	return made;

}

films::avc_sheet films::avc_sheet_at ( const avc_decoder& of, const avc_source& source, int32_t plane ) {

	avc_sheet made;
	int32_t stride = of.strides [ plane ];

	made.at = of.pictures [ source.picture ].planes [ plane ].data ( );
	made.stride = stride;
	made.wide = stride;
	made.high = of.now.down * ( plane == 0 ? 16 : of.chroma_high );

	if ( source.parts != AVC_BOTH ) {

		made.at += source.parts == AVC_BOTTOM ? stride : 0;
		made.stride = stride * 2;
		made.high >>= 1;

	}

	return made;

}

void films::avc_square_draw ( avc_decoder& of, int32_t x, int32_t y ) {

	avc_walk in;

	avc_walk_set ( of, in, x, y );

	int32_t planes = of.now.chroma == 0 ? 1 : 3;

	if ( in.slice < 0 || in.square->kind == avc_kind::PLAIN ) {

		for ( int32_t plane = 0; plane < planes; plane++ ) {

			if ( in.slice < 0 )
				avc_square_mend ( of, in, plane );
			else
				avc_plain_draw ( of, in, plane );

		}

		return;

	}

	if ( !in.square->inside ( ) )
		avc_moves_draw ( of, in );

	for ( int32_t plane = 0; plane < planes; plane++ ) {

		if ( plane == 0 || of.now.chroma == 3 )
			avc_luma_draw ( of, in, plane );
		else
			avc_colors_draw ( of, in, plane );

	}

}

void films::avc_square_mend ( avc_decoder& of, const avc_walk& in, int32_t plane ) {

	avc_page page = avc_page_at ( of, in, plane );
	int32_t from = avc_latest ( of );

	if ( from < 0 ) {

		avc_guess_flat ( page.at, page.stride, page.wide, page.high, ( page.most + 1 ) >> 1 );
		return;

	}

	int64_t place = page.at - of.pictures [ of.current ].planes [ plane ].data ( );
	const uint16_t* source = of.pictures [ from ].planes [ plane ].data ( ) + place;

	for ( int32_t y = 0; y < page.high; y++ )
		stock::bytes_copy ( page.at + y * page.stride, source + y * page.stride, page.wide * 2 );

}

int32_t* films::avc_values_at ( avc_decoder& of, const avc_walk& in, int32_t plane ) {

	if ( in.square->values < 0 )
		return nullptr;

	int32_t from = plane == 0 ? 0 : AVC_LUMA_VALUES + ( plane - 1 ) * of.chroma_wide * of.chroma_high;

	return of.values.data ( ) + in.square->values + from;

}

void films::avc_plain_draw ( avc_decoder& of, const avc_walk& in, int32_t plane ) {

	avc_page page = avc_page_at ( of, in, plane );
	const int32_t* values = avc_values_at ( of, in, plane );

	for ( int32_t y = 0; y < page.high; y++ )
		for ( int32_t x = 0; x < page.wide; x++ )
			page.at [ y * page.stride + x ] = static_cast < uint16_t > ( values [ y * page.wide + x ] );

}

int32_t films::avc_plane_quant ( const avc_decoder& of, const avc_square& square, int32_t plane ) {

	return plane == 0 ? square.quant + 6 * ( of.now.depth - 8 ) : square.chroma_quants [ plane - 1 ] + 6 * ( of.now.chroma_depth - 8 );

}

bool films::avc_values_any ( const int32_t* values, int32_t count ) {

	int32_t any = 0;

	for ( int32_t i = 0; i < count; i++ )
		any |= values [ i ];

	return any != 0;

}

void films::avc_block_add ( const avc_page& page, int32_t x, int32_t y, int32_t* values, int32_t side ) {

	avc_values_add ( page.at + y * page.stride + x, page.stride, values, side, page.most );

}

void films::avc_block_chain ( const avc_page& page, int32_t x, int32_t y, const int32_t* values, bool down ) {

	uint16_t* to = page.at + y * page.stride + x;

	for ( int32_t row = 0; row < 4; row++ )
		for ( int32_t column = 0; column < 4; column++ )
			to [ row * page.stride + column ] = static_cast < uint16_t > ( stock::clamp ( ( down ? to [ ( row - 1 ) * page.stride + column ] : to [ row * page.stride + column - 1 ] ) + values [ row * 4 + column ], 0, page.most ) );

}

void films::avc_values_run ( int32_t* values, int32_t side, bool down ) {

	for ( int32_t y = down ? 1 : 0; y < side; y++ )
		for ( int32_t x = down ? 0 : 1; x < side; x++ )
			values [ y * side + x ] = stock::clamp ( values [ y * side + x ] + values [ down ? ( y - 1 ) * side + x : y * side + x - 1 ], -AVC_VALUE_MOST, AVC_VALUE_MOST );

}

bool films::avc_spot_open ( const avc_decoder& of, const avc_walk& in, int32_t x, int32_t y ) {

	avc_spot spot = avc_beside ( of, in, x, y, 16, 16 );

	return spot.square >= 0 && ( !of.look.inside_only || of.squares [ spot.square ].inside ( ) );

}

bool films::avc_left_open ( const avc_decoder& of, const avc_walk& in, int32_t from, int32_t to ) {

	if ( !of.mixed )
		return avc_spot_open ( of, in, -1, from );

	for ( int32_t y = from; y < to; y += 4 )
		if ( !avc_spot_open ( of, in, -1, y ) || !avc_spot_open ( of, in, -1, y + 1 ) )
			return false;

	return true;

}

films::avc_sides films::avc_block_open ( const avc_decoder& of, const avc_walk& in, int32_t x, int32_t y, int32_t side ) {

	avc_sides made;
	bool later = y > 0 && ( x + side >= 16 || avc_block_at ( ( x + side ) >> 2, ( y - 1 ) >> 2 ) > avc_block_at ( x >> 2, y >> 2 ) );

	made.left = x > 0 || avc_left_open ( of, in, y, y + side );
	made.above = y > 0 || avc_spot_open ( of, in, x, -1 );
	made.corner = ( x > 0 && y > 0 ) || avc_spot_open ( of, in, x - 1, y - 1 );
	made.right = !later && ( y > 0 || avc_spot_open ( of, in, x + side, -1 ) );

	return made;

}

bool films::avc_mode_open ( int32_t mode, const avc_sides& open ) {

	if ( mode == 2 )
		return true;

	if ( mode == 1 || mode == 8 )
		return open.left;

	return open.above && ( mode == 0 || mode == 3 || mode == 7 || ( open.left && open.corner ) );

}

bool films::avc_modes_open ( const avc_decoder& of, const avc_walk& in ) {

	const avc_square& square = *in.square;
	avc_sides whole;

	whole.left = avc_left_open ( of, in, 0, 16 );
	whole.above = avc_spot_open ( of, in, 0, -1 );
	whole.corner = avc_spot_open ( of, in, -1, -1 );

	bool sloped = whole.left && whole.above && whole.corner;

	if ( square.kind == avc_kind::INSIDE_16 && !( square.whole_mode == 3 ? sloped : avc_mode_open ( square.whole_mode, whole ) ) )
		return false;

	if ( square.chroma_mode == 1 && !whole.left )
		return false;

	if ( square.chroma_mode == 2 && !whole.above )
		return false;

	if ( square.chroma_mode == 3 && !sloped )
		return false;

	if ( square.kind == avc_kind::INSIDE_16 )
		return true;

	int32_t step = square.wide ? 4 : 1;

	for ( int32_t i = 0; i < 16; i += step ) {

		int32_t x = avc_block_x ( i );
		int32_t y = avc_block_y ( i );

		if ( !avc_mode_open ( square.modes [ y * 4 + x ], avc_block_open ( of, in, x * 4, y * 4, square.wide ? 8 : 4 ) ) )
			return false;

	}

	return true;

}

void films::avc_whole_guess ( const avc_decoder& of, const avc_walk& in, const avc_page& page, int32_t mode ) {

	bool left = avc_left_open ( of, in, 0, 16 );
	bool above = avc_spot_open ( of, in, 0, -1 );

	if ( mode == 0 && above )
		avc_guess_copied ( page.at, page.stride, 16, 16, true );
	else if ( mode == 1 && left )
		avc_guess_copied ( page.at, page.stride, 16, 16, false );
	else if ( mode == 3 && left && above && avc_spot_open ( of, in, -1, -1 ) )
		avc_guess_sloped ( page.at, page.stride, 16, 16, page.most );
	else {

		int32_t total = ( left ? avc_sum_left ( page.at, page.stride, 16 ) : 0 ) + ( above ? avc_sum_above ( page.at, page.stride, 16 ) : 0 );
		int32_t value = left && above ? ( total + 16 ) >> 5 : left || above ? ( total + 8 ) >> 4 : ( page.most + 1 ) >> 1;

		avc_guess_flat ( page.at, page.stride, 16, 16, value );

	}

}

void films::avc_luma_draw ( avc_decoder& of, const avc_walk& in, int32_t plane ) {

	const avc_square& square = *in.square;
	avc_page page = avc_page_at ( of, in, plane );
	int32_t* values = avc_values_at ( of, in, plane );

	if ( square.wide ) {

		avc_luma_wide ( of, in, plane, page, values );
		return;

	}

	if ( square.kind == avc_kind::INSIDE_16 ) {

		avc_whole_guess ( of, in, page, square.whole_mode );

		if ( values && !square.untouched ) {

			int32_t quant = avc_plane_quant ( of, square, plane );

			avc_middles_luma ( values, of.turns.small [ plane ] [ quant % 6 ] [ 0 ], quant );

		}

	}

	avc_luma_blocks ( of, in, plane, page, values );

}

void films::avc_luma_blocks ( avc_decoder& of, const avc_walk& in, int32_t plane, const avc_page& page, int32_t* values ) {

	const avc_square& square = *in.square;
	int32_t quant = avc_plane_quant ( of, square, plane );
	const int32_t* scales = of.turns.small [ ( square.inside ( ) ? 0 : 3 ) + plane ] [ quant % 6 ];
	bool whole = square.kind == avc_kind::INSIDE_16;

	for ( int32_t i = 0; i < 16; i++ ) {

		int32_t x = avc_block_x ( i ) * 4;
		int32_t y = avc_block_y ( i ) * 4;
		int32_t mode = whole ? square.whole_mode : 2;

		if ( square.kind == avc_kind::INSIDE_4 ) {

			avc_edges edges;
			avc_sides open = avc_block_open ( of, in, x, y, 4 );
			uint16_t* to = page.at + y * page.stride + x;

			mode = square.modes [ y + ( x >> 2 ) ];
			avc_edges_take ( edges, to, page.stride, 4, open );
			avc_guess_block ( to, page.stride, 4, mode, edges, open, ( page.most + 1 ) >> 1 );

		}

		if ( !values )
			continue;

		int32_t* part = values + i * 16;

		if ( !avc_values_any ( part, 16 ) && !( square.untouched && square.inside ( ) && mode < 2 ) )
			continue;

		if ( square.untouched ) {

			bool open = mode == 0 ? in.y > 0 || y > 0 : in.x > 0 || x > 0;

			if ( square.inside ( ) && mode < 2 && open )
				avc_block_chain ( page, x, y, part, mode == 0 );
			else
				avc_block_add ( page, x, y, part, 4 );

			continue;

		}

		avc_scale_small ( part, scales, quant, whole ? 1 : 0 );
		avc_turn_small ( part );
		avc_block_add ( page, x, y, part, 4 );

	}

}

void films::avc_luma_wide ( avc_decoder& of, const avc_walk& in, int32_t plane, const avc_page& page, int32_t* values ) {

	const avc_square& square = *in.square;
	int32_t quant = avc_plane_quant ( of, square, plane );
	const int32_t* scales = of.turns.wide [ plane * 2 + ( square.inside ( ) ? 0 : 1 ) ] [ quant % 6 ];

	for ( int32_t i = 0; i < 4; i++ ) {

		int32_t x = ( i & 1 ) * 8;
		int32_t y = ( i >> 1 ) * 8;
		int32_t mode = 2;

		if ( square.inside ( ) ) {

			avc_edges edges;
			avc_sides open = avc_block_open ( of, in, x, y, 8 );
			uint16_t* to = page.at + y * page.stride + x;

			mode = square.modes [ y + ( x >> 2 ) ];
			avc_edges_take ( edges, to, page.stride, 8, open );
			avc_edges_soften ( edges, open );
			avc_guess_block ( to, page.stride, 8, mode, edges, open, ( page.most + 1 ) >> 1 );

		}

		if ( !values || !avc_values_any ( values + i * 64, 64 ) )
			continue;

		int32_t* part = values + i * 64;

		if ( square.untouched ) {

			if ( square.inside ( ) && mode < 2 )
				avc_values_run ( part, 8, mode == 0 );

		} else {

			avc_scale_wide ( part, scales, quant );
			avc_turn_wide ( part );

		}

		avc_block_add ( page, x, y, part, 8 );

	}

}

void films::avc_colors_guess ( const avc_decoder& of, const avc_walk& in, const avc_page& page ) {

	int32_t mode = in.square->chroma_mode;
	bool left = avc_left_open ( of, in, 0, 16 );
	bool above = avc_spot_open ( of, in, 0, -1 );

	if ( mode == 1 && left ) {

		avc_guess_copied ( page.at, page.stride, page.wide, page.high, false );
		return;

	}

	if ( mode == 2 && above ) {

		avc_guess_copied ( page.at, page.stride, page.wide, page.high, true );
		return;

	}

	if ( mode == 3 && left && above && avc_spot_open ( of, in, -1, -1 ) ) {

		avc_guess_sloped ( page.at, page.stride, page.wide, page.high, page.most );
		return;

	}

	int32_t rows = page.high >> 2;

	for ( int32_t row = 0; row < rows; row++ ) {

		bool beside = avc_left_open ( of, in, row * 16 / rows, ( row + 1 ) * 16 / rows );

		for ( int32_t column = 0; column < 2; column++ ) {

			uint16_t* to = page.at + row * 4 * page.stride + column * 4;
			bool both = ( column == 0 && row == 0 ) || ( column > 0 && row > 0 );
			bool use_left = beside && ( both || column == 0 || !above );
			bool use_above = above && ( both || column > 0 || !beside );
			int32_t total = 0;

			if ( use_left )
				total += avc_sum_left ( page.at + row * 4 * page.stride, page.stride, 4 );

			if ( use_above )
				total += avc_sum_above ( page.at + column * 4, page.stride, 4 );

			avc_guess_flat ( to, page.stride, 4, 4, use_left && use_above ? ( total + 4 ) >> 3 : use_left || use_above ? ( total + 2 ) >> 2 : ( page.most + 1 ) >> 1 );

		}

	}

}

void films::avc_colors_draw ( avc_decoder& of, const avc_walk& in, int32_t plane ) {

	const avc_square& square = *in.square;
	avc_page page = avc_page_at ( of, in, plane );
	int32_t* values = avc_values_at ( of, in, plane );
	int32_t mode = square.chroma_mode;

	if ( square.inside ( ) )
		avc_colors_guess ( of, in, page );

	if ( !values || ( square.pattern >> 4 ) == 0 )
		return;

	int32_t quant = avc_plane_quant ( of, square, plane );
	int32_t list = ( square.inside ( ) ? 0 : 3 ) + plane;
	int32_t count = page.high >> 1;

	if ( !square.untouched ) {

		if ( count == 4 )
			avc_middles_small ( values, of.turns.small [ list ] [ quant % 6 ] [ 0 ], quant );
		else
			avc_middles_tall ( values, of.turns.small [ list ] [ ( quant + 3 ) % 6 ] [ 0 ], quant + 3 );

	}

	bool chained = square.untouched && square.inside ( ) && ( ( mode == 1 && in.x > 0 ) || ( mode == 2 && in.y > 0 ) );

	for ( int32_t i = 0; i < count; i++ ) {

		int32_t* part = values + i * 16;
		int32_t x = ( i & 1 ) * 4;
		int32_t y = ( i >> 1 ) * 4;

		if ( chained ) {

			avc_block_chain ( page, x, y, part, mode == 2 );
			continue;

		}

		if ( !avc_values_any ( part, 16 ) )
			continue;

		if ( !square.untouched ) {

			avc_scale_small ( part, of.turns.small [ list ] [ quant % 6 ], quant, 1 );
			avc_turn_small ( part );

		}

		avc_block_add ( page, x, y, part, 4 );

	}

}

bool films::avc_moves_same ( const avc_square& square, int32_t x, int32_t y, int32_t side ) {

	for ( int32_t list = 0; list < 2; list++ ) {

		int32_t first = ( y >> 2 ) * 4 + ( x >> 2 );

		for ( int32_t i = 0; i < 4; i++ )
			if ( side == 16 && square.refs [ list ] [ i ] != square.refs [ list ] [ 0 ] )
				return false;

		if ( square.refs [ list ] [ ( y >> 3 ) * 2 + ( x >> 3 ) ] < 0 )
			continue;

		for ( int32_t row = 0; row < side >> 2; row++ )
			for ( int32_t column = 0; column < side >> 2; column++ )
				if ( square.moves [ list ] [ first + row * 4 + column ] != square.moves [ list ] [ first ] )
					return false;

	}

	return true;

}

void films::avc_moves_draw ( avc_decoder& of, const avc_walk& in ) {

	const avc_square& square = *in.square;

	if ( avc_moves_same ( square, 0, 0, 16 ) ) {

		avc_part_draw ( of, in, 0, 0, 16 );
		return;

	}

	for ( int32_t part = 0; part < 4; part++ ) {

		int32_t x = ( part & 1 ) * 8;
		int32_t y = ( part >> 1 ) * 8;

		if ( avc_moves_same ( square, x, y, 8 ) ) {

			avc_part_draw ( of, in, x, y, 8 );
			continue;

		}

		for ( int32_t i = 0; i < 4; i++ )
			avc_part_draw ( of, in, x + ( i & 1 ) * 4, y + ( i >> 1 ) * 4, 4 );

	}

}

films::avc_blend films::avc_part_blend ( const avc_decoder& of, const avc_walk& in, const int32_t* refs, int32_t plane ) {

	const avc_head& head = in.rules->head;
	avc_blend made;
	int32_t shift = of.mixed && in.field ? 1 : 0;

	if ( head.weighted ) {

		made.weighted = true;
		made.bits = head.weight_bits [ plane > 0 ? 1 : 0 ];

		for ( int32_t list = 0; list < 2; list++ ) {

			if ( refs [ list ] < 0 )
				continue;

			const avc_weight& one = head.weights [ list ] [ refs [ list ] >> shift ] [ plane ];

			made.weights [ list ] = one.weight;
			made.offsets [ list ] = one.offset * ( 1 << ( ( plane == 0 ? of.now.depth : of.now.chroma_depth ) - 8 ) );

		}

		return made;

	}

	if ( head.kind != avc_slice_kind::B || of.look.weighted_both != 2 || refs [ 0 ] < 0 || refs [ 1 ] < 0 )
		return made;

	avc_source before = avc_ref_source ( of, in, 0, refs [ 0 ] );
	avc_source after = avc_ref_source ( of, in, 1, refs [ 1 ] );
	const avc_picture& first = of.pictures [ before.picture ];
	const avc_picture& second = of.pictures [ after.picture ];
	int32_t from = first.order ( before.parts );
	int32_t to = second.order ( after.parts );

	if ( from == to || ( first.far & before.parts ) != 0 || ( second.far & after.parts ) != 0 )
		return made;

	int32_t share = avc_order_between ( avc_order_near ( of, in ), from, to ) >> 2;

	if ( share < -64 || share > 128 || share == 32 )
		return made;

	made.weighted = true;
	made.bits = 5;
	made.weights [ 0 ] = 64 - share;
	made.weights [ 1 ] = share;

	return made;

}

void films::avc_part_take ( const avc_decoder& of, const avc_walk& in, const avc_source& source, const avc_move& move, int32_t plane, int32_t x, int32_t y, int32_t side, uint16_t* out ) {

	avc_sheet sheet = avc_sheet_at ( of, source, plane );
	int32_t row = of.mixed && in.field ? in.y >> 1 : in.y;
	int32_t most = ( 1 << ( plane == 0 ? of.now.depth : of.now.chroma_depth ) ) - 1;

	if ( plane == 0 || of.now.chroma == 3 ) {

		avc_shift_luma ( sheet, ( in.x * 16 + x ) * 4 + move.x, ( row * 16 + y ) * 4 + move.y, side, side, most, out );
		return;

	}

	bool tall = of.chroma_high == 16;
	int32_t down = move.y;

	if ( !tall && source.parts != AVC_BOTH ) {

		int32_t own = of.parts != AVC_BOTH ? of.parts : in.y & 1 ? AVC_BOTTOM : AVC_TOP;

		if ( own != source.parts )
			down += own == AVC_TOP ? -2 : 2;

	}

	int32_t to_x = ( in.x * 16 + x ) * 4 + move.x;
	int32_t to_y = ( row * of.chroma_high + ( tall ? y : y >> 1 ) ) * ( tall ? 4 : 8 ) + down;

	avc_shift_chroma ( sheet, to_x >> 3, tall ? to_y >> 2 : to_y >> 3, to_x & 7, tall ? ( to_y & 3 ) * 2 : to_y & 7, side >> 1, tall ? side : side >> 1, out );

}

void films::avc_part_draw ( avc_decoder& of, const avc_walk& in, int32_t x, int32_t y, int32_t side ) {

	const avc_square& square = *in.square;
	int32_t part = ( y >> 3 ) * 2 + ( x >> 3 );
	int32_t block = y + ( x >> 2 );
	int32_t refs [ 2 ] = { square.refs [ 0 ] [ part ], square.refs [ 1 ] [ part ] };
	uint16_t rooms [ 2 ] [ 256 ];

	for ( int32_t plane = 0; plane < ( of.now.chroma == 0 ? 1 : 3 ); plane++ ) {

		avc_page page = avc_page_at ( of, in, plane );
		avc_blend blend = avc_part_blend ( of, in, refs, plane );
		int32_t across = page.wide == 16 ? 1 : 2;
		int32_t down = page.high == 16 ? 1 : 2;
		uint16_t* to = page.at + y / down * page.stride + x / across;

		for ( int32_t list = 0; list < 2; list++ )
			if ( refs [ list ] >= 0 )
				avc_part_take ( of, in, avc_ref_source ( of, in, list, refs [ list ] ), square.moves [ list ] [ block ], plane, x, y, side, rooms [ list ] );

		if ( refs [ 0 ] >= 0 && refs [ 1 ] >= 0 )
			avc_blend_two ( to, page.stride, rooms [ 0 ], rooms [ 1 ], side / across, side / down, blend, page.most );
		else if ( refs [ 0 ] >= 0 || refs [ 1 ] >= 0 )
			avc_blend_one ( to, page.stride, rooms [ refs [ 0 ] >= 0 ? 0 : 1 ], side / across, side / down, blend, refs [ 0 ] >= 0 ? 0 : 1, page.most );

	}

}