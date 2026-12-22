#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "sound/mixing/desk/desk.h"
#include "sound/mixing/mixer/mixer.h"
#include "play/hearing/hearing.h"
#include "tools/profiler/frames/frames.h"
#include "workshop/actions/actions.h"

#define MIXING_FILE "main.mixer"
#define MIXING_FALL 24.0f
#define MIXING_GLIDE 256
#define MIXING_LOUDS 3

namespace workshop {

	struct shell;

	struct mixing_edit {

		stock::text path;
		stock::text before;
		sound::desk made;

	};

	struct mixing_level {

		stock::text bus;
		float peak = DESK_SILENT;
		float shown = DESK_SILENT;

	};

	struct mixing_fader {

		const shell* made = nullptr;
		int32_t bus = 0;

	};

	enum class mixing_page : int32_t {

		STRIPS,
		FLOW,
		LOG

	};

	struct mixing_sheet {

		stock::text path;
		int64_t stamp = -1;
		int64_t size = -1;
		bool ready = false;
		stock::text problem;
		sound::desk file;
		sound::desk laid;
		stock::text mood;
		stock::text bus;
		stock::text effect;
		stock::text drive;
		stock::text held;
		stock::text browse;
		float grip = 0.0f;
		mixing_fader faders [ DESK_BUSES_MOST ];
		stock::list < mixing_level > levels;
		sound::mixer_counts counts;
		stock::list < play::hearing_line > voices;
		float louds [ MIXING_LOUDS ] = { };
		int64_t heard = 0;
		mixing_page page = mixing_page::STRIPS;
		stock::text find;
		stock::list < play::log_entry > log;
		int64_t logged = -1;

	};

	void mixing_register ( action_registry& registry );

	bool mixing_write ( const stock::text& path, const stock::text& text, stock::text& why );

	bool mixing_step ( const journal_step& step );

	bool mixing_open ( const action_context& at, mixing_edit& out, stock::text& why );

	bool mixing_store ( action_context& at, const mixing_edit& edit, const char* title, action_result& out );

	bool mixing_named ( const stock::text& name, const char* what, stock::text& why );

	int32_t mixing_bus ( const mixing_edit& edit, const char* name, stock::text& why );

	int32_t mixing_effect ( const mixing_edit& edit, int32_t bus, const char* name, stock::text& why );

	int32_t mixing_mood ( const mixing_edit& edit, const char* name, stock::text& why );

	bool mixing_create ( action_context& at, const action_values& given, action_result& out );

	bool mixing_limits ( action_context& at, const action_values& given, action_result& out );

	bool mixing_bus_add ( action_context& at, const action_values& given, action_result& out );

	bool mixing_bus_set ( action_context& at, const action_values& given, action_result& out );

	bool mixing_bus_remove ( action_context& at, const action_values& given, action_result& out );

	bool mixing_send_set ( action_context& at, const action_values& given, action_result& out );

	bool mixing_send_remove ( action_context& at, const action_values& given, action_result& out );

	bool mixing_effect_add ( action_context& at, const action_values& given, action_result& out );

	bool mixing_effect_set ( action_context& at, const action_values& given, action_result& out );

	bool mixing_effect_move ( action_context& at, const action_values& given, action_result& out );

	bool mixing_effect_remove ( action_context& at, const action_values& given, action_result& out );

	bool mixing_mood_add ( action_context& at, const action_values& given, action_result& out );

	bool mixing_mood_set ( action_context& at, const action_values& given, action_result& out );

	bool mixing_mood_clear ( action_context& at, const action_values& given, action_result& out );

	bool mixing_mood_remove ( action_context& at, const action_values& given, action_result& out );

	bool mixing_page_show ( action_context& at, const action_values& given, action_result& out );

	bool mixing_log ( action_context& at, const action_values& given, action_result& out );

	bool mixing_mood_play ( action_context& at, const action_values& given, action_result& out );

	void mixing_look ( mixing_sheet& sheet, const project* game );

	void mixing_lay ( mixing_sheet& sheet );

	void mixing_listen ( mixing_sheet& sheet, play::play_state& play );

	void mixing_measure ( mixing_sheet& sheet, play::hearing_state& hearing );

	void mixing_preview ( const mixing_sheet& sheet, play::play_state& play );

	const mixing_level* mixing_level_of ( const mixing_sheet& sheet, const stock::text& bus );

	void mixing_counts ( const mixing_sheet& sheet, tools::profile_capture& capture, tools::profile_counts& into );

}