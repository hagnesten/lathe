#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "gui/style/style.h"

#define SKINS_REST 0
#define SKINS_HOVER 1
#define SKINS_PRESSED 2
#define SKINS_FOCUSED 3
#define SKINS_DISABLED 4
#define SKINS_STATES 5
#define SKINS_FILL 0
#define SKINS_INK 1
#define SKINS_OUTLINE 2
#define SKINS_ACCENT 3
#define SKINS_COLORS 4
#define SKINS_NONE -1

namespace gui {

	struct skin_color {

		bool set = false;
		int32_t tone = SKINS_NONE;
		float rgba [ 4 ] = { 0.0f, 0.0f, 0.0f, 0.0f };

	};

	struct skin_state {

		skin_color colors [ SKINS_COLORS ];
		bool lined = false;
		float line = 0.0f;

	};

	struct skin {

		stock::text name;
		skin_state states [ SKINS_STATES ];
		float radius = -1.0f;
		float padding = -1.0f;
		float text = -1.0f;
		float width = -1.0f;
		float height = -1.0f;
		float gap = -1.0f;
		int32_t font = SKINS_NONE;

	};

	struct skin_mix {

		float colors [ SKINS_COLORS ] [ 4 ] = { };
		float line = 0.0f;

	};

	void skin_resolve ( const theme& look, const skin_color& color, float* out );

	void skin_apply ( const theme& look, const skin_state& state, float weight, skin_mix& out );

	void skin_blend ( const theme& look, const skin& from, bool focused, bool disabled, float glow, float press, skin_mix& out );

	int32_t skin_find ( const stock::list < skin >& skins, const char* name );

}