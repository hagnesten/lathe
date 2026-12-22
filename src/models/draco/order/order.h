#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "models/draco/faces/faces.h"

#define DRACO_DEPTH_FIRST 0
#define DRACO_BY_DEGREE 1
#define DRACO_PRIORITIES 3

namespace models {

	struct draco_order {

		const draco_faces* made = nullptr;
		const draco_table* table = nullptr;
		stock::list < int32_t > corners;
		stock::list < int32_t > value_of;
		stock::list < uint8_t > seen;
		stock::list < int32_t > degrees;
		stock::list < int32_t > stacks [ DRACO_PRIORITIES ];
		int32_t best = 0;

		bool done ( int32_t corner ) const;

		int32_t right ( int32_t corner ) const;

		int32_t left ( int32_t corner ) const;

		bool visit ( int32_t corner );

		bool rim ( int32_t corner ) const;

		void deep ( int32_t corner );

		void branch ( int32_t corner );

		void degree ( int32_t corner );

		int32_t priority ( int32_t corner );

		int32_t pop ( );

	};

	void draco_order_make ( const draco_faces& made, const draco_table& table, int32_t way, draco_order& out );

}