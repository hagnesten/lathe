#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/strings/text/text.h"
#include "world/world/world.h"
#include "workshop/actions/actions.h"

#define HAIRS_HEAD "0.2 0.26 0.23"

namespace workshop {

	void hairs_register ( action_registry& registry );

	bool hairs_add ( action_context& at, const action_values& given, action_result& out );

	stock::text hairs_joint ( const world::world& in, world::entity character );

}