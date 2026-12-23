#pragma once

#include "code/compile/front/supplied/supplied.h"
#include "code/compile/front/unit/unit.h"

#define ROOMS_PAGE 4096

namespace code {

	operand rooms ( translation& t, const supplied_function& called, int32_t place );

	int32_t rooms_take ( translation& t, int32_t size );

	void rooms_finish ( translation& t );

}