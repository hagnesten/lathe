#include "os/linux/wayland_text/wayland_text.h"
#include "os/linux/wayland_scale/wayland_scale.h"
#include "os/window/window_input/window_input.h"
#include "os/window/window_events/window_events.h"
#include "stock/strings/utf/utf.h"

#if defined ( __linux__ )

void os::wayland_text_start ( wayland_link& link ) {

	uint32_t version = 0;

	link.typing.manager = wayland_bind ( link, "zwp_text_input_manager_v3", 1, wayland_kind::TEXT_MANAGER, version );

	if ( link.typing.manager == 0 || link.seat == 0 )
		return;

	link.typing.input = wayland_new ( link, wayland_kind::TEXT_INPUT );

	int32_t at = wayland_begin ( link, link.typing.manager, 1 );

	wayland_put ( link.out, link.typing.input );
	wayland_put ( link.out, link.seat );
	wayland_end ( link.out, at );

}

void os::wayland_text_event ( wayland_link& link, uint32_t opcode, const uint8_t* body, int32_t size ) {

	wayland_typing& typing = link.typing;
	int32_t at = 0;

	if ( opcode == 0 ) {

		typing.surface = wayland_get ( body, size, at );
		typing.enabled = false;

		window* on = wayland_window_of ( link, typing.surface );

		if ( on && on->input.text_enabled )
			wayland_text_enable ( link, on, true );

		return;

	}

	if ( opcode == 1 ) {

		window* on = wayland_window_of ( link, typing.surface );

		if ( on )
			wayland_text_end ( on );

		typing.surface = 0;
		typing.enabled = false;
		typing.preedit = stock::text ( );
		typing.commit = stock::text ( );
		typing.preedit_cursor = -1;

		return;

	}

	if ( opcode == 2 ) {

		typing.preedit = wayland_get_text ( body, size, at );
		typing.preedit_cursor = static_cast < int32_t > ( wayland_get ( body, size, at ) );

		return;

	}

	if ( opcode == 3 ) {

		typing.commit = wayland_get_text ( body, size, at );

		return;

	}

	if ( opcode == 5 )
		wayland_text_done ( link );

}

void os::wayland_text_done ( wayland_link& link ) {

	wayland_typing& typing = link.typing;
	window* on = wayland_window_of ( link, typing.surface );
	stock::text commit = typing.commit;
	stock::text preedit = typing.preedit;
	int32_t cursor = typing.preedit_cursor;

	typing.commit = stock::text ( );
	typing.preedit = stock::text ( );
	typing.preedit_cursor = -1;

	if ( !on )
		return;

	if ( !commit.empty ( ) ) {

		event made = event_make ( on, event_kind::COMPOSITION_COMMITTED );

		event_keep ( made, commit.get ( ), commit.size ( ) );
		made.caret = stock::utf8_count ( commit.get ( ), commit.size ( ) );
		event_push ( made );

		for ( int32_t at = 0; at < commit.size ( ); ) {

			uint32_t code = 0;

			at += stock::utf8_read ( commit.get ( ) + at, commit.size ( ) - at, code );
			window_note_code_point ( on, code );

		}

	}

	if ( preedit.empty ( ) ) {

		wayland_text_end ( on );

		return;

	}

	if ( !on->input.composing ) {

		on->input.composing = true;
		event_push ( event_make ( on, event_kind::COMPOSITION_STARTED ) );

	}

	event made = event_make ( on, event_kind::COMPOSITION_UPDATED );

	event_keep ( made, preedit.get ( ), preedit.size ( ) );
	made.caret = stock::utf8_count ( preedit.get ( ), cursor >= 0 && cursor <= preedit.size ( ) ? cursor : preedit.size ( ) );
	event_push ( made );

}

void os::wayland_text_end ( window* on ) {

	if ( !on->input.composing )
		return;

	on->input.composing = false;
	event_push ( event_make ( on, event_kind::COMPOSITION_ENDED ) );

}

void os::wayland_text_enable ( wayland_link& link, window* on, bool enabled ) {

	wayland_typing& typing = link.typing;
	wayland_view* view = static_cast < wayland_view* > ( on->presenter );
	int32_t at = 0;

	if ( typing.input == 0 || !view || typing.surface != view->surface )
		return;

	if ( !enabled ) {

		at = wayland_begin ( link, typing.input, 2 );
		wayland_end ( link.out, at );
		wayland_text_end ( on );
		typing.enabled = false;
		wayland_text_commit ( link );

		return;

	}

	at = wayland_begin ( link, typing.input, 1 );
	wayland_end ( link.out, at );
	at = wayland_begin ( link, typing.input, 5 );
	wayland_put ( link.out, WAYLAND_TEXT_HINT_NONE );
	wayland_put ( link.out, WAYLAND_TEXT_PURPOSE_NORMAL );
	wayland_end ( link.out, at );

	if ( typing.area [ 2 ] > 0 && typing.area [ 3 ] > 0 ) {

		at = wayland_begin ( link, typing.input, 6 );

		for ( int32_t side : typing.area )
			wayland_put ( link.out, static_cast < uint32_t > ( side ) );

		wayland_end ( link.out, at );

	}

	typing.enabled = true;
	wayland_text_commit ( link );

}

void os::wayland_text_area ( wayland_link& link, window* on, int32_t x, int32_t y, int32_t width, int32_t height ) {

	wayland_typing& typing = link.typing;
	wayland_view* view = static_cast < wayland_view* > ( on->presenter );
	float scale = on->scale > 0.0f ? on->scale : 1.0f;

	typing.area [ 0 ] = static_cast < int32_t > ( static_cast < float > ( x ) / scale );
	typing.area [ 1 ] = static_cast < int32_t > ( static_cast < float > ( y ) / scale );
	typing.area [ 2 ] = wayland_logical ( width, scale );
	typing.area [ 3 ] = wayland_logical ( height, scale );

	if ( typing.input == 0 || !typing.enabled || !view || typing.surface != view->surface )
		return;

	int32_t at = wayland_begin ( link, typing.input, 6 );

	for ( int32_t side : typing.area )
		wayland_put ( link.out, static_cast < uint32_t > ( side ) );

	wayland_end ( link.out, at );
	wayland_text_commit ( link );

}

void os::wayland_text_commit ( wayland_link& link ) {

	int32_t at = wayland_begin ( link, link.typing.input, 7 );

	wayland_end ( link.out, at );
	link.typing.commits++;
	wayland_flush ( link );

}

#endif