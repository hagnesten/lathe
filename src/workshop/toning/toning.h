#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "sound/tones/tone/tone.h"
#include "workshop/actions/actions.h"
#include "play/hearing/hearing.h"

#define TONING_PICTURE 512
#define TONING_PICTURE_SECONDS 2.0f

namespace workshop {

	enum class toning_drag : int32_t {

		NONE,
		MOVE,
		LINK,
		PAN

	};

	struct toning_edit {

		stock::text path;
		stock::text before;
		sound::tone made;

	};

	struct toning_sheet {

		stock::text path;
		stock::text full;
		int64_t stamp = -1;
		int64_t size = -1;
		bool ready = false;
		stock::text problem;
		sound::tone file;
		stock::text node;
		toning_drag drag = toning_drag::NONE;
		stock::text from;
		float drag_x = 0.0f;
		float drag_y = 0.0f;
		float pan [ 2 ] = { };
		float picture [ TONING_PICTURE ] [ 2 ] = { };
		float seconds = 0.0f;
		play::hearing_state bench;

	};

	void toning_register ( action_registry& registry );

	bool toning_open ( const action_context& at, const action_values& given, toning_edit& out, stock::text& why );

	bool toning_store ( action_context& at, toning_edit& edit, const char* title, action_result& out );

	bool toning_named ( const sound::tone& in, const stock::text& name, stock::text& why );

	stock::text toning_free ( const sound::tone& in, const char* stem );

	int32_t toning_node ( const toning_edit& edit, const char* name, stock::text& why );

	bool toning_make ( action_context& at, const action_values& given, action_result& out );

	bool toning_show ( action_context& at, const action_values& given, action_result& out );

	bool toning_set ( action_context& at, const action_values& given, action_result& out );

	bool toning_node_add ( action_context& at, const action_values& given, action_result& out );

	bool toning_node_set ( action_context& at, const action_values& given, action_result& out );

	bool toning_input_set ( action_context& at, const action_values& given, action_result& out );

	bool toning_knob_set ( action_context& at, const action_values& given, action_result& out );

	bool toning_wave_set ( action_context& at, const action_values& given, action_result& out );

	bool toning_remove ( action_context& at, const action_values& given, action_result& out );

	void toning_look ( toning_sheet& sheet, const project* game );

	void toning_picture ( toning_sheet& sheet, const project& game );

}