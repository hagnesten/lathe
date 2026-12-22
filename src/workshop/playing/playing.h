#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/strings/text/text.h"
#include "workshop/actions/actions.h"

#define PLAYING_STEPS_MOST 36000

namespace workshop {

	struct network_setup;

	void playing_register ( action_registry& registry );

	bool playing_start ( action_context& at, const action_values& given, action_result& out );

	bool playing_begin ( action_context& at, const network_setup* online, action_result& out );

	bool playing_stop ( action_context& at, const action_values& given, action_result& out );

	bool playing_pause ( action_context& at, const action_values& given, action_result& out );

	bool playing_step ( action_context& at, const action_values& given, action_result& out );

	bool playing_hold ( action_context& at, const action_values& given, action_result& out );

	bool playing_rewind ( action_context& at, const action_values& given, action_result& out );

	void playing_dress ( gui::stage& stage, const project* game );

	bool playing_picture ( action_context& at, const action_values& given, action_result& out );

	bool playing_read ( action_context& at, const action_values& given, action_result& out );

	bool playing_status ( action_context& at, const action_values& given, action_result& out );

	bool playing_record ( action_context& at, const action_values& given, action_result& out );

	bool playing_record_save ( action_context& at, const action_values& given, action_result& out );

	bool playing_replay ( action_context& at, const action_values& given, action_result& out );

	int64_t playing_whole ( const char* given );

	float playing_real ( const char* given );

	stock::text playing_hash ( const world::world& in );

}