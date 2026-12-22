#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/strings/text/text.h"
#include "stock/strings/writer/writer.h"
#include "graphics/canvas/canvas.h"
#include "fonts/file/face/face.h"
#include "match/metering/metering.h"
#include "play/delays/delays.h"

#define METER_ROWS 15
#define METER_SCREEN_HEIGHT 1080.0f
#define METER_TEXT 16.0f
#define METER_LINE 22.0f
#define METER_WIDTH 340.0f
#define METER_PADDING 12.0f

namespace ship {

	struct meter_row {

		const char* name = nullptr;
		double value = 0.0;
		int32_t decimals = 0;
		const char* unit = nullptr;
		bool part = false;

	};

	int32_t meter_rows ( const match::meter_facts* online, const play::delay_watch& presses, meter_row* out );

	void meter_say ( const match::meter_facts* online, bool seeking, const stock::text& trouble, stock::writer& out );

	void meter_draw ( const match::meter_facts* online, bool seeking, const stock::text& trouble, const play::delay_watch& presses, const fonts::face& font, graphics::canvas& paint, float width, float height );

	void meter_words ( graphics::canvas& paint, const fonts::face& font, float size, const char* words, float x, float y, bool from_right, const float* color );

}