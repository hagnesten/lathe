#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "os/linux/x11/x11.h"

#if defined ( __linux__ )

#define X11_XIM_CONNECT 1
#define X11_XIM_CONNECT_REPLY 2
#define X11_XIM_ERROR 20
#define X11_XIM_OPEN 30
#define X11_XIM_OPEN_REPLY 31
#define X11_XIM_SET_EVENT_MASK 37
#define X11_XIM_ENCODING_NEGOTIATION 38
#define X11_XIM_ENCODING_NEGOTIATION_REPLY 39
#define X11_XIM_CREATE_IC 50
#define X11_XIM_CREATE_IC_REPLY 51
#define X11_XIM_DESTROY_IC 52
#define X11_XIM_SET_IC_VALUES 54
#define X11_XIM_SET_IC_FOCUS 58
#define X11_XIM_UNSET_IC_FOCUS 59
#define X11_XIM_FORWARD_EVENT 60
#define X11_XIM_SYNC 61
#define X11_XIM_SYNC_REPLY 62
#define X11_XIM_COMMIT 63
#define X11_XIM_PREEDIT_START 73
#define X11_XIM_PREEDIT_START_REPLY 74
#define X11_XIM_PREEDIT_DRAW 75
#define X11_XIM_PREEDIT_CARET 76
#define X11_XIM_PREEDIT_CARET_REPLY 77
#define X11_XIM_PREEDIT_DONE 78
#define X11_XIM_CHUNK 20
#define X11_XIM_STYLE 0x0402u
#define X11_XIM_SYNCHRONOUS 0x1u
#define X11_XIM_CHARS 0x2u
#define X11_XIM_KEYSYM 0x4u
#define X11_XIM_NO_STRING 0x1u
#define X11_XIM_KEY_MASK 0x1u
#define X11_XIM_RELEASE_MASK 0x2u
#define X11_XIM_NONE 0xFFFFu
#define X11_XIM_OFF "LATHE_NO_XIM"
#define X11_XIM_CARET_FORWARD 0u
#define X11_XIM_CARET_BACKWARD 1u
#define X11_XIM_CARET_ABSOLUTE 10u

namespace os {

	struct window;

	enum class x11_xim_stage : uint8_t {

		NONE,
		CONNECTING,
		OPENING,
		NEGOTIATING,
		READY,
		BROKEN

	};

	struct x11_xim_held {

		uint8_t keycode = 0;
		uint8_t code = 0;
		bool shown = false;

	};

	struct x11_xim_context {

		uint32_t window = 0;
		uint16_t id = 0;
		bool asked = false;
		bool wanted = true;
		bool focused = false;
		bool spot = false;
		int32_t spot_x = 0;
		int32_t spot_y = 0;
		int32_t caret = 0;
		stock::list < uint32_t > preedit;
		stock::list < x11_xim_held > held;

	};

	struct x11_xim {

		x11_xim_stage stage = x11_xim_stage::NONE;
		uint32_t window = 0;
		uint32_t server = 0;
		uint32_t owner = 0;
		uint32_t protocol = 0;
		uint32_t more = 0;
		uint32_t connect = 0;
		uint16_t im = 0;
		uint16_t style = X11_XIM_NONE;
		uint16_t client = X11_XIM_NONE;
		uint16_t focus = X11_XIM_NONE;
		uint16_t preedit = X11_XIM_NONE;
		uint16_t spot = X11_XIM_NONE;
		bool utf8 = false;
		uint32_t forward = 0;
		stock::text locale;
		stock::list < uint8_t > incoming;
		stock::list < x11_xim_context > contexts;
		stock::list < uint32_t > waiting;

	};

	bool x11_xim_start ( x11_link& link, x11_xim& xim );

	void x11_xim_stop ( x11_link& link, x11_xim& xim );

	bool x11_xim_event ( x11_link& link, x11_xim& xim, const uint8_t* event );

	void x11_xim_message ( x11_link& link, x11_xim& xim, const uint8_t* body, int32_t size );

	void x11_xim_opened ( x11_link& link, x11_xim& xim, const uint8_t* data, int32_t size );

	void x11_xim_send ( x11_link& link, x11_xim& xim, stock::list < uint8_t >& message );

	void x11_xim_begin ( stock::list < uint8_t >& out, uint8_t opcode );

	void x11_xim_pair ( x11_link& link, x11_xim& xim, uint8_t opcode, uint16_t context );

	void x11_xim_create ( x11_link& link, x11_xim& xim, x11_xim_context& context );

	void x11_xim_values ( x11_link& link, x11_xim& xim, const x11_xim_context& context );

	void x11_xim_attribute ( stock::list < uint8_t >& out, uint16_t id, const void* value, int32_t size );

	x11_xim_context* x11_xim_context_of ( x11_xim& xim, uint32_t window, uint16_t id );

	bool x11_xim_key ( x11_link& link, x11_xim& xim, window* on, const uint8_t* event, bool& show );

	void x11_xim_returned ( x11_link& link, x11_xim& xim, x11_xim_context& context, const uint8_t* event );

	void x11_xim_focus ( x11_link& link, x11_xim& xim, uint32_t window, bool focused );

	void x11_xim_want ( x11_link& link, x11_xim& xim, window* on, bool wanted );

	void x11_xim_place ( x11_link& link, x11_xim& xim, window* on, int32_t x, int32_t y );

	void x11_xim_forget ( x11_link& link, x11_xim& xim, uint32_t window );

	void x11_xim_commit ( x11_xim& xim, x11_xim_context& context, const uint8_t* data, int32_t size );

	void x11_xim_draw ( x11_xim_context& context, const uint8_t* data, int32_t size, bool utf8 );

	void x11_xim_show ( x11_xim_context& context );

	void x11_xim_end ( x11_xim_context& context );

	bool x11_xim_words ( bool utf8, const uint8_t* bytes, int32_t size, stock::text& out );

}

#endif