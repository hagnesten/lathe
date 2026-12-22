#include "os/linux/x11_selection/x11_selection.h"
#include "os/time/clock/clock.h"
#include "stock/strings/utf/utf.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/essentials/basics/basics.h"

#if defined ( __linux__ )

bool os::x11_fixes_start ( x11_link& link ) {

	stock::list < uint8_t > reply;
	int32_t size = stock::length ( X11_FIXES_NAME );

	if ( link.fixes_probed )
		return link.fixes_major != 0;

	link.fixes_probed = true;

	uint32_t sequence = x11_begin ( link, X11_QUERY_EXTENSION, 0, 2 + ( size + 3 ) / 4 );

	x11_put16 ( link.out, static_cast < uint32_t > ( size ) );
	x11_put16 ( link.out, 0 );
	x11_put_bytes ( link.out, X11_FIXES_NAME, size );

	if ( !x11_reply ( link, sequence, reply ) || reply.count ( ) < 32 || reply [ 8 ] == 0 )
		return false;

	uint8_t major = reply [ 9 ];
	uint8_t event = reply [ 10 ];

	sequence = x11_begin ( link, major, X11_FIXES_QUERY_VERSION, 3 );
	x11_put32 ( link.out, 5 );
	x11_put32 ( link.out, 0 );

	if ( !x11_reply ( link, sequence, reply ) || reply.count ( ) < 32 || x11_read32 ( reply.data ( ) + 8 ) < 1 )
		return false;

	link.fixes_major = major;
	link.fixes_event = event;

	return true;

}

void os::x11_fixes_watch ( x11_link& link, uint32_t window, uint32_t selection, bool watching ) {

	if ( window == 0 || selection == 0 || !x11_fixes_start ( link ) )
		return;

	x11_begin ( link, link.fixes_major, X11_FIXES_SELECT_SELECTION_INPUT, 4 );
	x11_put32 ( link.out, window );
	x11_put32 ( link.out, selection );
	x11_put32 ( link.out, watching ? X11_FIXES_SELECTION_MASK : 0u );
	x11_selection_owner ( link, selection );

}

bool os::x11_fixes_event ( const x11_link& link, const uint8_t* event ) {

	return link.fixes_major != 0 && link.fixes_event != 0 && ( event [ 0 ] & 0x7Fu ) == link.fixes_event;

}

uint32_t os::x11_selection_owner ( x11_link& link, uint32_t selection ) {

	stock::list < uint8_t > reply;
	uint32_t sequence = x11_begin ( link, X11_GET_SELECTION_OWNER, 0, 2 );

	x11_put32 ( link.out, selection );

	if ( !x11_reply ( link, sequence, reply ) || reply.count ( ) < 12 )
		return 0;

	return x11_read32 ( reply.data ( ) + 8 );

}

void os::x11_selection_own ( x11_link& link, uint32_t window, uint32_t selection ) {

	x11_begin ( link, X11_SET_SELECTION_OWNER, 0, 4 );
	x11_put32 ( link.out, window );
	x11_put32 ( link.out, selection );
	x11_put32 ( link.out, 0 );
	x11_flush ( link );

}

bool os::x11_selection_fetch ( x11_link& link, uint32_t window, uint32_t selection, stock::text& out ) {

	stock::list < uint8_t > got;
	uint32_t kind = 0;

	out = stock::text ( );

	if ( !x11_selection_convert ( link, window, selection, link.utf8, got, kind ) && !x11_selection_convert ( link, window, selection, X11_ATOM_STRING, got, kind ) )
		return false;

	while ( !got.empty ( ) && got.back ( ) == 0 )
		got.pop ( );

	if ( kind == X11_ATOM_STRING )
		x11_latin_to_utf8 ( got.data ( ), got.count ( ), out );
	else
		out = stock::text ( reinterpret_cast < const char* > ( got.data ( ) ), got.count ( ) );

	return true;

}

bool os::x11_selection_convert ( x11_link& link, uint32_t window, uint32_t selection, uint32_t target, stock::list < uint8_t >& out, uint32_t& kind ) {

	return x11_selection_convert_at ( link, window, selection, target, 0, out, kind );

}

bool os::x11_selection_convert_at ( x11_link& link, uint32_t window, uint32_t selection, uint32_t target, uint32_t time, stock::list < uint8_t >& out, uint32_t& kind ) {

	uint8_t notice [ X11_EVENT_SIZE ] = { };

	out.clear ( );
	kind = 0;
	x11_read ( link, 0 );

	while ( x11_take_event ( link, X11_SELECTION_NOTIFY, window, notice, 0 ) )
		continue;

	x11_begin ( link, X11_CONVERT_SELECTION, 0, 6 );
	x11_put32 ( link.out, window );
	x11_put32 ( link.out, selection );
	x11_put32 ( link.out, target );
	x11_put32 ( link.out, link.pasted );
	x11_put32 ( link.out, time );

	int64_t patient = clock_now ( ) + link.patience;

	do {

		if ( !x11_take_event ( link, X11_SELECTION_NOTIFY, window, notice, patient - clock_now ( ) ) )
			return false;

	} while ( x11_read32 ( notice + 12 ) != selection || x11_read32 ( notice + 16 ) != target );

	if ( x11_read32 ( notice + 20 ) == 0 )
		return false;

	if ( !x11_property_take ( link, window, link.pasted, out, kind ) )
		return false;

	if ( kind != link.incremental )
		return true;

	stock::list < uint8_t > chunk;
	int64_t until = clock_now ( ) + X11_TRANSFER_SPAN;

	out.clear ( );
	kind = 0;

	for ( ;; ) {

		int64_t left = until - clock_now ( );
		uint32_t part = 0;

		if ( left <= 0 || !x11_property_wait ( link, window, link.pasted, X11_PROPERTY_NEW, left ) )
			return false;

		if ( !x11_property_take ( link, window, link.pasted, chunk, part ) )
			continue;

		if ( chunk.empty ( ) )
			return kind != 0;

		if ( out.count ( ) + chunk.count ( ) > X11_PASTE_MOST )
			return false;

		kind = part;
		out.add ( chunk.data ( ), chunk.count ( ) );
		until = clock_now ( ) + X11_TRANSFER_SPAN;

	}

}

bool os::x11_property_take ( x11_link& link, uint32_t window, uint32_t property, stock::list < uint8_t >& value, uint32_t& kind ) {

	uint32_t offset = 0;

	value.clear ( );
	kind = 0;

	for ( ;; ) {

		stock::list < uint8_t > reply;
		uint32_t sequence = x11_begin ( link, X11_GET_PROPERTY, 1, 6 );

		x11_put32 ( link.out, window );
		x11_put32 ( link.out, property );
		x11_put32 ( link.out, 0 );
		x11_put32 ( link.out, offset );
		x11_put32 ( link.out, X11_PROPERTY_WORDS );

		if ( !x11_reply ( link, sequence, reply ) || reply.count ( ) < 32 || reply [ 1 ] == 0 )
			return false;

		int64_t bytes = static_cast < int64_t > ( x11_read32 ( reply.data ( ) + 16 ) ) * ( reply [ 1 ] / 8 );
		uint32_t after = x11_read32 ( reply.data ( ) + 12 );

		kind = x11_read32 ( reply.data ( ) + 8 );

		if ( bytes > reply.count ( ) - 32 || value.count ( ) + bytes > X11_PASTE_MOST )
			return false;

		value.add ( reply.data ( ) + 32, static_cast < int32_t > ( bytes ) );

		if ( after == 0 )
			return true;

		offset += static_cast < uint32_t > ( bytes / 4 );

	}

}

bool os::x11_property_wait ( x11_link& link, uint32_t window, uint32_t property, uint8_t state, int64_t nanoseconds ) {

	int64_t until = clock_now ( ) + nanoseconds;

	if ( !x11_flush ( link ) )
		return false;

	for ( ;; ) {

		for ( int32_t at = link.events_at; at + X11_EVENT_SIZE <= link.events.count ( ); at += X11_EVENT_SIZE ) {

			const uint8_t* each = link.events.data ( ) + at;

			if ( ( each [ 0 ] & 0x7Fu ) != X11_PROPERTY_NOTIFY || x11_read32 ( each + 4 ) != window || x11_read32 ( each + 8 ) != property || each [ 16 ] != state )
				continue;

			stock::bytes_move ( link.events.data ( ) + at, link.events.data ( ) + at + X11_EVENT_SIZE, link.events.count ( ) - at - X11_EVENT_SIZE );
			link.events.cut ( link.events.count ( ) - X11_EVENT_SIZE );

			return true;

		}

		int64_t left = until - clock_now ( );

		if ( left <= 0 || !x11_read ( link, left ) )
			return false;

	}

}

void os::x11_selection_answer ( x11_link& link, const uint8_t* request, const char* letters, int64_t size ) {

	uint8_t notice [ X11_EVENT_SIZE ] = { };
	uint32_t requestor = x11_read32 ( request + 12 );
	uint32_t selection = x11_read32 ( request + 16 );
	uint32_t target = x11_read32 ( request + 20 );
	uint32_t property = x11_read32 ( request + 24 );
	bool wide = target == link.utf8 || target == link.text || target == link.plain_utf8 || target == link.plain;

	if ( property == 0 )
		property = target;

	if ( target == link.targets ) {

		uint32_t offered [ 6 ] = { link.targets, link.utf8, link.plain_utf8, link.plain, X11_ATOM_STRING, link.text };

		x11_change_property ( link, requestor, property, X11_ATOM_ATOM, 32, offered, 6 );

	} else if ( letters && size >= 0 && size < 0x7FFFFFFFll && ( wide || target == X11_ATOM_STRING ) ) {

		stock::list < char > words;
		uint32_t kind = target == link.text ? link.utf8 : target;

		if ( wide )
			words.add ( letters, static_cast < int32_t > ( size ) );
		else
			x11_utf8_to_latin ( letters, size, words );

		for ( int32_t i = link.transfers.count ( ) - 1; i >= 0; i-- )
			if ( link.transfers [ i ].requestor == requestor && link.transfers [ i ].property == property )
				link.transfers.remove ( i );

		if ( words.count ( ) + X11_PROPERTY_HEAD <= link.request_most ) {

			x11_change_property ( link, requestor, property, kind, 8, words.data ( ), words.count ( ) );

		} else {

			x11_transfer made;
			uint32_t total = static_cast < uint32_t > ( words.count ( ) );

			made.requestor = requestor;
			made.property = property;
			made.kind = kind;
			made.until = clock_now ( ) + X11_TRANSFER_SPAN;
			made.words = stock::move ( words );
			x11_watch ( link, requestor, X11_EVENT_PROPERTY );
			x11_change_property ( link, requestor, property, link.incremental, 32, &total, 1 );
			link.transfers.push ( stock::move ( made ) );

		}

	} else {

		property = 0;

	}

	notice [ 0 ] = X11_SELECTION_NOTIFY;
	stock::bytes_copy ( notice + 4, request + 4, 4 );
	stock::bytes_copy ( notice + 8, request + 12, 4 );
	stock::bytes_copy ( notice + 12, &selection, 4 );
	stock::bytes_copy ( notice + 16, &target, 4 );
	stock::bytes_copy ( notice + 20, &property, 4 );
	x11_send_event ( link, requestor, notice );
	x11_flush ( link );

}

bool os::x11_selection_step ( x11_link& link, const uint8_t* event ) {

	if ( ( event [ 0 ] & 0x7Fu ) != X11_PROPERTY_NOTIFY || event [ 16 ] != X11_PROPERTY_DELETED || link.transfers.empty ( ) )
		return false;

	uint32_t window = x11_read32 ( event + 4 );
	uint32_t property = x11_read32 ( event + 8 );
	int64_t now = clock_now ( );
	int64_t most = stock::min < int64_t > ( X11_INCR_CHUNK, link.request_most - X11_PROPERTY_HEAD );

	for ( int32_t i = link.transfers.count ( ) - 1; i >= 0; i-- ) {

		x11_transfer& one = link.transfers [ i ];

		if ( one.requestor != window || one.property != property ) {

			if ( now > one.until )
				link.transfers.remove ( i );

			continue;

		}

		int64_t chunk = stock::min < int64_t > ( one.words.count ( ) - one.at, most );

		x11_change_property ( link, one.requestor, one.property, one.kind, 8, one.words.data ( ) + one.at, static_cast < int32_t > ( chunk ) );
		one.at += chunk;
		one.until = now + X11_TRANSFER_SPAN;

		if ( chunk == 0 ) {

			x11_watch ( link, window, 0 );
			link.transfers.remove ( i );

		}

		x11_flush ( link );

		return true;

	}

	return false;

}

void os::x11_watch ( x11_link& link, uint32_t window, uint32_t mask ) {

	x11_begin ( link, X11_CHANGE_ATTRIBUTES, 0, 4 );
	x11_put32 ( link.out, window );
	x11_put32 ( link.out, X11_WINDOW_EVENT_MASK );
	x11_put32 ( link.out, mask );

}

void os::x11_latin_to_utf8 ( const uint8_t* bytes, int32_t size, stock::text& out ) {

	stock::list < char > made;

	for ( int32_t i = 0; i < size; i++ ) {

		char letters [ 4 ] = { };

		made.add ( letters, stock::utf8_write ( bytes [ i ], letters ) );

	}

	out = stock::text ( made.data ( ), made.count ( ) );

}

void os::x11_utf8_to_latin ( const char* letters, int64_t size, stock::list < char >& out ) {

	out.clear ( );

	for ( int64_t i = 0; i < size; ) {

		uint32_t code = 0;

		i += stock::utf8_read ( letters + i, static_cast < int32_t > ( stock::min < int64_t > ( size - i, 8 ) ), code );
		out.push ( code <= 0xFFu ? static_cast < char > ( code ) : '?' );

	}

}

#endif