#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "workshop/actions/actions.h"
#include "workshop/networking/networking.h"

namespace workshop {

	struct unseen_row {

		int32_t player = 0;
		int32_t eye = 0;
		int32_t entity = 0;
		int32_t wall = 0;

	};

	void unseen_register ( action_registry& registry );

	bool unseen_list ( action_context& at, const action_values& given, action_result& out );

	void unseen_rows ( const network_play& of, stock::list < unseen_row >& out );

	stock::text unseen_name ( const network_play& of, int32_t entity );

	stock::text unseen_wall ( const network_play& of, int32_t wall );

}