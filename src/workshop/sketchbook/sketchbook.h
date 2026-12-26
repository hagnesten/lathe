#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "stock/strings/writer/writer.h"
#include "workshop/actions/actions.h"
#include "workshop/networking/networking.h"
#include "play/sketches/sketches.h"

#define SKETCHBOOK_LINES_USUAL "100"
#define SKETCHBOOK_LINES_MOST 2000

namespace workshop {

	void sketchbook_register ( action_registry& registry );

	bool sketchbook_show ( action_context& at, const action_values& given, action_result& out );

	bool sketchbook_read ( action_context& at, const action_values& given, action_result& out );

	bool sketchbook_turn ( action_context& at, const action_values& given, action_result& out );

	bool sketchbook_filter ( action_context& at, const action_values& given, action_result& out );

	bool sketchbook_clear ( action_context& at, const action_values& given, action_result& out );

	const play::sketches_state& sketchbook_of ( const play::play_state& play, const network_play* network );

	void sketchbook_choose ( action_context& at, const play::sketch_choice& choice );

	void sketchbook_names ( const play::sketches_state& of, stock::list < play::sketch_name >& out );

	void sketchbook_said ( const play::sketch_seen& one, stock::writer& out );

	void sketchbook_line ( const play::sketches_state& of, const play::sketch_seen& one, stock::writer& out );

}