#pragma once

#include "stock/essentials/integers/integers.h"
#include "films/av1/state/state.h"
#include "jobs/pool/pool.h"

#define AV1_MEND_SIDE 64
#define AV1_MEND_REACH 3
#define AV1_MEND_STRIDE 70
#define AV1_MEND_LIFT 8
#define AV1_BOX_STRIDE 66

namespace films {

	struct av1_mend_work {

		uint16_t near [ AV1_MEND_STRIDE * AV1_MEND_STRIDE ] = { };
		int32_t mid [ AV1_MEND_STRIDE * AV1_MEND_SIDE ] = { };
		int32_t shares [ AV1_BOX_STRIDE * AV1_BOX_STRIDE ] = { };
		int32_t sums [ AV1_BOX_STRIDE * AV1_BOX_STRIDE ] = { };
		int32_t boxed [ 2 ] [ AV1_MEND_SIDE * AV1_MEND_SIDE ] = { };

	};

	struct av1_mend_place {

		int32_t plane = 0;
		int32_t x = 0;
		int32_t y = 0;
		int32_t wide = 0;
		int32_t high = 0;
		int32_t top = 0;
		int32_t bottom = 0;

	};

	void av1_mend_frame ( const av1_decoder& of, const raw_picture& before, const raw_picture& clean, raw_picture& to, jobs::pool& on );

	void av1_mend_stripe ( const av1_decoder& of, const raw_picture& before, const raw_picture& clean, raw_picture& to, int32_t plane, int32_t stripe, av1_mend_work& work );

	void av1_mend_gather ( const av1_decoder& of, const raw_picture& before, const raw_picture& clean, const av1_mend_place& at, av1_mend_work& work );

	void av1_mend_wiener ( const av1_mend& by, const av1_mend_place& at, int32_t depth, av1_mend_work& work, uint16_t* to, int64_t stride );

	void av1_mend_boxes ( const av1_mend& by, const av1_mend_place& at, int32_t depth, av1_mend_work& work, uint16_t* to, int64_t stride );

	void av1_mend_box ( int32_t set, int32_t pass, const av1_mend_place& at, int32_t depth, av1_mend_work& work );

	void av1_mend_box_join ( int32_t pass, const av1_mend_place& at, av1_mend_work& work );

}