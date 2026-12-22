#pragma once

#include "stock/essentials/integers/integers.h"
#include "graphics/canvas/canvas.h"
#include "fonts/file/face/face.h"
#include "match/metering/metering.h"

#define METER_ROWS 6
#define METER_SCREEN_HEIGHT 1080.0f
#define METER_TEXT 16.0f
#define METER_LINE 22.0f
#define METER_WIDTH 300.0f
#define METER_PADDING 12.0f

namespace ship {

	struct meter_row {

		const char* name = nullptr;
		double value = 0.0;
		int32_t decimals = 0;
		const char* unit = nullptr;

	};

	void meter_draw ( const match::meter_facts& facts, const fonts::face& font, graphics::canvas& paint, float width, float height );

	void meter_words ( graphics::canvas& paint, const fonts::face& font, float size, const char* words, float x, float y, bool from_right, const float* color );

}