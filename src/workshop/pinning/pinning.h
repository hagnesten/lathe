#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "workshop/actions/actions.h"

#define PINNING_FILE "pins.lines"
#define PINNING_MOST 64
#define PINNING_FILE_VERSION 1

namespace workshop {

	struct pin_state {

		stock::list < stock::text > fields;
		stock::text kept;
		bool drawing = false;
		bool folded = false;
		bool open = false;
		float x = 0.0f;
		float y = 0.0f;
		stock::text picked;

	};

	void pinning_register ( action_registry& registry );

	stock::text pinning_key ( const stock::text& type, const stock::text& field );

	bool pinning_known ( const world::world& in, const stock::text& key, int32_t& type, int32_t& field );

	bool pinning_file ( stock::text& out );

	bool pinning_load ( pin_state& out );

	bool pinning_save ( const pin_state& from, stock::text& why );

	bool pinning_pin ( action_context& at, const action_values& given, action_result& out );

}