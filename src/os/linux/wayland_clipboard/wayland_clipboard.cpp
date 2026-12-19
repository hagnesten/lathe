#include "os/linux/wayland_clipboard/wayland_clipboard.h"
#include "os/linux/wayland_drop/wayland_drop.h"
#include "os/linux/window/window.h"
#include "os/window/drop_paths/drop_paths.h"
#include "os/window/clipboard/clipboard.h"
#include "os/time/clock/clock.h"
#include "stock/strings/utf/utf.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/essentials/basics/basics.h"

#if defined ( __linux__ )

constinit const char* const os::wayland_text_kinds [ WAYLAND_TEXT_KINDS ] = { "text/plain;charset=utf-8", "UTF8_STRING", "text/plain", "TEXT", "STRING" };

int32_t os::wayland_text_kind ( const stock::text& mime ) {

	for ( int32_t i = 0; i < WAYLAND_TEXT_KINDS; i++ )
		if ( mime == wayland_text_kinds [ i ] )
			return i;

	return -1;

}

void os::wayland_clipboard_start ( wayland_link& link ) {

	if ( link.data_manager == 0 || link.seat == 0 || link.data_device != 0 )
		return;

	link.data_device = wayland_new ( link, wayland_kind::DATA_DEVICE );

	int32_t at = wayland_begin ( link, link.data_manager, 1 );

	wayland_put ( link.out, link.data_device );
	wayland_put ( link.out, link.seat );
	wayland_end ( link.out, at );

}

void os::wayland_device_event ( wayland_link& link, uint32_t opcode, const uint8_t* body, int32_t size ) {

	int32_t at = 0;

	if ( opcode == 0 ) {

		wayland_offer made;

		made.id = wayland_get ( body, size, at );

		if ( made.id >= WAYLAND_SERVER_FIRST && !wayland_offer_of ( link, made.id ) )
			link.offers.push ( made );

		return;

	}

	if ( opcode >= 1 && opcode <= 4 ) {

		wayland_drop_event ( link, opcode, body, size );

		return;

	}

	if ( opcode != 5 )
		return;

	uint32_t offer = wayland_get ( body, size, at );
	uint32_t before = link.selection;

	link.selection = offer;
	clipboard_changed_all ( );

	if ( before != 0 && before != offer ) {

		wayland_offer_drop ( link, before );
		wayland_flush ( link );

	}

}

void os::wayland_offer_event ( wayland_link& link, uint32_t object, uint32_t opcode, const uint8_t* body, int32_t size ) {

	int32_t at = 0;
	wayland_offer* offer = wayland_offer_of ( link, object );

	if ( !offer )
		return;

	if ( opcode == 1 || opcode == 2 ) {

		uint32_t value = wayland_get ( body, size, at );

		offer->actions = opcode == 1 ? value : offer->actions;
		offer->action = opcode == 2 ? value : offer->action;

		return;

	}

	if ( opcode != 0 )
		return;

	stock::text mime = wayland_get_text ( body, size, at );
	int32_t kind = wayland_text_kind ( mime );

	if ( kind >= 0 )
		offer->kinds |= 1u << kind;

	if ( mime == DROP_PATHS_KIND )
		offer->files = true;

}

void os::wayland_source_event ( wayland_link& link, uint32_t object, uint32_t opcode, const uint8_t* body, int32_t size ) {

	int32_t at = 0;

	if ( opcode == 1 ) {

		wayland_source_send ( link, linux_clipboard_now, object == link.source, wayland_text_kind ( wayland_get_text ( body, size, at ) ) );

		return;

	}

	if ( opcode != 2 || object != link.source )
		return;

	at = wayland_begin ( link, object, 1 );
	wayland_end ( link.out, at );
	link.source = 0;
	wayland_flush ( link );

}

os::wayland_offer* os::wayland_offer_of ( wayland_link& link, uint32_t id ) {

	for ( wayland_offer& one : link.offers )
		if ( one.id == id )
			return &one;

	return nullptr;

}

void os::wayland_offer_drop ( wayland_link& link, uint32_t id ) {

	for ( int32_t i = 0; i < link.offers.count ( ); i++ ) {

		if ( link.offers [ i ].id != id )
			continue;

		int32_t at = wayland_begin ( link, id, 2 );

		wayland_end ( link.out, at );
		link.offers.remove ( i );

		break;

	}

	if ( link.selection == id )
		link.selection = 0;

}

bool os::wayland_clipboard_held ( const wayland_link& link ) {

	return link.data_device == 0 || link.source != 0;

}

void os::wayland_source_send ( wayland_link& link, linux_clipboard& store, bool ours, int32_t kind ) {

	if ( link.in_files.empty ( ) )
		return;

	int32_t file = link.in_files [ 0 ];
	stock::list < char > words;

	link.in_files.remove ( 0 );

	if ( ours && kind >= 0 ) {

		stock::spin_hold hold ( store.lock );

		if ( store.held )
			words.add ( store.block, static_cast < int32_t > ( store.size ) );

	}

	if ( kind == WAYLAND_TEXT_KINDS - 1 ) {

		stock::list < char > narrow;

		for ( int32_t i = 0; i < words.count ( ); ) {

			uint32_t code = 0;

			i += stock::utf8_read ( words.data ( ) + i, words.count ( ) - i, code );
			narrow.push ( code <= 0xFFu ? static_cast < char > ( code ) : '?' );

		}

		words = stock::move ( narrow );

	}

	if ( !words.empty ( ) )
		wayland_pipe_write ( file, words.data ( ), words.count ( ), WAYLAND_COPY_WAIT );

	linux_call ( LINUX_CALL_CLOSE, file );

}

bool os::wayland_clipboard_read ( wayland_link& link, stock::text& out ) {

	wayland_offer* offer = wayland_offer_of ( link, link.selection );

	out = stock::text ( );

	return offer && wayland_offer_take ( link, *offer, 1, out );

}

bool os::wayland_offer_take ( wayland_link& link, const wayland_offer& offer, uint32_t opcode, stock::text& out ) {

	out = stock::text ( );

	if ( offer.kinds == 0 || link.broken )
		return false;

	int32_t kind = 0;
	int32_t files [ 2 ] = { -1, -1 };

	while ( ( offer.kinds & ( 1u << kind ) ) == 0 )
		kind++;

	if ( linux_failed ( linux_call ( LINUX_CALL_PIPE2, files, LINUX_O_CLOEXEC ) ) )
		return false;

	int32_t at = wayland_begin ( link, offer.id, opcode );

	wayland_put_text ( link.out, wayland_text_kinds [ kind ], stock::length ( wayland_text_kinds [ kind ] ) );
	wayland_end ( link.out, at );
	link.out_files.push ( files [ 1 ] );

	stock::list < char > got;
	bool fine = wayland_flush ( link ) && wayland_pipe_read ( files [ 0 ], WAYLAND_PASTE_WAIT, WAYLAND_PASTE_MOST, got );

	linux_call ( LINUX_CALL_CLOSE, files [ 0 ] );

	while ( !got.empty ( ) && got.back ( ) == 0 )
		got.pop ( );

	if ( !fine )
		return false;

	if ( kind == WAYLAND_TEXT_KINDS - 1 ) {

		stock::list < char > wide;

		for ( char letter : got ) {

			char letters [ 4 ] = { };
			int32_t written = stock::utf8_write ( static_cast < uint8_t > ( letter ), letters );

			wide.add ( letters, written );

		}

		got = stock::move ( wide );

	}

	out = stock::text ( got.data ( ), got.count ( ) );

	return true;

}

bool os::wayland_clipboard_write ( wayland_link& link ) {

	if ( link.data_manager == 0 || link.data_device == 0 || link.broken )
		return false;

	uint32_t made = wayland_new ( link, wayland_kind::DATA_SOURCE );
	int32_t at = wayland_begin ( link, link.data_manager, 0 );

	wayland_put ( link.out, made );
	wayland_end ( link.out, at );

	for ( const char* kind : wayland_text_kinds ) {

		at = wayland_begin ( link, made, 0 );
		wayland_put_text ( link.out, kind, stock::length ( kind ) );
		wayland_end ( link.out, at );

	}

	at = wayland_begin ( link, link.data_device, 1 );
	wayland_put ( link.out, made );
	wayland_put ( link.out, link.input_serial );
	wayland_end ( link.out, at );

	if ( link.source != 0 ) {

		at = wayland_begin ( link, link.source, 1 );
		wayland_end ( link.out, at );

	}

	link.source = made;

	return wayland_flush ( link );

}

bool os::wayland_pipe_read ( int32_t file, int64_t nanoseconds, int64_t most, stock::list < char >& out ) {

	char room [ WAYLAND_PASTE_ROOM ];
	int64_t until = clock_now ( ) + nanoseconds;

	out.clear ( );
	linux_call ( LINUX_CALL_FCNTL, file, LINUX_F_SETFL, LINUX_O_NONBLOCK );

	for ( ;; ) {

		int64_t got = linux_call ( LINUX_CALL_READ, file, room, WAYLAND_PASTE_ROOM );

		if ( got == 0 )
			return true;

		if ( got > 0 ) {

			if ( out.count ( ) + got > most )
				return false;

			out.add ( room, static_cast < int32_t > ( got ) );

			continue;

		}

		if ( got != -LINUX_EAGAIN && got != -LINUX_EINTR )
			return false;

		int64_t left = until - clock_now ( );
		linux_poll wait;
		linux_time span = linux_span ( left > 0 ? left : 0 );

		wait.file = file;
		wait.wanted = LINUX_POLL_IN;

		if ( left <= 0 || linux_call ( LINUX_CALL_PPOLL, &wait, 1, &span, nullptr, 8 ) <= 0 )
			return false;

	}

}

bool os::wayland_pipe_write ( int32_t file, const char* letters, int64_t size, int64_t nanoseconds ) {

	int64_t done = 0;
	int64_t until = clock_now ( ) + nanoseconds;

	linux_call ( LINUX_CALL_FCNTL, file, LINUX_F_SETFL, LINUX_O_NONBLOCK );

	while ( done < size ) {

		int64_t wrote = linux_call ( LINUX_CALL_WRITE, file, letters + done, size - done );

		if ( wrote > 0 ) {

			done += wrote;

			continue;

		}

		if ( wrote != -LINUX_EAGAIN && wrote != -LINUX_EINTR )
			return false;

		int64_t left = until - clock_now ( );
		linux_poll wait;
		linux_time span = linux_span ( left > 0 ? left : 0 );

		wait.file = file;
		wait.wanted = LINUX_POLL_OUT;

		if ( left <= 0 || linux_call ( LINUX_CALL_PPOLL, &wait, 1, &span, nullptr, 8 ) <= 0 )
			return false;

	}

	return true;

}

#endif