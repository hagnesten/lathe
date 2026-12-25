#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "os/window/window/window.h"

#define FEEDING_MOVE 0
#define FEEDING_PRESS 1
#define FEEDING_RELEASE 2
#define FEEDING_CLICK 3
#define FEEDING_TYPE 4
#define FEEDING_KEY 5
#define FEEDING_WHEEL 6
#define FEEDING_GRAB 7
#define FEEDING_PROBE 8
#define FEEDING_HOLD 9
#define FEEDING_LET 10
#define FEEDING_TURN 11
#define FEEDING_WINDOW 12
#define FEEDING_KINDS 13
#define FEEDING_STEPS_MOST 100000
#define FEEDING_WINDOWS_MOST 1000000

namespace program {

	struct feed_step {

		int32_t frame = 0;
		int32_t kind = FEEDING_MOVE;
		int32_t x = 0;
		int32_t y = 0;
		os::mouse_button button = os::mouse_button::LEFT;
		os::key pressed = os::key::NONE;
		uint32_t modifiers = 0;
		float amount = 0.0f;
		stock::text words;

	};

	bool feeding_read ( const stock::text& path, stock::list < feed_step >& out, stock::text& why );

	bool feeding_line ( const stock::list < stock::text >& words, feed_step& out, stock::text& why );

	void feeding_split ( const char* letters, int32_t size, stock::list < stock::text >& out );

	void feeding_push ( os::window* shown, const feed_step& step, int32_t& at_x, int32_t& at_y );

	os::key feeding_key ( const stock::text& name, uint32_t& modifiers );

	os::key feeding_held ( const stock::text& name );

	int64_t feeding_elapsed ( bool fed, int64_t interval, int64_t now, int64_t previous );

	bool feeding_number ( const stock::text& word, int64_t& out );

	void feeding_send ( os::event made );

	bool feeding_input ( const os::event& got );

}