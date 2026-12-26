#pragma once

#include "play/acting/acting.h"
#include "stock/strings/writer/writer.h"
#include "workshop/actions/actions.h"

#define ACTING_KINDS "panel row column grid scroller label button check slider field picture progress screen thumb_stick thumb_button"

namespace workshop {

	void acting_register ( action_registry& registry );

	play::play_state& acting_shown ( const action_context& at );

	bool acting_tick ( void* given );

	void acting_view ( void* given, bool on );

	void acting_ready ( action_context& at, play::acting_hand& hand );

	bool acting_done ( const action_context& at, const play::acting_hand& hand, bool fine, const char* did, const stock::text& name, action_result& out );

	void acting_write_widget ( const play::acting_widget& one, stock::writer& out );

	bool acting_find ( action_context& at, const action_values& given, action_result& out );

	bool acting_click ( action_context& at, const action_values& given, action_result& out );

	bool acting_slide ( action_context& at, const action_values& given, action_result& out );

	bool acting_write ( action_context& at, const action_values& given, action_result& out );

	bool acting_drag ( action_context& at, const action_values& given, action_result& out );

	bool acting_steer ( action_context& at, const action_values& given, action_result& out );

}