#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "gui/game/stage/stage.h"
#include "gui/skins/skins.h"

#define WORDING_DEPTH_MOST 16
#define WORDING_NONE -1
#define WORDING_OBJECT 0xfffcu
#define WORDING_ICON 1.25f

namespace gui {

	enum class wording_kind : int32_t {

		WORDS,
		ICON,
		PROMPT

	};

	struct wording_look {

		int32_t before = WORDING_NONE;
		int32_t skin = SKINS_NONE;
		int32_t tone = SKINS_NONE;
		int32_t link = WORDING_NONE;

	};

	struct wording_letter {

		uint32_t code = 0;
		int32_t from = 0;
		int32_t size = 0;
		int32_t look = WORDING_NONE;
		int32_t object = WORDING_NONE;

	};

	struct wording_object {

		wording_kind kind = wording_kind::ICON;
		stock::text name;

	};

	struct wording_piece {

		wording_kind kind = wording_kind::WORDS;
		stock::text words;
		int32_t look = WORDING_NONE;
		int32_t spaces = 0;
		int32_t breaks = 0;
		bool glued = false;

	};

	struct wording_link {

		stock::text name;
		stock::text words;
		int32_t node = NODES_NONE;
		int32_t count = 0;

	};

	struct wording {

		stock::list < wording_look > looks;
		stock::list < wording_object > objects;
		stock::list < wording_piece > pieces;
		stock::list < wording_link > links;
		bool leftward = false;

	};

	bool wording_tag ( const stock::list < skin >& skins, const stock::text& inside, int32_t& look, wording& out, int32_t& object );

	void wording_letters ( const stock::list < skin >& skins, const char* letters, int32_t size, wording& out, stock::list < wording_letter >& made );

	void wording_read ( const stock::list < skin >& skins, const char* letters, int32_t size, wording& out );

	void wording_ink ( stage& on, const wording& from, int32_t look, int32_t at );

	bool wording_follow ( stage& on, const wording& from, int32_t link );

	int32_t wording_make ( stage& on, const lathe::ui_item& item, const char* key, bool& clicked, lathe::ui_result& out );

	void wording_dress ( stage& on, int32_t at, int32_t which );

}