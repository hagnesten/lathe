#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/math/vectors/vectors.h"
#include "world/world/world.h"
#include "net/replication/folds/folds.h"

#define MENDING_NEAR 1.5f
#define MENDING_WAKES 4.0f
#define MENDING_SPACINGS 3.0f
#define MENDING_AGAIN 0.5
#define MENDING_SEEN 0.0005f

namespace net {

	struct client_side;

	struct mend_row {

		uint32_t net = 0;
		world::entity local;
		float close = 0.0f;
		bool seen = false;
		bool known = false;
		bool rests = false;
		float apart = 0.0f;
		stock::list < stock::vector3 > offsets;
		stock::list < int32_t > serials;
		stock::list < uint8_t > waiting;
		fold_shape told;

	};

	struct mend_book {

		stock::list < mend_row > rows;
		stock::list < uint8_t > cloths;
		stock::list < uint8_t > liquids;
		bool drawn = false;
		int64_t taken = 0;
		int64_t bytes = 0;
		int64_t again = 0;

	};

	void mending_look ( client_side& of );

	bool mending_rips_fit ( const world::world& in, world::entity one, const physics::soft_rips& rips, int32_t count );

	bool mending_take ( client_side& of, const uint8_t* bytes, int32_t size );

	void mending_place ( const fold_shape& told, const physics::pose& held, physics::soft_state& into );

	void mending_run ( client_side& of, const mend_row& one, const fold_shape& told, fold_lists& truth );

	void mending_offsets ( mend_row& of, const fold_shape& before, const fold_shape& now, float apart, float left );

	bool mending_strays ( const mend_row& of, const fold_shape& now, float grain );

	void mending_tick ( client_side& of );

	void mending_settle ( client_side& of );

	double mending_left ( const client_side& of, const mend_row& one, double ticks );

	void mending_draw ( client_side& of, double part );

	void mending_draw_end ( client_side& of );

	bool mending_lines ( const client_side& of, stock::list < stock::vector3d >& out );

}