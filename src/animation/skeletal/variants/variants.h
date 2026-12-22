#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "animation/skeletal/machines/machines.h"

#define VARIANTS_DEEP 8
#define VARIANTS_FILES 64
#define VARIANTS_MIX 1099511628211ull

namespace animation {

	const stock::text& variants_clip ( const stock::list < machine_swap >& swaps, const stock::text& clip );

	bool variants_plays ( const machine_layer& layer, const stock::text& clip );

	void variants_clips ( const machine& in, stock::list < stock::text >& out );

	void variants_swap ( machine& into, const machine& base );

	bool variants_link ( machine& into, int32_t layer, const machine& from, stock::text& why );

	bool variants_parameters ( machine& into, const machine& from, stock::list < int32_t >& places, stock::text& why );

	int32_t variants_place ( const stock::list < int32_t >& places, int32_t parameter );

	void variants_stamp ( machine& into, const machine& from );

}