#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "physics/dynamics/space/space.h"

#define PIECES_MOST 32767

namespace physics {

	struct piece_part {

		int32_t a = 0;
		int32_t b = 0;
		int32_t face = -1;

	};

	int32_t pieces_count ( const space& in, const body& one );

	const shape& pieces_at ( const space& in, const body& one, int32_t index );

	int64_t pieces_pack ( const piece_part& from );

	piece_part pieces_unpack ( int64_t part );

	bool pieces_hold ( const space& in, const contact& touch );

	void pieces_keep ( space& in, body& one, const stock::list < shape >& extras, int32_t old );

	void pieces_drop ( space& in, body& one );

	void pieces_weigh ( const space& in, body& one, float given_mass );

	bounds pieces_bounds ( const space& in, const body& one );

}