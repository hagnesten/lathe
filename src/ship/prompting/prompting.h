#pragma once

#include "fonts/file/face/face.h"
#include "graphics/canvas/canvas.h"
#include "input/devices/devices.h"
#include "os/window/window_events/window_events.h"
#include "play/typing/typing.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"

#define PROMPTING_SCREEN_HEIGHT 1080.0f
#define PROMPTING_TEXT 16.0f
#define PROMPTING_LINE 24.0f
#define PROMPTING_PADDING 12.0f
#define PROMPTING_CARET 2.0f
#define PROMPTING_SHOWN 10
#define PROMPTING_OFFERED 6
#define PROMPTING_KEPT 200
#define PROMPTING_TIP 320.0f

namespace ship {

	struct prompting_line {

		stock::text words;
		bool typed = false;
		bool wrong = false;

	};

	struct prompting_state {

		os::key opener = os::key::NONE;
		bool open = false;
		bool opening = false;
		stock::text line;
		int32_t caret = 0;
		int32_t back = 0;
		int64_t heard = 0;
		stock::list < stock::text > past;
		stock::list < prompting_line > lines;

	};

	bool prompting_key ( const stock::text& name );

	void prompting_start ( prompting_state& state, const stock::text& key );

	bool prompting_event ( prompting_state& state, play::play_state& game, bool shared, const os::event& got );

	void prompting_press ( prompting_state& state, play::play_state& game, bool shared, os::key pressed );

	void prompting_write ( prompting_state& state, const stock::text& words );

	void prompting_insert ( prompting_state& state, const char* words );

	void prompting_enter ( prompting_state& state, play::play_state& game, bool shared );

	void prompting_say ( prompting_state& state, const stock::text& words, bool typed, bool wrong );

	void prompting_hear ( prompting_state& state, const play::telling_state& told );

	void prompting_hold ( const prompting_state& state, input::device_frame& held );

	stock::text prompting_word ( const prompting_state& state );

	int32_t prompting_step ( const stock::text& words, int32_t at, int32_t by );

	void prompting_draw ( const prompting_state& state, const play::play_state& game, const fonts::face& font, graphics::canvas& paint, float width, float height );

	float prompting_words ( graphics::canvas& paint, const fonts::face& font, float size, const stock::text& words, float x, float y, const float* color );

}