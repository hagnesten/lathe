#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "program/doing/doing.h"
#include "workshop/mcp/mcp.h"
#include "workshop/sharing/session/session.h"

#define SERVING_CHUNK 65536
#define SERVING_LINE_MOST 16777216
#define SERVING_SHARE_WAIT 20000000ll
#define SERVING_JOIN_WAIT 2000000000ll
#define SERVING_JOIN_STEP 5000000ll

namespace program {

	int32_t serving_run ( const stock::list < stock::text >& arguments );

	bool serving_join ( doing_state& state, const char* invite );

	void serving_share ( workshop::share_session& sharing );

	void serving_tell ( workshop::share_session& sharing, const workshop::activity_line& line );

}