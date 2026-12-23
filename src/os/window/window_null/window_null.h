#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "os/window/window/window.h"
#include "os/window/keys/keys.h"
#include "os/window/window_events/window_events.h"

#define WINDOW_NULL_WHEEL_STEP 2560
#define WINDOW_NULL_PRESSURE 65535.0f
#define WINDOW_NULL_FIXED 256.0f
#define WINDOW_NULL_NO_VIEWPORTER 0x40u
#define WINDOW_NULL_NO_FRACTIONS 0x80u
#define WINDOW_NULL_NO_ICONS 0x100u
#define WINDOW_NULL_NO_XDG_OUTPUTS 0x400u
#define WINDOW_NULL_NO_RELATIVES 0x2000u
#define WINDOW_NULL_NO_CONSTRAINTS 0x4000u
#define WINDOW_NULL_DRAG_MOVE 18
#define WINDOW_NULL_DROP 19
#define WINDOW_NULL_DRAG_LEAVE 20
#define WINDOW_NULL_URIS 0x1u
#define WINDOW_NULL_TEXT 0x2u
#define WINDOW_NULL_KDE_URIS 0x4u
#define WINDOW_NULL_COPY 0x1u
#define WINDOW_NULL_MOVE 0x2u

namespace os {

	struct window_null_dragged {

		stock::text accepted;
		bool answered = false;
		uint32_t actions = 0;
		uint32_t action = 0;
		int32_t receives = 0;
		bool finished = false;
		bool gone = false;

	};

	struct window_null_look {

		int32_t width = 0;
		int32_t height = 0;
		int32_t buffer_scale = 1;
		int32_t destination_width = 0;
		int32_t destination_height = 0;
		bool viewed = false;
		bool fractional = false;

	};

	bool window_null_start ( const stock::text& folder );

	void window_null_stop ( );

	bool window_null_settle ( );

	bool window_null_offer ( const window* on, int32_t width, int32_t height, bool maximized );

	bool window_null_ask_close ( const window* on );

	bool window_null_key ( const window* on, key which, bool down );

	bool window_null_point ( const window* on, int32_t x, int32_t y );

	bool window_null_button ( const window* on, mouse_button which, bool down );

	bool window_null_turn ( const window* on, float x, float y );

	bool window_null_locked ( const window* on );

	bool window_null_wheel ( const window* on, int32_t steps );

	bool window_null_contact ( const window* on, event_kind step, const contact& what );

	bool window_null_picture ( const window* on, stock::list < uint32_t >& pixels, int32_t& width, int32_t& height );

	stock::text window_null_title ( const window* on );

	bool window_null_grabs ( const window* on, int32_t& moves, int32_t& resizes );

	uint32_t window_null_surface ( const window* on );

	bool window_null_select_text ( const char* words, uint32_t kinds );

	bool window_null_paste_text ( const char* kind, stock::text& out );

	bool window_null_selection_kinds ( stock::list < stock::text >& out );

	bool window_null_hide ( uint32_t globals );

	bool window_null_scale ( int32_t fraction, int32_t output_scale );

	bool window_null_view ( const window* on, window_null_look& out );

	bool window_null_icon ( const window* on, stock::list < uint32_t >& pixels, int32_t& size );

	bool window_null_preedit ( const window* on, const char* words, int32_t cursor );

	bool window_null_commit_text ( const window* on, const char* words );

	bool window_null_text_state ( const window* on, bool& enabled, int32_t* area );

	bool window_null_output_add ( int32_t x, int32_t y, int32_t width, int32_t height, int32_t fraction, const char* name );

	bool window_null_output_remove ( int32_t index );

	bool window_null_enter ( const window* on, int32_t index );

	bool window_null_select_primary ( const char* words, uint32_t kinds );

	bool window_null_paste_primary ( const char* kind, stock::text& out );

	bool window_null_primary_kinds ( stock::list < stock::text >& out );

	bool window_null_fetch ( int32_t order_kind, const char* kind, stock::text& out );

	bool window_null_drag ( const window* on, int32_t x, int32_t y, const char* uris, uint32_t kinds, uint32_t actions );

	bool window_null_drag_step ( const window* on, int32_t kind, int32_t x, int32_t y );

	bool window_null_drag_state ( window_null_dragged& out );

}