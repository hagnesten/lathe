#pragma once

#include "stock/essentials/integers/integers.h"

#define STYLE_COLORS 17

namespace gui {

	enum class tone : uint8_t {

		BACKGROUND,
		PANEL,
		RAISED,
		BORDER,
		TEXT,
		TEXT_DIM,
		ACCENT,
		ACCENT_TEXT,
		CONTROL,
		CONTROL_HOVER,
		CONTROL_PRESS,
		ACCENT_SOFT,
		WARNING,
		DANGER,
		ACCENT_FILL,
		MARK,
		NONE

	};

	struct theme {

		float colors [ STYLE_COLORS ] [ 4 ] = { };
		float radius = 4.0f;
		float space_small = 4.0f;
		float space = 8.0f;
		float space_large = 16.0f;
		float text = 13.0f;
		float control_height = 24.0f;

	};

	struct theme_paint {

		uint32_t colors [ 2 ] [ STYLE_COLORS ] = { };

		bool operator == ( const theme_paint& other ) const = default;

	};

	theme style_dark ( );

	theme style_light ( );

	theme style_painted ( const theme_paint& paint, bool dark );

	theme style_game ( );

	const float* style_color ( const theme& look, tone which );

	void style_set ( theme& look, tone which, float r, float g, float b, float a );

}