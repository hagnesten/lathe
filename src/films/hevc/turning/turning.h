#pragma once

#include "stock/essentials/integers/integers.h"
#include "films/hevc/state/state.h"

#define HEVC_SIDE_MOST 32
#define HEVC_BLOCK_MOST 1024

namespace films {

	struct hevc_waves {

		int8_t rows [ HEVC_SIDE_MOST ] [ HEVC_SIDE_MOST ] = { };

	};

	constexpr hevc_waves hevc_waves_make ( ) {

		const int8_t heights [ 33 ] = {

			64, 90, 90, 90, 89, 88, 87, 85, 83, 82, 80, 78, 75, 73, 70, 67, 64,
			61, 57, 54, 50, 46, 43, 38, 36, 31, 25, 22, 18, 13, 9, 4, 0

		};
		hevc_waves made;

		for ( int32_t row = 0; row < HEVC_SIDE_MOST; row++ ) {

			for ( int32_t x = 0; x < HEVC_SIDE_MOST; x++ ) {

				int32_t turn = ( ( 2 * x + 1 ) * row ) & 127;

				if ( turn > 64 )
					turn = 128 - turn;

				made.rows [ row ] [ x ] = turn > 32 ? static_cast < int8_t > ( -heights [ 64 - turn ] ) : heights [ turn ];

			}

		}

		return made;

	}

	extern const hevc_waves hevc_waves_all;

	void hevc_change_make ( const hevc_decoder& of, const hevc_task& task, const uint8_t* weights, int32_t* out );

	void hevc_change_scale ( const hevc_decoder& of, const hevc_task& task, const uint8_t* weights, int32_t* out, int32_t& wide, int32_t& high );

	void hevc_change_turn ( int32_t* block, int32_t size, int32_t wide, int32_t high, int32_t depth );

	void hevc_change_short ( int32_t* block, int32_t depth );

	void hevc_change_add ( int32_t* block, int32_t side, bool down );

	void hevc_wave_make ( const int32_t* from, int32_t step, int32_t size, int32_t count, int32_t* out );

}