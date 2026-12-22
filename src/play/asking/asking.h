#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/strings/text/text.h"
#include "sdk/lathe/lathe.h"
#include "net/web/errands/errands.h"

namespace play {

	struct play_state;

	struct asking_state {

		net::errands errands;
		os::lock guard;
		bool closed = false;

	};

	bool asking_hear ( void* given, lathe::web_act act, int32_t& number, const lathe::web_request* request, lathe::web_answer* out );

	int32_t asking_begin ( asking_state& of, const lathe::web_request& request );

	bool asking_look ( asking_state& of, int32_t number, lathe::web_answer& out );

	bool asking_next ( asking_state& of, int32_t number, lathe::web_answer& out );

}