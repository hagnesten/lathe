#pragma once

#include "code/compile/back/registers/ranges/ranges.h"

namespace code {

	void joining_run ( register_state& s );

	bool joining_fits ( const register_state& s, int32_t a, int32_t b );

	void joining_merge ( register_state& s, int32_t into, int32_t from );

	void joining_rename ( register_state& s );

	void joining_share ( register_state& s );

	int32_t joining_owner ( stock::list < int32_t >& owners, int32_t value );

}