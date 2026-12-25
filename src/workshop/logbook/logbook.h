#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "workshop/actions/actions.h"
#include "workshop/networking/networking.h"
#include "play/telling/telling.h"

#define LOGBOOK_LINES_USUAL "50"
#define LOGBOOK_LINES_MOST 1000

namespace workshop {

	void logbook_register ( action_registry& registry );

	bool logbook_read ( action_context& at, const action_values& given, action_result& out );

	bool logbook_clear ( action_context& at, const action_values& given, action_result& out );

	bool logbook_pause ( action_context& at, const action_values& given, action_result& out );

	void logbook_sides ( const network_play* network, stock::list < stock::text >& out );

	const stock::list < play::telling_line >& logbook_lines ( play::play_state& play, network_play* network, int32_t side );

	const play::telling_line* logbook_wrong_since ( const play::telling_state& told, int64_t serial );

	bool logbook_holds ( const play::telling_line& one, const stock::text& words );

}