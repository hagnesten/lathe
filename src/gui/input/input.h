#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/strings/text/text.h"
#include "stock/containers/list/list.h"

namespace gui {

	struct keyboard_state {

		stock::text typed;
		bool backspace = false;
		bool erase = false;
		bool enter = false;
		bool escape = false;
		bool left = false;
		bool right = false;
		bool up = false;
		bool down = false;
		bool home = false;
		bool end = false;
		bool tab = false;
		stock::text pressed;
		stock::text chord;
		stock::list < stock::text > chords;

	};

	struct pointer_state {

		float x = -1.0f;
		float y = -1.0f;
		bool down = false;
		bool inside = false;
		bool panning = false;
		bool control = false;
		float wheel = 0.0f;
		float wheel_across = 0.0f;
		bool twice = false;
		bool middle = false;
		bool right = false;
		bool alt = false;
		bool shift = false;
		uint32_t letters = 0;
		bool looking = false;
		bool aimed = false;
		double time = 0.0;

	};

	typedef bool ( *clipboard_read ) ( void* given, stock::text& out );

	typedef bool ( *clipboard_write ) ( void* given, const stock::text& words );

	struct clipboard_hook {

		clipboard_read read = nullptr;
		clipboard_write write = nullptr;
		clipboard_write select = nullptr;
		clipboard_read selection = nullptr;
		void* given = nullptr;
		stock::text shared;

	};

	bool input_hits ( const pointer_state& pointer, float x, float y, float width, float height );

}