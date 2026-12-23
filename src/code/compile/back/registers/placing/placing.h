#pragma once

#include "code/compile/back/registers/ranges/ranges.h"

#define PLACING_FIRST_USE 2.0

namespace code {

	void placing_run ( register_state& s );

	void placing_order ( const register_state& s, stock::list < register_wish >& out );

	bool placing_free ( const register_state& s, int32_t value, int32_t reg );

	int32_t placing_choose ( const register_state& s, const register_wish& wish );

	void placing_take ( register_state& s, int32_t value, int32_t reg );

}