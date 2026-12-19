#include "os/linux/x11_xim/x11_xim.h"
#include "os/linux/x11_selection/x11_selection.h"
#include "os/linux/x11_text/x11_text.h"
#include "os/linux/window/window.h"
#include "os/window/window/window.h"
#include "os/window/window_input/window_input.h"
#include "os/window/keysyms/keysyms.h"
#include "os/window/keys/keys.h"
#include "os/process/environment/environment.h"
#include "stock/strings/writer/writer.h"
#include "stock/strings/utf/utf.h"
#include "stock/essentials/basics/basics.h"

#if defined ( __linux__ )

bool os::x11_xim_start ( x11_link& link, x11_xim& xim ) {

	stock::text modifiers;
	stock::text off;
	stock::text locale;

	if ( environment_get ( X11_XIM_OFF, off ) && !off.empty ( ) && off != "0" )
		return false;

	if ( !environment_get ( "XMODIFIERS", modifiers ) )
		return false;

	int32_t at = modifiers.find ( "@im=" );

	if ( at < 0 )
		return false;

	int32_t end = at + 4;

	while ( end < modifiers.size ( ) && modifiers [ end ] != '@' && modifiers [ end ] != ' ' )
		end++;

	stock::text name = modifiers.part ( at + 4, end - at - 4 );

	if ( name.empty ( ) || name == "none" )
		return false;

	stock::text selection ( stock::writer ( ).add ( "@server=" ).add ( name ).get ( ) );
	uint32_t atom = x11_atom ( link, selection.get ( ) );

	xim.owner = atom != 0 ? x11_selection_owner ( link, atom ) : 0u;

	if ( xim.owner == 0 )
		return false;

	const char* names [ 3 ] = { "LC_ALL", "LC_CTYPE", "LANG" };

	for ( const char* one : names )
		if ( environment_get ( one, locale ) && !locale.empty ( ) )
			break;

	int32_t cut = 0;

	while ( cut < locale.size ( ) && locale [ cut ] != '.' && locale [ cut ] != '@' )
		cut++;

	locale = locale.part ( 0, cut );
	xim.locale = locale.empty ( ) || locale == "C" || locale == "POSIX" ? stock::text ( "en_US" ) : locale;
	xim.protocol = x11_atom ( link, "_XIM_PROTOCOL" );
	xim.more = x11_atom ( link, "_XIM_MOREDATA" );
	xim.connect = x11_atom ( link, "_XIM_XCONNECT" );
	xim.window = x11_new_id ( link );
	x11_begin ( link, X11_CREATE_WINDOW, 0, 8 );
	x11_put32 ( link.out, xim.window );
	x11_put32 ( link.out, link.screen.root );
	x11_put16 ( link.out, 0 );
	x11_put16 ( link.out, 0 );
	x11_put16 ( link.out, 1 );
	x11_put16 ( link.out, 1 );
	x11_put16 ( link.out, 0 );
	x11_put16 ( link.out, 2 );
	x11_put32 ( link.out, 0 );
	x11_put32 ( link.out, 0 );

	uint8_t event [ X11_EVENT_SIZE ] = { };

	event [ 0 ] = X11_CLIENT_MESSAGE;
	event [ 1 ] = 32;
	stock::bytes_copy ( event + 4, &xim.owner, 4 );
	stock::bytes_copy ( event + 8, &xim.connect, 4 );
	stock::bytes_copy ( event + 12, &xim.window, 4 );
	x11_send_event ( link, xim.owner, event );
	xim.stage = x11_xim_stage::CONNECTING;

	return x11_flush ( link );

}

void os::x11_xim_stop ( x11_link& link, x11_xim& xim ) {

	if ( xim.window != 0 ) {

		x11_begin ( link, X11_DESTROY_WINDOW, 0, 2 );
		x11_put32 ( link.out, xim.window );
		x11_flush ( link );

	}

	xim = x11_xim ( );

}

bool os::x11_xim_event ( x11_link& link, x11_xim& xim, const uint8_t* event ) {

	if ( ( event [ 0 ] & 0x7Fu ) != X11_CLIENT_MESSAGE || xim.window == 0 || x11_read32 ( event + 4 ) != xim.window )
		return false;

	uint32_t type = x11_read32 ( event + 8 );

	if ( type == xim.connect && event [ 1 ] == 32 ) {

		stock::list < uint8_t > message;

		if ( xim.stage != x11_xim_stage::CONNECTING )
			return true;

		xim.server = x11_read32 ( event + 12 );
		x11_xim_begin ( message, X11_XIM_CONNECT );
		x11_put8 ( message, 'l' );
		x11_put8 ( message, 0 );
		x11_put16 ( message, 1 );
		x11_put16 ( message, 0 );
		x11_put16 ( message, 0 );
		x11_xim_send ( link, xim, message );

		return true;

	}

	if ( type != xim.protocol && type != xim.more )
		return true;

	if ( event [ 1 ] == 32 ) {

		stock::list < uint8_t > value;
		uint32_t kind = 0;
		int64_t length = x11_read32 ( event + 12 );

		if ( x11_property_take ( link, xim.window, x11_read32 ( event + 16 ), value, kind ) )
			xim.incoming.add ( value.data ( ), static_cast < int32_t > ( stock::min < int64_t > ( length, value.count ( ) ) ) );

	} else {

		xim.incoming.add ( event + 12, X11_XIM_CHUNK );

		if ( type == xim.more )
			return true;

	}

	stock::list < uint8_t > whole = stock::move ( xim.incoming );

	xim.incoming.clear ( );

	if ( whole.count ( ) >= 4 ) {

		int32_t size = 4 + x11_read16 ( whole.data ( ) + 2 ) * 4;

		if ( size <= whole.count ( ) )
			x11_xim_message ( link, xim, whole.data ( ), size );

	}

	return true;

}

void os::x11_xim_message ( x11_link& link, x11_xim& xim, const uint8_t* body, int32_t size ) {

	const uint8_t* data = body + 4;
	int32_t left = size - 4;
	uint16_t id = left >= 4 ? x11_read16 ( data + 2 ) : 0u;
	x11_xim_context* context = x11_xim_context_of ( xim, 0, id );
	stock::list < uint8_t > message;

	switch ( body [ 0 ] ) {

		case X11_XIM_CONNECT_REPLY:

			xim.stage = x11_xim_stage::OPENING;
			x11_xim_begin ( message, X11_XIM_OPEN );
			x11_put8 ( message, static_cast < uint32_t > ( xim.locale.size ( ) ) );
			message.add ( reinterpret_cast < const uint8_t* > ( xim.locale.get ( ) ), xim.locale.size ( ) );
			x11_xim_send ( link, xim, message );

			break;

		case X11_XIM_OPEN_REPLY:

			x11_xim_opened ( link, xim, data, left );

			break;

		case X11_XIM_SET_EVENT_MASK:

			if ( left >= 12 )
				xim.forward = x11_read32 ( data + 4 );

			break;

		case X11_XIM_ENCODING_NEGOTIATION_REPLY:

			if ( left >= 6 )
				xim.utf8 = x11_read16 ( data + 2 ) == 0 && x11_read16 ( data + 4 ) == 0;

			xim.stage = x11_xim_stage::READY;

			for ( x11_xim_context& one : xim.contexts )
				if ( one.wanted && !one.asked )
					x11_xim_create ( link, xim, one );

			break;

		case X11_XIM_CREATE_IC_REPLY:

			if ( !xim.waiting.empty ( ) ) {

				x11_xim_context* made = x11_xim_context_of ( xim, xim.waiting [ 0 ], 0 );

				xim.waiting.remove ( 0 );

				if ( made ) {

					made->id = id;

					if ( made->focused && made->wanted )
						x11_xim_pair ( link, xim, X11_XIM_SET_IC_FOCUS, id );

					if ( made->spot )
						x11_xim_values ( link, xim, *made );

				} else {

					x11_xim_pair ( link, xim, X11_XIM_DESTROY_IC, id );

				}

			}

			break;

		case X11_XIM_FORWARD_EVENT:

			if ( context && left >= 8 + X11_EVENT_SIZE )
				x11_xim_returned ( link, xim, *context, data + 8 );

			if ( left >= 6 && ( x11_read16 ( data + 4 ) & X11_XIM_SYNCHRONOUS ) != 0 )
				x11_xim_pair ( link, xim, X11_XIM_SYNC_REPLY, id );

			break;

		case X11_XIM_COMMIT:

			if ( context )
				x11_xim_commit ( xim, *context, data, left );

			if ( left >= 6 && ( x11_read16 ( data + 4 ) & X11_XIM_SYNCHRONOUS ) != 0 )
				x11_xim_pair ( link, xim, X11_XIM_SYNC_REPLY, id );

			break;

		case X11_XIM_SYNC:

			x11_xim_pair ( link, xim, X11_XIM_SYNC_REPLY, id );

			break;

		case X11_XIM_PREEDIT_START:

			x11_xim_begin ( message, X11_XIM_PREEDIT_START_REPLY );
			x11_put16 ( message, xim.im );
			x11_put16 ( message, id );
			x11_put32 ( message, 0xFFFFFFFFu );
			x11_xim_send ( link, xim, message );

			break;

		case X11_XIM_PREEDIT_DRAW:

			if ( context && left >= 22 )
				x11_xim_draw ( *context, data, left, xim.utf8 );

			break;

		case X11_XIM_PREEDIT_CARET:

			if ( context && left >= 16 ) {

				int32_t position = static_cast < int32_t > ( x11_read32 ( data + 4 ) );
				uint32_t direction = x11_read32 ( data + 8 );

				context->caret = direction == X11_XIM_CARET_ABSOLUTE ? position : direction == X11_XIM_CARET_FORWARD ? context->caret + 1 : direction == X11_XIM_CARET_BACKWARD ? context->caret - 1 : context->caret;
				context->caret = stock::clamp ( context->caret, 0, context->preedit.count ( ) );
				x11_xim_show ( *context );

			}

			x11_xim_begin ( message, X11_XIM_PREEDIT_CARET_REPLY );
			x11_put16 ( message, xim.im );
			x11_put16 ( message, id );
			x11_put32 ( message, context ? static_cast < uint32_t > ( context->caret ) : 0u );
			x11_xim_send ( link, xim, message );

			break;

		case X11_XIM_PREEDIT_DONE:

			if ( context )
				x11_xim_end ( *context );

			break;

		case X11_XIM_ERROR:

			if ( xim.stage != x11_xim_stage::READY )
				xim.stage = x11_xim_stage::BROKEN;
			else if ( !xim.waiting.empty ( ) && ( left < 6 || ( x11_read16 ( data + 4 ) & 0x2u ) == 0 ) )
				xim.waiting.remove ( 0 );

			break;

		default:

			break;

	}

}

void os::x11_xim_opened ( x11_link& link, x11_xim& xim, const uint8_t* data, int32_t size ) {

	stock::list < uint8_t > message;

	if ( size < 4 )
		return;

	xim.im = x11_read16 ( data );

	int32_t at = 4 + x11_read16 ( data + 2 );

	if ( at + 4 > size )
		return;

	int32_t end = stock::min ( size, at + 4 + x11_read16 ( data + at ) );

	at += 4;

	while ( at + 6 <= end ) {

		uint16_t id = x11_read16 ( data + at );
		int32_t length = x11_read16 ( data + at + 4 );
		stock::text name ( reinterpret_cast < const char* > ( data + at + 6 ), stock::min ( length, end - at - 6 ) );

		xim.style = name == "inputStyle" ? id : xim.style;
		xim.client = name == "clientWindow" ? id : xim.client;
		xim.focus = name == "focusWindow" ? id : xim.focus;
		xim.preedit = name == "preeditAttributes" ? id : xim.preedit;
		xim.spot = name == "spotLocation" ? id : xim.spot;
		at += 6 + length + ( ( 4 - ( 2 + length ) % 4 ) % 4 );

	}

	xim.stage = x11_xim_stage::NEGOTIATING;
	x11_xim_begin ( message, X11_XIM_ENCODING_NEGOTIATION );
	x11_put16 ( message, xim.im );
	x11_put16 ( message, 20 );
	x11_put8 ( message, 5 );
	message.add ( reinterpret_cast < const uint8_t* > ( "UTF-8" ), 5 );
	x11_put8 ( message, 13 );
	message.add ( reinterpret_cast < const uint8_t* > ( "COMPOUND_TEXT" ), 13 );
	x11_put16 ( message, 0 );
	x11_put16 ( message, 0 );
	x11_xim_send ( link, xim, message );

}

void os::x11_xim_send ( x11_link& link, x11_xim& xim, stock::list < uint8_t >& message ) {

	while ( message.count ( ) % 4 != 0 )
		message.push ( 0 );

	uint32_t words = static_cast < uint32_t > ( ( message.count ( ) - 4 ) / 4 );

	message [ 2 ] = static_cast < uint8_t > ( words );
	message [ 3 ] = static_cast < uint8_t > ( words >> 8 );

	for ( int32_t at = 0; at < message.count ( ); at += X11_XIM_CHUNK ) {

		uint8_t event [ X11_EVENT_SIZE ] = { };
		int32_t size = stock::min ( X11_XIM_CHUNK, message.count ( ) - at );
		uint32_t type = at + X11_XIM_CHUNK >= message.count ( ) ? xim.protocol : xim.more;

		event [ 0 ] = X11_CLIENT_MESSAGE;
		event [ 1 ] = 8;
		stock::bytes_copy ( event + 4, &xim.server, 4 );
		stock::bytes_copy ( event + 8, &type, 4 );
		stock::bytes_copy ( event + 12, message.data ( ) + at, size );
		x11_send_event ( link, xim.server, event );

	}

	x11_flush ( link );

}

void os::x11_xim_begin ( stock::list < uint8_t >& out, uint8_t opcode ) {

	out.clear ( );
	x11_put8 ( out, opcode );
	x11_put8 ( out, 0 );
	x11_put16 ( out, 0 );

}

void os::x11_xim_pair ( x11_link& link, x11_xim& xim, uint8_t opcode, uint16_t context ) {

	stock::list < uint8_t > message;

	x11_xim_begin ( message, opcode );
	x11_put16 ( message, xim.im );
	x11_put16 ( message, context );
	x11_xim_send ( link, xim, message );

}

void os::x11_xim_create ( x11_link& link, x11_xim& xim, x11_xim_context& context ) {

	stock::list < uint8_t > message;
	stock::list < uint8_t > given;
	uint32_t style = X11_XIM_STYLE;

	if ( xim.style != X11_XIM_NONE )
		x11_xim_attribute ( given, xim.style, &style, 4 );

	if ( xim.client != X11_XIM_NONE )
		x11_xim_attribute ( given, xim.client, &context.window, 4 );

	if ( xim.focus != X11_XIM_NONE )
		x11_xim_attribute ( given, xim.focus, &context.window, 4 );

	x11_xim_begin ( message, X11_XIM_CREATE_IC );
	x11_put16 ( message, xim.im );
	x11_put16 ( message, static_cast < uint32_t > ( given.count ( ) ) );
	message.add ( given.data ( ), given.count ( ) );
	x11_xim_send ( link, xim, message );
	context.asked = true;
	xim.waiting.push ( context.window );

}

void os::x11_xim_values ( x11_link& link, x11_xim& xim, const x11_xim_context& context ) {

	stock::list < uint8_t > message;
	stock::list < uint8_t > inner;
	stock::list < uint8_t > given;
	uint8_t point [ 4 ] = { };

	if ( xim.preedit == X11_XIM_NONE || xim.spot == X11_XIM_NONE || context.id == 0 )
		return;

	point [ 0 ] = static_cast < uint8_t > ( context.spot_x );
	point [ 1 ] = static_cast < uint8_t > ( context.spot_x >> 8 );
	point [ 2 ] = static_cast < uint8_t > ( context.spot_y );
	point [ 3 ] = static_cast < uint8_t > ( context.spot_y >> 8 );
	x11_xim_attribute ( inner, xim.spot, point, 4 );
	x11_xim_attribute ( given, xim.preedit, inner.data ( ), inner.count ( ) );
	x11_xim_begin ( message, X11_XIM_SET_IC_VALUES );
	x11_put16 ( message, xim.im );
	x11_put16 ( message, context.id );
	x11_put16 ( message, static_cast < uint32_t > ( given.count ( ) ) );
	x11_put16 ( message, 0 );
	message.add ( given.data ( ), given.count ( ) );
	x11_xim_send ( link, xim, message );

}

void os::x11_xim_attribute ( stock::list < uint8_t >& out, uint16_t id, const void* value, int32_t size ) {

	x11_put16 ( out, id );
	x11_put16 ( out, static_cast < uint32_t > ( size ) );
	x11_put_bytes ( out, value, size );

}

os::x11_xim_context* os::x11_xim_context_of ( x11_xim& xim, uint32_t window, uint16_t id ) {

	for ( x11_xim_context& one : xim.contexts )
		if ( ( window != 0 && one.window == window ) || ( window == 0 && id != 0 && one.id == id ) )
			return &one;

	return nullptr;

}

bool os::x11_xim_key ( x11_link& link, x11_xim& xim, window* on, const uint8_t* event, bool& show ) {

	x11_xim_context* context = x11_xim_context_of ( xim, linux_window_id ( on ), 0 );
	uint8_t code = event [ 0 ] & 0x7Fu;
	stock::list < uint8_t > message;

	show = true;

	if ( xim.stage != x11_xim_stage::READY || !context || context->id == 0 || !context->wanted )
		return false;

	if ( ( xim.forward & ( code == X11_KEY_PRESS ? X11_XIM_KEY_MASK : X11_XIM_RELEASE_MASK ) ) == 0 )
		return false;

	if ( !context->focused ) {

		context->focused = true;
		x11_xim_pair ( link, xim, X11_XIM_SET_IC_FOCUS, context->id );

	}

	x11_xim_held kept;

	show = code == X11_KEY_PRESS ? !on->input.composing : key_down ( on, key_from_evdev ( event [ 1 ] >= 8 ? event [ 1 ] - 8u : 0u ) );
	kept.keycode = event [ 1 ];
	kept.code = code;
	kept.shown = show;
	context->held.push ( kept );
	x11_xim_begin ( message, X11_XIM_FORWARD_EVENT );
	x11_put16 ( message, xim.im );
	x11_put16 ( message, context->id );
	x11_put16 ( message, X11_XIM_SYNCHRONOUS );
	x11_put16 ( message, 0 );
	message.add ( event, X11_EVENT_SIZE );
	x11_xim_send ( link, xim, message );

	return true;

}

void os::x11_xim_returned ( x11_link& link, x11_xim& xim, x11_xim_context& context, const uint8_t* event ) {

	window* on = window_from_handle ( reinterpret_cast < void* > ( static_cast < uintptr_t > ( context.window ) ) );
	uint8_t code = event [ 0 ] & 0x7Fu;
	bool shown = false;

	if ( !on || ( code != X11_KEY_PRESS && code != X11_KEY_RELEASE ) )
		return;

	for ( int32_t i = 0; i < context.held.count ( ); i++ ) {

		if ( context.held [ i ].keycode != event [ 1 ] || context.held [ i ].code != code )
			continue;

		shown = context.held [ i ].shown;
		context.held.remove ( i );

		break;

	}

	linux_window_key ( link, on, event, !shown, true );

}

void os::x11_xim_focus ( x11_link& link, x11_xim& xim, uint32_t window, bool focused ) {

	x11_xim_context* context = x11_xim_context_of ( xim, window, 0 );

	if ( !context || context->focused == focused )
		return;

	context->focused = focused;

	if ( !focused )
		x11_xim_end ( *context );

	if ( xim.stage == x11_xim_stage::READY && context->id != 0 && context->wanted )
		x11_xim_pair ( link, xim, focused ? X11_XIM_SET_IC_FOCUS : X11_XIM_UNSET_IC_FOCUS, context->id );

}

void os::x11_xim_want ( x11_link& link, x11_xim& xim, window* on, bool wanted ) {

	uint32_t id = linux_window_id ( on );
	x11_xim_context* context = x11_xim_context_of ( xim, id, 0 );

	if ( !context ) {

		x11_xim_context made;

		made.window = id;
		made.focused = on->focused;
		xim.contexts.push ( stock::move ( made ) );
		context = &xim.contexts.back ( );

	}

	bool before = context->wanted;

	context->wanted = wanted;

	if ( xim.stage != x11_xim_stage::READY )
		return;

	if ( wanted && !context->asked ) {

		x11_xim_create ( link, xim, *context );

		return;

	}

	if ( context->id == 0 || before == wanted || !context->focused )
		return;

	if ( !wanted )
		x11_xim_end ( *context );

	x11_xim_pair ( link, xim, wanted ? X11_XIM_SET_IC_FOCUS : X11_XIM_UNSET_IC_FOCUS, context->id );

}

void os::x11_xim_place ( x11_link& link, x11_xim& xim, window* on, int32_t x, int32_t y ) {

	x11_xim_context* context = x11_xim_context_of ( xim, linux_window_id ( on ), 0 );

	if ( !context )
		return;

	context->spot = true;
	context->spot_x = x;
	context->spot_y = y;

	if ( xim.stage == x11_xim_stage::READY && context->id != 0 )
		x11_xim_values ( link, xim, *context );

}

void os::x11_xim_forget ( x11_link& link, x11_xim& xim, uint32_t window ) {

	for ( int32_t i = 0; i < xim.contexts.count ( ); i++ ) {

		if ( xim.contexts [ i ].window != window )
			continue;

		if ( xim.contexts [ i ].id != 0 && xim.stage == x11_xim_stage::READY )
			x11_xim_pair ( link, xim, X11_XIM_DESTROY_IC, xim.contexts [ i ].id );

		xim.contexts.remove ( i );

		break;

	}

	for ( uint32_t& waiting : xim.waiting )
		if ( waiting == window )
			waiting = 0;

}

void os::x11_xim_commit ( x11_xim& xim, x11_xim_context& context, const uint8_t* data, int32_t size ) {

	window* on = window_from_handle ( reinterpret_cast < void* > ( static_cast < uintptr_t > ( context.window ) ) );
	uint32_t flag = size >= 6 ? x11_read16 ( data + 4 ) : 0u;
	uint32_t keysym = 0;
	int32_t at = 6;
	stock::text words;

	if ( !on )
		return;

	if ( ( flag & X11_XIM_KEYSYM ) != 0 && size >= 12 ) {

		keysym = x11_read32 ( data + 8 );
		at = 12;

	}

	if ( ( flag & X11_XIM_CHARS ) != 0 && at + 2 <= size ) {

		int32_t length = stock::min ( static_cast < int32_t > ( x11_read16 ( data + at ) ), size - at - 2 );

		x11_xim_words ( xim.utf8, data + at + 2, length, words );

	}

	if ( words.empty ( ) && keysym_letter ( keysym ) != 0 ) {

		stock::writer made;

		made.code ( keysym_letter ( keysym ) );
		words = stock::text ( made.get ( ), made.size ( ) );

	}

	if ( words.empty ( ) )
		return;

	event made = event_make ( on, event_kind::COMPOSITION_COMMITTED );

	event_keep ( made, words.get ( ), words.size ( ) );
	made.caret = stock::utf8_count ( words.get ( ), words.size ( ) );
	event_push ( made );

	for ( int32_t i = 0; i < words.size ( ); ) {

		uint32_t code = 0;

		i += stock::utf8_read ( words.get ( ) + i, words.size ( ) - i, code );
		window_note_code_point ( on, code );

	}

}

void os::x11_xim_draw ( x11_xim_context& context, const uint8_t* data, int32_t size, bool utf8 ) {

	int32_t caret = static_cast < int32_t > ( x11_read32 ( data + 4 ) );
	int32_t first = static_cast < int32_t > ( x11_read32 ( data + 8 ) );
	int32_t length = static_cast < int32_t > ( x11_read32 ( data + 12 ) );
	uint32_t status = x11_read32 ( data + 16 );
	int32_t bytes = stock::min ( static_cast < int32_t > ( x11_read16 ( data + 20 ) ), size - 22 );
	stock::text words;
	stock::list < uint32_t > made;

	if ( ( status & X11_XIM_NO_STRING ) == 0 )
		x11_xim_words ( utf8, data + 22, bytes, words );

	for ( int32_t i = 0; i < words.size ( ); ) {

		uint32_t code = 0;

		i += stock::utf8_read ( words.get ( ) + i, words.size ( ) - i, code );
		made.push ( code );

	}

	first = stock::clamp ( first, 0, context.preedit.count ( ) );
	length = stock::clamp ( length, 0, context.preedit.count ( ) - first );

	stock::list < uint32_t > joined;

	joined.add ( context.preedit.data ( ), first );
	joined.add ( made.data ( ), made.count ( ) );
	joined.add ( context.preedit.data ( ) + first + length, context.preedit.count ( ) - first - length );
	context.preedit = stock::move ( joined );
	context.caret = stock::clamp ( caret, 0, context.preedit.count ( ) );
	x11_xim_show ( context );

}

void os::x11_xim_show ( x11_xim_context& context ) {

	window* on = window_from_handle ( reinterpret_cast < void* > ( static_cast < uintptr_t > ( context.window ) ) );

	if ( !on )
		return;

	if ( context.preedit.empty ( ) ) {

		x11_xim_end ( context );

		return;

	}

	if ( !on->input.composing ) {

		on->input.composing = true;
		event_push ( event_make ( on, event_kind::COMPOSITION_STARTED ) );

	}

	stock::writer shown;
	event made = event_make ( on, event_kind::COMPOSITION_UPDATED );

	for ( uint32_t code : context.preedit )
		shown.code ( code );

	event_keep ( made, shown.get ( ), shown.size ( ) );
	made.caret = context.caret;
	event_push ( made );

}

void os::x11_xim_end ( x11_xim_context& context ) {

	window* on = window_from_handle ( reinterpret_cast < void* > ( static_cast < uintptr_t > ( context.window ) ) );

	context.preedit.clear ( );
	context.caret = 0;

	if ( !on || !on->input.composing )
		return;

	on->input.composing = false;
	event_push ( event_make ( on, event_kind::COMPOSITION_ENDED ) );

}

bool os::x11_xim_words ( bool utf8, const uint8_t* bytes, int32_t size, stock::text& out ) {

	out = stock::text ( );

	if ( size <= 0 )
		return true;

	if ( !utf8 )
		return x11_compound_read ( bytes, size, out );

	if ( !stock::utf8_valid ( reinterpret_cast < const char* > ( bytes ), size ) )
		return false;

	out = stock::text ( reinterpret_cast < const char* > ( bytes ), size );

	return true;

}

#endif