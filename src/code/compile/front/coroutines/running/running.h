#pragma once

#include "code/compile/front/unit/unit.h"
#include "code/compile/front/supplied/supplied.h"

#define RUNNING_FRAME_RAW -16
#define RUNNING_FRAME_BODY -8
#define RUNNING_FRAME_RESUME 0
#define RUNNING_FRAME_DESTROY 8
#define RUNNING_FRAME_PROMISE 16

namespace code {

	int32_t running_begin ( translation& t, const char* name );

	int32_t running_resume ( translation& t );

	int32_t running_destroy ( translation& t );

	int32_t running_nothing ( translation& t );

	operand running_supplied ( translation& t, supplied_kind kind, int32_t place );

}