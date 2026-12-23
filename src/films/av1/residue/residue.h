#pragma once

#include "stock/essentials/integers/integers.h"
#include "films/av1/state/state.h"

#define AV1_LEVEL_PLAIN 2
#define AV1_LEVEL_TOP 14
#define AV1_GOLOMB_MOST 20
#define AV1_CLASS_BOTH 0
#define AV1_CLASS_ACROSS 1
#define AV1_CLASS_DOWN 2

namespace films {

	int32_t av1_types_set ( const av1_decoder& of, bool inter, int32_t tx );

	int32_t av1_type_read ( const av1_decoder& of, av1_tile& tile, int32_t tx );

	int32_t av1_type_of ( const av1_decoder& of, const av1_tile& tile, int32_t plane, int32_t tx, int32_t x, int32_t y );

	int32_t av1_near_none ( const av1_decoder& of, const av1_tile& tile, int32_t plane, int32_t tx, int32_t x, int32_t y );

	int32_t av1_near_sign ( const av1_tile& tile, int32_t plane, int32_t tx, int32_t x, int32_t y );

	int32_t av1_end_read ( av1_tile& tile, int32_t group, int32_t color, int32_t tx, bool flat );

	void av1_levels_walk ( av1_tile& tile, int32_t group, int32_t color, int32_t tx, int32_t kind, int32_t end );

	int32_t av1_near_base ( const uint8_t* at, int32_t kind, int32_t row, int32_t col, int32_t wide, int32_t high );

	int32_t av1_near_more ( const uint8_t* at, int32_t kind, int32_t row, int32_t col );

	int32_t av1_golomb_read ( av1_tile& tile );

	int32_t av1_levels_scale ( const av1_decoder& of, av1_tile& tile, int32_t plane, int32_t tx, int32_t type, int32_t kind, int32_t end, int32_t near_sign );

	int32_t av1_levels_read ( const av1_decoder& of, av1_tile& tile, int32_t plane, int32_t tx, int32_t x, int32_t y, int32_t& type );

	inline int32_t av1_type_class ( int32_t type ) {

		return type < AV1_TYPE_DOWN ? AV1_CLASS_BOTH : type & 1 ? AV1_CLASS_ACROSS : AV1_CLASS_DOWN;

	}

	inline int32_t av1_walk_place ( const uint16_t* walk, int32_t kind, int32_t wide_log, int32_t high_log, int32_t at ) {

		if ( kind == AV1_CLASS_BOTH )
			return walk [ at ];

		if ( kind == AV1_CLASS_DOWN )
			return at;

		return ( ( at & ( ( 1 << high_log ) - 1 ) ) << wide_log ) + ( at >> high_log );

	}

}