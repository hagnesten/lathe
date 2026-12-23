#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "os/window/window_events/window_events.h"

#define TOUCHING_MOST 16
#define TOUCHING_NONE -1
#define TOUCHING_AWAY -1

namespace os {

	struct touching {

		stock::list < contact > live;
		bool led = false;
		uint32_t leader = 0;
		mouse_button button = mouse_button::LEFT;

	};

	int32_t touching_find ( const touching& of, uint32_t id );

	void window_note_contact ( window* on, event_kind kind, const contact& what );

	void window_lead_contact ( window* on, event_kind kind, const contact& what );

	void window_cancel_contacts ( window* on );

}