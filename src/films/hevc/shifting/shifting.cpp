#include "films/hevc/shifting/shifting.h"
#include "films/hevc/beside/beside.h"
#include "films/hevc/tables/taps/taps.h"
#include "stock/essentials/basics/basics.h"

void films::hevc_move_pass ( const uint16_t* from, int32_t stride, int32_t step, const int8_t* taps, int32_t count, int32_t shift, int32_t wide, int32_t high, int16_t* out ) {

	const uint16_t* first = from - ( count / 2 - 1 ) * step;

	for ( int32_t y = 0; y < high; y++ ) {

		const uint16_t* row = first + static_cast < int64_t > ( y ) * stride;
		int32_t sums [ HEVC_SHIFT_SIDE ] = { };

		for ( int32_t i = 0; i < count; i++ ) {

			int32_t tap = taps [ i ];
			const uint16_t* at = row + i * step;

			for ( int32_t x = 0; x < wide; x++ )
				sums [ x ] += tap * at [ x ];

		}

		for ( int32_t x = 0; x < wide; x++ )
			out [ y * HEVC_SHIFT_SIDE + x ] = static_cast < int16_t > ( sums [ x ] >> shift );

	}

}

void films::hevc_move_second ( const int16_t* from, const int8_t* taps, int32_t count, int32_t wide, int32_t high, int16_t* out ) {

	for ( int32_t y = 0; y < high; y++ ) {

		int32_t sums [ HEVC_SHIFT_SIDE ] = { };

		for ( int32_t i = 0; i < count; i++ ) {

			int32_t tap = taps [ i ];
			const int16_t* at = from + ( y + i ) * HEVC_SHIFT_SIDE;

			for ( int32_t x = 0; x < wide; x++ )
				sums [ x ] += tap * at [ x ];

		}

		for ( int32_t x = 0; x < wide; x++ )
			out [ y * HEVC_SHIFT_SIDE + x ] = static_cast < int16_t > ( sums [ x ] >> 6 );

	}

}

void films::hevc_move_take ( const hevc_view& from, int32_t x, int32_t y, const hevc_move& part, int32_t wide, int32_t high, int32_t depth, bool luma, int16_t* out ) {

	int32_t count = luma ? 8 : 4;
	int32_t before = count / 2 - 1;
	int32_t shift = depth - 8;
	uint16_t room [ HEVC_SHIFT_ROOM * HEVC_SHIFT_ROOM ];
	const uint16_t* at = from.samples + static_cast < int64_t > ( y ) * from.stride + x;
	int32_t stride = from.stride;

	if ( x < before || y < before || x + wide + count / 2 > from.width || y + high + count / 2 > from.height ) {

		for ( int32_t down = 0; down < high + count - 1; down++ ) {

			const uint16_t* row = from.samples + static_cast < int64_t > ( stock::clamp ( y + down - before, 0, from.height - 1 ) ) * from.stride;

			for ( int32_t across = 0; across < wide + count - 1; across++ )
				room [ down * HEVC_SHIFT_ROOM + across ] = row [ stock::clamp ( x + across - before, 0, from.width - 1 ) ];

		}

		at = room + before * HEVC_SHIFT_ROOM + before;
		stride = HEVC_SHIFT_ROOM;

	}

	const int8_t* across = luma ? hevc_taps_luma [ part.x ] : hevc_taps_chroma [ part.x ];
	const int8_t* down = luma ? hevc_taps_luma [ part.y ] : hevc_taps_chroma [ part.y ];

	if ( part.x == 0 && part.y == 0 ) {

		for ( int32_t i = 0; i < high; i++ )
			for ( int32_t k = 0; k < wide; k++ )
				out [ i * HEVC_SHIFT_SIDE + k ] = static_cast < int16_t > ( at [ static_cast < int64_t > ( i ) * stride + k ] << ( 14 - depth ) );

	} else if ( part.y == 0 )
		hevc_move_pass ( at, stride, 1, across, count, shift, wide, high, out );
	else if ( part.x == 0 )
		hevc_move_pass ( at, stride, stride, down, count, shift, wide, high, out );
	else {

		int16_t made [ HEVC_SHIFT_SIDE * HEVC_SHIFT_ROOM ];

		hevc_move_pass ( at - static_cast < int64_t > ( before ) * stride, stride, 1, across, count, shift, wide, high + count - 1, made );
		hevc_move_second ( made, down, count, wide, high, out );

	}

}

void films::hevc_move_lone ( const int16_t* from, const hevc_weight& weight, int32_t bits, int32_t depth, int32_t wide, int32_t high, uint16_t* out, int32_t stride ) {

	int32_t most = ( 1 << depth ) - 1;
	int32_t shift = bits + 14 - depth;
	int32_t half = 1 << ( shift - 1 );

	for ( int32_t y = 0; y < high; y++ ) {

		const int16_t* row = from + y * HEVC_SHIFT_SIDE;
		uint16_t* to = out + static_cast < int64_t > ( y ) * stride;

		for ( int32_t x = 0; x < wide; x++ )
			to [ x ] = static_cast < uint16_t > ( stock::clamp ( ( ( row [ x ] * weight.weight + half ) >> shift ) + weight.offset, 0, most ) );

	}

}

void films::hevc_move_pair ( const int16_t* one, const int16_t* other, int32_t depth, int32_t wide, int32_t high, uint16_t* out, int32_t stride ) {

	int32_t most = ( 1 << depth ) - 1;
	int32_t shift = 15 - depth;
	int32_t half = 1 << ( shift - 1 );

	for ( int32_t y = 0; y < high; y++ ) {

		const int16_t* first = one + y * HEVC_SHIFT_SIDE;
		const int16_t* second = other + y * HEVC_SHIFT_SIDE;
		uint16_t* to = out + static_cast < int64_t > ( y ) * stride;

		for ( int32_t x = 0; x < wide; x++ )
			to [ x ] = static_cast < uint16_t > ( stock::clamp ( ( first [ x ] + second [ x ] + half ) >> shift, 0, most ) );

	}

}

void films::hevc_move_mixed ( const int16_t* one, const int16_t* other, const hevc_weight& first, const hevc_weight& second, int32_t bits, int32_t depth, int32_t wide, int32_t high, uint16_t* out, int32_t stride ) {

	int32_t most = ( 1 << depth ) - 1;
	int32_t shift = bits + 14 - depth;
	int32_t extra = ( first.offset + second.offset + 1 ) * ( 1 << shift );

	for ( int32_t y = 0; y < high; y++ ) {

		const int16_t* a = one + y * HEVC_SHIFT_SIDE;
		const int16_t* b = other + y * HEVC_SHIFT_SIDE;
		uint16_t* to = out + static_cast < int64_t > ( y ) * stride;

		for ( int32_t x = 0; x < wide; x++ )
			to [ x ] = static_cast < uint16_t > ( stock::clamp ( ( a [ x ] * first.weight + b [ x ] * second.weight + extra ) >> ( shift + 1 ), 0, most ) );

	}

}

void films::hevc_move_draw ( hevc_decoder& of, const hevc_task& task ) {

	const hevc_motion& motion = of.pictures [ of.current ].motions [ ( task.y >> 2 ) * of.across + ( task.x >> 2 ) ];
	const hevc_slice& slice = *of.slices [ of.trees [ hevc_tree_at ( of, task.x, task.y ) ].slice ];
	int32_t depth = of.now.depth;
	int16_t made [ 2 ] [ HEVC_SHIFT_BLOCK ];

	for ( int32_t plane = 0; plane < ( of.now.chroma == 0 ? 1 : 3 ); plane++ ) {

		int32_t across = plane == 0 ? 0 : of.shift_across;
		int32_t down = plane == 0 ? 0 : of.shift_down;
		int32_t wide = task.mode >> across;
		int32_t high = task.marks >> down;
		int32_t bits = slice.head.weight_bits [ plane == 0 ? 0 : 1 ];
		int32_t stride = of.strides [ plane ];
		uint16_t* out = of.pictures [ of.current ].planes [ plane ].data ( ) + static_cast < int64_t > ( task.y >> down ) * stride + ( task.x >> across );
		const hevc_weight* weights [ 2 ] = { };
		int32_t count = 0;

		for ( int32_t list = 0; list < 2; list++ ) {

			int32_t ref = motion.refs [ list ];

			if ( ref < 0 )
				continue;

			hevc_view from = { of.pictures [ slice.pictures [ list ] [ ref ] ].planes [ plane ].data ( ), stride, of.now.width >> across, of.now.height >> down };
			const hevc_move& move = motion.moves [ list ];
			hevc_move part = {

				static_cast < int16_t > ( plane == 0 ? move.x & 3 : ( move.x & ( ( 4 << across ) - 1 ) ) << ( 1 - across ) ),
				static_cast < int16_t > ( plane == 0 ? move.y & 3 : ( move.y & ( ( 4 << down ) - 1 ) ) << ( 1 - down ) )

			};

			weights [ count ] = &slice.head.weights [ list ] [ ref ] [ plane ];
			hevc_move_take ( from, ( task.x >> across ) + ( move.x >> ( 2 + across ) ), ( task.y >> down ) + ( move.y >> ( 2 + down ) ), part, wide, high, depth, plane == 0, made [ count++ ] );

		}

		if ( count == 2 && slice.head.weighted )
			hevc_move_mixed ( made [ 0 ], made [ 1 ], *weights [ 0 ], *weights [ 1 ], bits, depth, wide, high, out, stride );
		else if ( count == 2 )
			hevc_move_pair ( made [ 0 ], made [ 1 ], depth, wide, high, out, stride );
		else if ( count == 1 && slice.head.weighted )
			hevc_move_lone ( made [ 0 ], *weights [ 0 ], bits, depth, wide, high, out, stride );
		else if ( count == 1 )
			hevc_move_lone ( made [ 0 ], hevc_weight { 1, 0 }, 0, depth, wide, high, out, stride );

	}

}