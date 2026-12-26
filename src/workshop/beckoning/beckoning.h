#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/strings/text/text.h"
#include "workshop/actions/actions.h"

#define BECKONING_HEAD "lathe:"
#define BECKONING_HEAD_SIZE 6
#define BECKONING_MOST 2048

namespace workshop {

	enum class lead_kind : int32_t {

		NONE,
		FILE,
		ENTITY,
		RUN

	};

	struct lead_state {

		lead_kind asks = lead_kind::NONE;
		stock::text line;
		stock::text shown;
		stock::text scene;
		uint64_t id = 0;
		stock::text copied;

	};

	struct lead {

		lead_kind kind = lead_kind::NONE;
		stock::text words;
		uint64_t id = 0;

	};

	void beckoning_register ( action_registry& registry );

	bool beckoning_plain ( char letter );

	stock::text beckoning_write ( const char* kind, const stock::text& words );

	bool beckoning_read ( const stock::text& link, lead& out, stock::text& why );

	stock::text beckoning_within ( const stock::text& words );

	bool beckoning_file ( const action_context& at, const stock::text& named, stock::text& path, stock::text& why );

	stock::text beckoning_name ( const action_context& at, const stock::text& path );

	bool beckoning_open ( action_context& at, const action_values& given, action_result& out );

	bool beckoning_copy ( action_context& at, const action_values& given, action_result& out );

}