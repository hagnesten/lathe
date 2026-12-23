#pragma once

#include "code/compile/front/unit/unit.h"

namespace code {

	void declarations_unit ( translation& t );

	void declarations_one ( translation& t, bool member );

	stock::text declarations_message ( translation& t );

	void declarations_static_assert ( translation& t );

	bool declarations_if_exists ( translation& t );

	void declarations_skip_body ( translation& t, int32_t& first, int32_t& end );

}