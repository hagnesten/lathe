#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "models/draco/faces/faces.h"
#include "models/draco/order/order.h"

#define DRACO_ALONE ( -2 )
#define DRACO_DIFFERENCE 0
#define DRACO_PARALLELOGRAM 1
#define DRACO_PARALLELOGRAMS 4
#define DRACO_UNWRAPPED 5
#define DRACO_FACING 6
#define DRACO_WRAP 1
#define DRACO_OCTAHEDRON 3
#define DRACO_PARALLELOGRAMS_MOST 4
#define DRACO_PARTS_MOST 16
#define DRACO_AREA_MOST ( int64_t { 1 } << 29 )

namespace models {

	struct draco_place {

		const stock::list < int32_t >* values = nullptr;
		const stock::list < int32_t >* value_at = nullptr;

	};

	struct draco_forecast {

		const draco_order* order = nullptr;
		const draco_place* places = nullptr;
		int32_t parts = 0;
		int32_t count = 0;
		int32_t way = DRACO_ALONE;
		int32_t change = 0;
		int32_t least = 0;
		int32_t most = 0;
		int32_t center = 0;
		int32_t around = 0;
		stock::list < uint8_t > creases [ DRACO_PARALLELOGRAMS_MOST ];
		int32_t crease_at [ DRACO_PARALLELOGRAMS_MOST ] = { 0, 0, 0, 0 };
		stock::list < uint8_t > sides;
		stock::list < int32_t >* values = nullptr;

		bool read ( draco_bytes& in );

		bool read_change ( draco_bytes& in );

		bool read_sides ( draco_bytes& in, int32_t wanted );

		bool run ( );

		void put ( int32_t at, const int32_t* guess );

		void put_turned ( int32_t at, const int32_t* guess );

		bool slant ( int32_t at, int32_t corner, int32_t* guess ) const;

		bool slants ( int32_t at, int32_t* guess );

		bool unwrapped ( int32_t at, int32_t* guess );

		void facing ( int32_t at, int32_t* guess ) const;

		void place ( int32_t corner, int64_t* out ) const;

		int32_t value ( int32_t corner ) const;

	};

	uint32_t draco_root ( uint64_t value );

	void draco_fold ( int32_t& s, int32_t& t, int32_t center );

	void draco_spin ( int32_t& s, int32_t& t, int32_t times );

	void draco_facing_of ( int32_t s, int32_t t, int32_t bits, float* out );

}