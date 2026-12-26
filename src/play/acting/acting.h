#pragma once

#include "stock/containers/list/list.h"
#include "stock/essentials/integers/integers.h"
#include "stock/strings/text/text.h"
#include "code/live/screen/screen.h"
#include "fonts/file/face/face.h"
#include "gui/game/stage/stage.h"
#include "play/session/session.h"

#define ACTING_WIDTH 1280.0f
#define ACTING_HEIGHT 720.0f
#define ACTING_SCROLLS_MOST 400
#define ACTING_NAMES_MOST 8
#define ACTING_NONE -1
#define ACTING_WAYS 4

namespace play {

	struct acting_widget {

		uint64_t id = 0;
		int32_t node = ACTING_NONE;
		lathe::ui_kind kind = lathe::ui_kind::END;
		stock::text path;
		stock::text words;
		stock::text value;
		float amount = 0.0f;
		bool on = false;
		bool enabled = false;
		bool focused = false;
		bool usable = false;
		bool live = false;
		float x = 0.0f;
		float y = 0.0f;
		float width = 0.0f;
		float height = 0.0f;

	};

	struct acting_hand {

		play_state* play = nullptr;
		bool ( *tick ) ( void* given ) = nullptr;
		void ( *view ) ( void* given, bool on ) = nullptr;
		void* given = nullptr;
		float width = ACTING_WIDTH;
		float height = ACTING_HEIGHT;
		stock::list < uint8_t > font_bytes;
		fonts::face font;
		code::live_screen screen;
		stock::text problem;
		bool open = false;

	};

	bool acting_open ( acting_hand& hand );

	void acting_show ( acting_hand& hand );

	bool acting_beat ( acting_hand& hand );

	void acting_leave ( acting_hand& hand );

	void acting_gather ( const gui::stage& on, stock::list < acting_widget >& out );

	void acting_find ( const gui::stage& on, const stock::text& name, lathe::ui_kind kind, stock::list < acting_widget >& out );

	bool acting_names ( const acting_widget& one, const stock::text& name, int32_t how );

	bool acting_take ( acting_hand& hand, const stock::text& name, lathe::ui_kind kind, acting_widget& out );

	bool acting_reach ( acting_hand& hand, acting_widget& one );

	bool acting_again ( acting_hand& hand, acting_widget& one );

	bool acting_sees ( const gui::node& one );

	bool acting_down ( acting_hand& hand, float x, float y );

	bool acting_up ( acting_hand& hand );

	bool acting_click ( acting_hand& hand, const stock::text& name, lathe::ui_kind kind = lathe::ui_kind::END );

	bool acting_slide ( acting_hand& hand, const stock::text& name, float share );

	bool acting_write ( acting_hand& hand, const stock::text& name, const stock::text& words );

	bool acting_drag ( acting_hand& hand, const stock::text& name, const stock::text& onto, float across, float down );

	bool acting_steer ( acting_hand& hand, const gui::stage_steer& way );

	bool acting_uses ( lathe::ui_kind kind );

	bool acting_kind ( const stock::text& word, lathe::ui_kind& out );

}