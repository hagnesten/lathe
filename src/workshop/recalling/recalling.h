#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "workshop/actions/actions.h"

#define RECALLING_MOST 100
#define RECALLING_REST 12

namespace workshop {

	struct recall_step {

		stock::list < uint64_t > ids;

	};

	struct recall_state {

		const document* doc = nullptr;
		stock::list < recall_step > steps;
		int32_t at = -1;
		stock::list < uint64_t > waiting;
		int64_t since = 0;

	};

	void recalling_register ( action_registry& registry );

	bool recalling_same ( const stock::list < uint64_t >& a, const stock::list < uint64_t >& b );

	void recalling_follow ( recall_state& state, const document* doc, const stock::list < uint64_t >& chosen, int64_t frame );

	void recalling_keep ( recall_state& state, const stock::list < uint64_t >& chosen );

	bool recalling_go ( action_context& at, int32_t way, action_result& out );

	bool recalling_back ( action_context& at, const action_values& given, action_result& out );

	bool recalling_forward ( action_context& at, const action_values& given, action_result& out );

}