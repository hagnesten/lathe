#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/strings/text/text.h"
#include "workshop/actions/actions.h"
#include "workshop/project/project.h"
#include "ship/bundle/bundle.h"

#define SHIPPING_TARGET "Windows x64"

namespace workshop {

	enum class ship_browse : uint8_t {

		NONE,
		FOLDER,
		SINCE,
		PART

	};

	struct ship_report {

		int32_t count = 0;
		bool made = false;
		bool fine = false;
		stock::text folder;
		stock::text problem;
		stock::text lighter;
		code::problems problems;
		stock::list < stock::text > files;
		stock::list < int64_t > sizes;
		int64_t total = 0;
		uint64_t hash = 0;
		double seconds = 0.0;

	};

	void shipping_note ( ship_report& out, const ship::ship_result& made, const stock::text& folder, double seconds );

	bool shipping_request ( const project& game, const document& doc, const char* folder, bool server, ship::ship_request& asked, stock::text& why );

	bool shipping_game ( action_context& at, const action_values& given, action_result& out );

	void shipping_register ( action_registry& registry );

}