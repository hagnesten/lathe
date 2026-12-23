#pragma once

#include "stock/essentials/integers/integers.h"
#include "films/av1/state/state.h"
#include "jobs/pool/pool.h"

#define AV1_GROW_PLACES 14
#define AV1_GROW_MASK 16383
#define AV1_GROW_EXTRA 8

namespace films {

	void av1_grow ( const av1_decoder& of, const raw_picture& from, raw_picture& to, jobs::pool& on );

	void av1_grow_plane ( const av1_decoder& of, const raw_picture& from, raw_picture& to, int32_t plane, jobs::pool& on );

}