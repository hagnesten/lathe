#include "films/hevc/turning/turning.h"
#include "stock/essentials/basics/basics.h"
#include "stock/memory/bytes/bytes.h"

constexpr films::hevc_waves films::hevc_waves_all = hevc_waves_make ( );

void films::hevc_wave_make ( const int32_t* from, int32_t step, int32_t size, int32_t count, int32_t* out ) {

	int32_t side = 1 << size;

	out [ 0 ] = 64 * from [ 0 ];

	for ( int32_t half = 1; half < side; half *= 2 ) {

		int32_t apart = side / ( half * 2 );
		int32_t odd [ HEVC_SIDE_MOST / 2 ] = { };

		for ( int32_t at = apart; at < count; at += apart * 2 ) {

			int32_t value = from [ at * step ];
			const int8_t* row = hevc_waves_all.rows [ at * ( HEVC_SIDE_MOST >> size ) ];

			if ( value == 0 )
				continue;

			for ( int32_t x = 0; x < half; x++ )
				odd [ x ] += value * row [ x ];

		}

		for ( int32_t x = 0; x < half; x++ ) {

			out [ half * 2 - 1 - x ] = out [ x ] - odd [ x ];
			out [ x ] += odd [ x ];

		}

	}

}

void films::hevc_change_turn ( int32_t* block, int32_t size, int32_t wide, int32_t high, int32_t depth ) {

	int32_t side = 1 << size;
	int32_t shift = 20 - depth;
	int32_t half = 1 << ( shift - 1 );
	int32_t made [ HEVC_SIDE_MOST ];

	for ( int32_t x = 0; x < wide; x++ ) {

		hevc_wave_make ( block + x, side, size, high, made );

		for ( int32_t y = 0; y < side; y++ )
			block [ y * side + x ] = stock::clamp ( ( made [ y ] + 64 ) >> 7, -32768, 32767 );

	}

	for ( int32_t y = 0; y < side; y++ ) {

		int32_t* row = block + y * side;

		hevc_wave_make ( row, 1, size, wide, made );

		for ( int32_t x = 0; x < side; x++ )
			row [ x ] = ( made [ x ] + half ) >> shift;

	}

}

void films::hevc_change_short ( int32_t* block, int32_t depth ) {

	int32_t shift = 20 - depth;

	for ( int32_t pass = 0; pass < 2; pass++ ) {

		int32_t step = pass == 0 ? 4 : 1;
		int32_t next = pass == 0 ? 1 : 4;
		int32_t by = pass == 0 ? 7 : shift;
		int32_t half = 1 << ( by - 1 );

		for ( int32_t i = 0; i < 4; i++ ) {

			int32_t* at = block + i * next;
			int32_t a = at [ 0 ];
			int32_t b = at [ step ];
			int32_t c = at [ step * 2 ];
			int32_t d = at [ step * 3 ];
			int32_t made [ 4 ] = {

				29 * a + 74 * b + 84 * c + 55 * d,
				55 * a + 74 * b - 29 * c - 84 * d,
				74 * a - 74 * c + 74 * d,
				84 * a - 74 * b + 55 * c - 29 * d

			};

			for ( int32_t k = 0; k < 4; k++ ) {

				int32_t value = ( made [ k ] + half ) >> by;

				at [ step * k ] = pass == 0 ? stock::clamp ( value, -32768, 32767 ) : value;

			}

		}

	}

}

void films::hevc_change_add ( int32_t* block, int32_t side, bool down ) {

	for ( int32_t y = down ? 1 : 0; y < side; y++ )
		for ( int32_t x = down ? 0 : 1; x < side; x++ )
			block [ y * side + x ] += block [ down ? ( y - 1 ) * side + x : y * side + x - 1 ];

}

void films::hevc_change_scale ( const hevc_decoder& of, const hevc_task& task, const uint8_t* weights, int32_t* out, int32_t& wide, int32_t& high ) {

	const int32_t steps [ 6 ] = { 40, 45, 51, 57, 64, 72 };
	int32_t side = 1 << task.size;
	int32_t shift = of.now.depth + task.size - 5;
	int64_t half = 1ll << ( shift - 1 );
	int64_t step = static_cast < int64_t > ( steps [ task.quant % 6 ] ) << ( task.quant / 6 );
	bool exact = ( task.marks & HEVC_TASK_EXACT ) != 0;
	bool turned = ( task.marks & HEVC_TASK_TURNED ) != 0 && ( task.marks & ( HEVC_TASK_EXACT | HEVC_TASK_STILL ) ) != 0;

	stock::bytes_zero ( out, side * side * 4 );

	for ( int32_t i = 0; i < task.count; i++ ) {

		uint32_t packed = of.values [ task.values + i ];
		int32_t level = static_cast < int16_t > ( packed & 0xffff );
		int32_t x = static_cast < int32_t > ( packed >> 16 ) & 31;
		int32_t y = static_cast < int32_t > ( packed >> 21 );

		wide = stock::max ( wide, x + 1 );
		high = stock::max ( high, y + 1 );

		if ( !exact ) {

			int64_t weight = weights ? weights [ ( y << task.size ) + x ] : 16;

			level = static_cast < int32_t > ( stock::clamp ( ( level * weight * step + half ) >> shift, static_cast < int64_t > ( -32768 ), static_cast < int64_t > ( 32767 ) ) );

		}

		if ( turned ) {

			x = side - 1 - x;
			y = side - 1 - y;

		}

		out [ ( y << task.size ) + x ] = level;

	}

}

void films::hevc_change_make ( const hevc_decoder& of, const hevc_task& task, const uint8_t* weights, int32_t* out ) {

	int32_t side = 1 << task.size;
	int32_t wide = 0;
	int32_t high = 0;

	hevc_change_scale ( of, task, weights, out, wide, high );

	if ( task.count == 0 )
		return;

	if ( ( task.marks & HEVC_TASK_STILL ) != 0 ) {

		int32_t up = task.size + 5;
		int32_t shift = 20 - of.now.depth;
		int32_t half = 1 << ( shift - 1 );

		for ( int32_t i = 0; i < side * side; i++ )
			out [ i ] = ( ( out [ i ] * ( 1 << up ) ) + half ) >> shift;

	} else if ( ( task.marks & HEVC_TASK_EXACT ) == 0 ) {

		if ( ( task.marks & HEVC_TASK_SHORT ) != 0 )
			hevc_change_short ( out, of.now.depth );
		else
			hevc_change_turn ( out, task.size, wide, high, of.now.depth );

	}

	if ( ( task.marks & ( HEVC_TASK_ADD_ACROSS | HEVC_TASK_ADD_DOWN ) ) != 0 )
		hevc_change_add ( out, side, ( task.marks & HEVC_TASK_ADD_DOWN ) != 0 );

}