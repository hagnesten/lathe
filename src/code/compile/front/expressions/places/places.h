#pragma once

#include "code/compile/front/supplied/supplied.h"
#include "code/compile/front/unit/unit.h"

#define PLACES_WHOLE_SIZE 24

namespace code {

	operand places ( translation& t, supplied_kind kind, int32_t place );

	operand places_whole ( translation& t, int32_t place );

	operand places_known ( translation& t );

	operand places_room ( translation& t );

}