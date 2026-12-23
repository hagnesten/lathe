#pragma once

#include "stock/essentials/integers/integers.h"
#include "films/av1/state/state.h"
#include "jobs/pool/pool.h"

#define AV1_GRAIN_WIDE 82
#define AV1_GRAIN_HIGH 73
#define AV1_GRAIN_HALF_WIDE 44
#define AV1_GRAIN_HALF_HIGH 38
#define AV1_GRAIN_STRIPE 34

namespace films {

	struct av1_grain_work {

		int16_t grains [ 3 ] [ AV1_GRAIN_HIGH ] [ AV1_GRAIN_WIDE ] = { };
		uint8_t scales [ 3 ] [ 257 ] = { };
		int32_t least = 0;
		int32_t most = 0;

	};

	int32_t av1_grain_random ( uint32_t& state, int32_t bits );

	int32_t av1_grain_round ( int32_t value, int32_t shift );

	bool av1_grain_has ( const av1_grain& by, int32_t plane );

	void av1_grain_luma ( const av1_grain& by, int32_t depth, av1_grain_work& work );

	void av1_grain_color ( const av1_grain& by, const raw_picture& like, int32_t plane, av1_grain_work& work );

	void av1_grain_scale ( const uint8_t ( *points ) [ 2 ], int32_t count, uint8_t ( &out ) [ 257 ] );

	void av1_grain_stripe ( const av1_grain& by, const av1_grain_work& work, const raw_picture& like, int32_t planes, int32_t stripe, stock::list < int16_t >* noise );

	int32_t av1_grain_noise ( const av1_grain& by, const av1_grain_work& work, const raw_picture& like, int32_t plane, int32_t x, int32_t y, const int16_t* noise );

	int32_t av1_grain_look ( const uint8_t ( &scale ) [ 257 ], int32_t value, int32_t depth );

	void av1_grain_row ( const av1_grain& by, const av1_grain_work& work, const raw_picture& from, raw_picture& to, int32_t plane, int32_t y, const int16_t* noise );

	void av1_grain_add ( av1_decoder& of, const av1_grain& by, const raw_picture& from, raw_picture& to, jobs::pool& on );

}