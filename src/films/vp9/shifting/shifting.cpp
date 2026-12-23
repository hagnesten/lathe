#include "films/vp9/shifting/shifting.h"
#include "films/vp9/tables/tables.h"
#include "stock/essentials/basics/basics.h"
#include "stock/memory/bytes/bytes.h"

bool films::vp9_scale_set ( const raw_picture& now, const raw_picture& from, vp9_scale& out ) {

	if ( now.depth != from.depth || now.across != from.across || now.down != from.down )
		return false;

	if ( 2 * now.width < from.width || 2 * now.height < from.height || now.width > 16 * from.width || now.height > 16 * from.height )
		return false;

	out.across = ( static_cast < int64_t > ( from.width ) << VP9_SCALE_FIXED ) / now.width;
	out.down = ( static_cast < int64_t > ( from.height ) << VP9_SCALE_FIXED ) / now.height;
	out.step_across = static_cast < int32_t > ( ( 16 * out.across ) >> VP9_SCALE_FIXED );
	out.step_down = static_cast < int32_t > ( ( 16 * out.down ) >> VP9_SCALE_FIXED );

	return true;

}

int32_t films::vp9_shift_mean ( int32_t sum, int32_t count ) {

	return ( sum < 0 ? sum - count / 2 : sum + count / 2 ) / count;

}

films::vp9_move films::vp9_shift_move ( const vp9_decoder& of, const vp9_tile& tile, int32_t plane, int32_t list, int32_t part ) {

	const vp9_move* moves = tile.now->moves [ list ];
	int32_t across = of.kept.across;
	int32_t down = of.kept.down;

	if ( plane == 0 || tile.now->size >= VP9_BLOCK_8X8 || ( !across && !down ) )
		return moves [ part ];

	int32_t other = part + ( across ? 1 : 2 );
	int32_t row = moves [ across && down ? 0 : part ].row + moves [ across && down ? 1 : other & 3 ].row;
	int32_t col = moves [ across && down ? 0 : part ].col + moves [ across && down ? 1 : other & 3 ].col;
	int32_t count = 2;
	vp9_move out;

	if ( across && down ) {

		row += moves [ 2 ].row + moves [ 3 ].row;
		col += moves [ 2 ].col + moves [ 3 ].col;
		count = 4;

	}

	out.row = static_cast < int16_t > ( vp9_shift_mean ( row, count ) );
	out.col = static_cast < int16_t > ( vp9_shift_mean ( col, count ) );

	return out;

}

void films::vp9_shift_row ( const uint16_t* from, uint16_t* to, int32_t count, int32_t first, int32_t step, const int16_t ( &taps ) [ 16 ] [ 8 ], int32_t most ) {

	uint16_t* __restrict out = to;

	if ( step == 16 ) {

		const int16_t* by = taps [ first ];
		const int32_t a = by [ 0 ];
		const int32_t b = by [ 1 ];
		const int32_t c = by [ 2 ];
		const int32_t d = by [ 3 ];
		const int32_t e = by [ 4 ];
		const int32_t f = by [ 5 ];
		const int32_t g = by [ 6 ];
		const int32_t h = by [ 7 ];
		const uint16_t* in = from - VP9_TAPS_BEFORE;

		for ( int32_t i = 0; i < count; i++ ) {

			int32_t sum = in [ i ] * a + in [ i + 1 ] * b + in [ i + 2 ] * c + in [ i + 3 ] * d + in [ i + 4 ] * e + in [ i + 5 ] * f + in [ i + 6 ] * g + in [ i + 7 ] * h;

			sum = ( sum + 64 ) >> 7;
			out [ i ] = static_cast < uint16_t > ( sum < 0 ? 0 : sum > most ? most : sum );

		}

		return;

	}

	for ( int32_t i = 0; i < count; i++ ) {

		int32_t place = first + i * step;
		const int16_t* by = taps [ place & 15 ];
		const uint16_t* in = from + ( place >> 4 ) - VP9_TAPS_BEFORE;
		int32_t sum = 0;

		for ( int32_t t = 0; t < VP9_TAPS; t++ )
			sum += in [ t ] * by [ t ];

		out [ i ] = static_cast < uint16_t > ( stock::clamp ( ( sum + 64 ) >> 7, 0, most ) );

	}

}

void films::vp9_shift_column ( const uint16_t* from, int64_t stride, uint16_t* to, int32_t count, const int16_t* taps, int32_t most ) {

	const uint16_t* in = from - VP9_TAPS_BEFORE * stride;
	uint16_t* __restrict out = to;
	const int32_t a = taps [ 0 ];
	const int32_t b = taps [ 1 ];
	const int32_t c = taps [ 2 ];
	const int32_t d = taps [ 3 ];
	const int32_t e = taps [ 4 ];
	const int32_t f = taps [ 5 ];
	const int32_t g = taps [ 6 ];
	const int32_t h = taps [ 7 ];

	for ( int32_t i = 0; i < count; i++ ) {

		int32_t sum = in [ i ] * a + in [ i + stride ] * b + in [ i + 2 * stride ] * c + in [ i + 3 * stride ] * d + in [ i + 4 * stride ] * e + in [ i + 5 * stride ] * f + in [ i + 6 * stride ] * g + in [ i + 7 * stride ] * h;

		sum = ( sum + 64 ) >> 7;
		out [ i ] = static_cast < uint16_t > ( sum < 0 ? 0 : sum > most ? most : sum );

	}

}

void films::vp9_shift_read ( vp9_tile& tile, const vp9_sample& by, uint16_t* to, int64_t stride ) {

	const int16_t ( &taps ) [ 16 ] [ 8 ] = vp9_taps [ by.filter ];
	const int32_t most = ( 1 << by.depth ) - 1;
	int32_t first_across = static_cast < int32_t > ( by.across & 15 );
	int32_t first_down = static_cast < int32_t > ( by.down & 15 );
	int64_t x = by.across >> 4;
	int64_t y = by.down >> 4;
	int32_t need_across = ( ( first_across + ( by.wide - 1 ) * by.step_across ) >> 4 ) + 1;
	int32_t need_down = ( ( first_down + ( by.high - 1 ) * by.step_down ) >> 4 ) + 1;
	const uint16_t* from = nullptr;
	int64_t pitch = by.stride;

	if ( x < VP9_TAPS_BEFORE || y < VP9_TAPS_BEFORE || x + need_across + VP9_REACH > by.last_across || y + need_down + VP9_REACH > by.last_down ) {

		for ( int32_t r = 0; r < need_down + VP9_TAPS; r++ ) {

			const uint16_t* line = by.plane + stock::clamp < int64_t > ( y + r - VP9_TAPS_BEFORE, 0, by.last_down ) * by.stride;
			uint16_t* out = tile.patch + r * VP9_PATCH;

			for ( int32_t c = 0; c < need_across + VP9_TAPS; c++ )
				out [ c ] = line [ stock::clamp < int64_t > ( x + c - VP9_TAPS_BEFORE, 0, by.last_across ) ];

		}

		from = tile.patch + VP9_TAPS_BEFORE * VP9_PATCH + VP9_TAPS_BEFORE;
		pitch = VP9_PATCH;

	} else
		from = by.plane + y * by.stride + x;

	bool slide = first_across != 0 || by.step_across != 16;
	bool climb = first_down != 0 || by.step_down != 16;

	if ( !climb ) {

		for ( int32_t r = 0; r < by.high; r++ )
			if ( slide )
				vp9_shift_row ( from + r * pitch, to + r * stride, by.wide, first_across, by.step_across, taps, most );
			else
				stock::bytes_copy ( to + r * stride, from + r * pitch, by.wide * 2 );

		return;

	}

	const uint16_t* half = from;
	int64_t half_pitch = pitch;

	if ( slide ) {

		for ( int32_t r = 0; r < need_down + VP9_TAPS - 1; r++ )
			vp9_shift_row ( from + ( r - VP9_TAPS_BEFORE ) * pitch, tile.half + r * VP9_SUPERBLOCK, by.wide, first_across, by.step_across, taps, most );

		half = tile.half + VP9_TAPS_BEFORE * VP9_SUPERBLOCK;
		half_pitch = VP9_SUPERBLOCK;

	}

	for ( int32_t r = 0; r < by.high; r++ ) {

		int32_t place = first_down + r * by.step_down;

		vp9_shift_column ( half + ( place >> 4 ) * half_pitch, half_pitch, to + r * stride, by.wide, taps [ place & 15 ], most );

	}

}

void films::vp9_shift ( vp9_decoder& of, vp9_tile& tile, int32_t plane, int32_t x, int32_t y, int32_t wide, int32_t high, int32_t part ) {

	const vp9_block& block = *tile.now;
	raw_picture& now = of.pictures [ of.now ];
	int32_t across = plane > 0 ? of.kept.across : 0;
	int32_t down = plane > 0 ? of.kept.down : 0;
	int32_t rows = vp9_high_8 [ block.size ];
	int32_t cols = vp9_wide_8 [ block.size ];
	int32_t lists = block.refs [ 1 ] > 0 ? 2 : 1;
	int64_t stride = now.strides [ plane ];
	uint16_t* to = now.planes [ plane ].data ( ) + y * stride + x;

	for ( int32_t list = 0; list < lists; list++ ) {

		const vp9_scale& scale = of.scales [ block.refs [ list ] - 1 ];

		if ( scale.picture < 0 ) {

			tile.problem = "a block builds on a frame of another size or format";
			return;

		}

		const raw_picture& from = of.pictures [ scale.picture ];
		vp9_move move = vp9_shift_move ( of, tile, plane, list, part );
		int32_t room_down = ( 4 + ( ( rows * 8 ) >> down ) ) << 4;
		int32_t room_across = ( 4 + ( ( cols * 8 ) >> across ) ) << 4;
		int64_t row = stock::clamp ( ( 2 * move.row ) >> down, ( -( tile.row * 128 ) >> down ) - room_down, ( ( ( of.rows - rows - tile.row ) * 128 ) >> down ) + room_down - 16 );
		int64_t col = stock::clamp ( ( 2 * move.col ) >> across, ( -( tile.col * 128 ) >> across ) - room_across, ( ( ( of.cols - cols - tile.col ) * 128 ) >> across ) + room_across - 16 );
		vp9_sample by;

		by.plane = from.planes [ plane ].data ( );
		by.stride = from.strides [ plane ];
		by.last_across = ( ( from.width + across ) >> across ) - 1;
		by.last_down = ( ( from.height + down ) >> down ) - 1;
		by.wide = wide;
		by.high = high;
		by.filter = block.filter;
		by.depth = of.kept.depth;
		by.step_across = scale.step_across;
		by.step_down = scale.step_down;

		if ( by.step_across == 16 && by.step_down == 16 && scale.across == 1 << VP9_SCALE_FIXED && scale.down == 1 << VP9_SCALE_FIXED ) {

			by.across = ( static_cast < int64_t > ( x ) << 4 ) + col;
			by.down = ( static_cast < int64_t > ( y ) << 4 ) + row;

		} else {

			int64_t slip_across = ( ( ( 16ll * x << across ) * scale.across ) >> VP9_SCALE_FIXED ) & 15;
			int64_t slip_down = ( ( ( 16ll * y << down ) * scale.down ) >> VP9_SCALE_FIXED ) & 15;

			by.across = ( ( ( x * scale.across ) >> VP9_SCALE_FIXED ) << 4 ) + ( ( col * scale.across ) >> VP9_SCALE_FIXED ) + slip_across;
			by.down = ( ( ( y * scale.down ) >> VP9_SCALE_FIXED ) << 4 ) + ( ( row * scale.down ) >> VP9_SCALE_FIXED ) + slip_down;

		}

		if ( lists == 1 )
			vp9_shift_read ( tile, by, to, stride );
		else
			vp9_shift_read ( tile, by, tile.guess [ list ], VP9_SUPERBLOCK );

	}

	for ( int32_t r = 0; lists == 2 && r < high; r++ ) {

		const uint16_t* a = tile.guess [ 0 ] + r * VP9_SUPERBLOCK;
		const uint16_t* b = tile.guess [ 1 ] + r * VP9_SUPERBLOCK;
		uint16_t* __restrict out = to + r * stride;

		for ( int32_t c = 0; c < wide; c++ )
			out [ c ] = static_cast < uint16_t > ( ( a [ c ] + b [ c ] + 1 ) >> 1 );

	}

}