#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/strings/text/text.h"
#include "sound/sources/sets/sets.h"
#include "workshop/actions/actions.h"

namespace workshop {

	void gathering_register ( action_registry& registry );

	bool gathering_make ( action_context& at, const action_values& given, action_result& out );

	bool gathering_add ( const project& game, const stock::text& named, sound::sound_set& into, stock::text& why );

}