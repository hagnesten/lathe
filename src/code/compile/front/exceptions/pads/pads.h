#pragma once

#include "code/compile/front/unit/unit.h"

namespace code {

	int32_t pads_slot ( translation& t );

	int32_t pads_step ( emission& here, int32_t parent, const cleanup_entry& entry, int32_t tried, int32_t known );

	int32_t pads_chain ( emission& here );

	bool pads_catching ( const emission& here, int32_t step );

	int32_t pads_land ( translation& t, int32_t step );

	void pads_guard ( translation& t, int32_t called );

	void pads_catches ( translation& t, int32_t step, int32_t block );

	int32_t pads_body ( translation& t, int32_t step );

	void pads_choose ( translation& t, const try_entry& one );

	void pads_enter ( translation& t, int32_t block );

	void pads_finish ( translation& t );

	void pads_end ( translation& t );

}