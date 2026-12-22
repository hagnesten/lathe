#pragma once

#include "code/compile/front/unit/unit.h"

namespace code {

	void declarations_namespace ( translation& t );

	int32_t declarations_inherited ( translation& t );

	void declarations_inherit ( translation& t, int32_t record_index, int32_t base );

	void declarations_inherit_default ( translation& t, int32_t record_index );

	bool declarations_using_one ( translation& t, int32_t holder );

	void declarations_namespace_alias ( translation& t );

	void declarations_using ( translation& t );

	void declarations_linkage ( translation& t );

}