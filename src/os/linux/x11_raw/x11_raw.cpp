#include "os/linux/x11_raw/x11_raw.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/essentials/basics/basics.h"

#if defined ( __linux__ )

bool os::x11_raw_start ( x11_link& link ) {

	stock::list < uint8_t > reply;
	int32_t size = stock::length ( X11_RAW_NAME );

	if ( link.raw.probed )
		return link.raw.major != 0;

	link.raw.probed = true;

	uint32_t sequence = x11_begin ( link, X11_QUERY_EXTENSION, 0, 2 + ( size + 3 ) / 4 );

	x11_put16 ( link.out, static_cast < uint32_t > ( size ) );
	x11_put16 ( link.out, 0 );
	x11_put_bytes ( link.out, X11_RAW_NAME, size );

	if ( !x11_reply ( link, sequence, reply ) || reply.count ( ) < 32 || reply [ 8 ] == 0 )
		return false;

	uint8_t major = reply [ 9 ];

	sequence = x11_begin ( link, major, X11_RAW_QUERY_VERSION, 2 );
	x11_put16 ( link.out, 2 );
	x11_put16 ( link.out, 2 );

	if ( !x11_reply ( link, sequence, reply ) || reply.count ( ) < 32 || x11_read16 ( reply.data ( ) + 8 ) < 2 || x11_read16 ( reply.data ( ) + 10 ) < 1 )
		return false;

	link.raw.major = major;

	return true;

}

bool os::x11_raw_hold ( x11_link& link, uint32_t window, int32_t x, int32_t y ) {

	stock::list < uint8_t > reply;

	if ( !x11_raw_start ( link ) )
		return false;

	x11_raw_axes ( link );
	link.raw.spot = x11_new_id ( link );
	x11_begin ( link, X11_CREATE_WINDOW, 0, 8 );
	x11_put32 ( link.out, link.raw.spot );
	x11_put32 ( link.out, window );
	x11_put16 ( link.out, static_cast < uint32_t > ( x ) );
	x11_put16 ( link.out, static_cast < uint32_t > ( y ) );
	x11_put16 ( link.out, 1 );
	x11_put16 ( link.out, 1 );
	x11_put16 ( link.out, 0 );
	x11_put16 ( link.out, X11_RAW_INPUT_ONLY );
	x11_put32 ( link.out, 0 );
	x11_put32 ( link.out, 0 );
	x11_begin ( link, X11_MAP_WINDOW, 0, 2 );
	x11_put32 ( link.out, link.raw.spot );

	uint32_t blank = x11_blank_cursor ( link );
	uint32_t sequence = x11_begin ( link, X11_GRAB_POINTER, 0, 6 );

	x11_put32 ( link.out, window );
	x11_put16 ( link.out, X11_EVENT_BUTTON_PRESS | X11_EVENT_BUTTON_RELEASE | X11_EVENT_POINTER_MOTION );
	x11_put8 ( link.out, 1 );
	x11_put8 ( link.out, 1 );
	x11_put32 ( link.out, link.raw.spot );
	x11_put32 ( link.out, blank );
	x11_put32 ( link.out, 0 );

	if ( !x11_reply ( link, sequence, reply ) || reply.count ( ) < 32 || reply [ 1 ] != 0 ) {

		x11_raw_free ( link );

		return false;

	}

	x11_raw_select ( link, true );

	return true;

}

void os::x11_raw_free ( x11_link& link ) {

	if ( link.raw.spot == 0 )
		return;

	x11_raw_select ( link, false );
	x11_begin ( link, X11_UNGRAB_POINTER, 0, 2 );
	x11_put32 ( link.out, 0 );
	x11_begin ( link, X11_DESTROY_WINDOW, 0, 2 );
	x11_put32 ( link.out, link.raw.spot );
	x11_flush ( link );
	link.raw.spot = 0;

}

void os::x11_raw_select ( x11_link& link, bool on ) {

	x11_begin ( link, link.raw.major, X11_RAW_SELECT_EVENTS, 5 );
	x11_put32 ( link.out, link.screen.root );
	x11_put16 ( link.out, 1 );
	x11_put16 ( link.out, 0 );
	x11_put16 ( link.out, X11_RAW_MASTERS );
	x11_put16 ( link.out, 1 );
	x11_put32 ( link.out, on ? 1u << X11_RAW_MOTION : 0u );
	x11_flush ( link );

}

void os::x11_raw_axes ( x11_link& link ) {

	stock::list < uint8_t > reply;
	uint32_t sequence = x11_begin ( link, link.raw.major, X11_RAW_QUERY_DEVICE, 2 );

	x11_put16 ( link.out, 0 );
	x11_put16 ( link.out, 0 );

	if ( x11_reply ( link, sequence, reply ) )
		x11_raw_axes_read ( reply.data ( ), reply.count ( ), link.raw.axes );

}

void os::x11_raw_axes_read ( const uint8_t* reply, int64_t size, stock::list < x11_axis >& out ) {

	out.clear ( );

	if ( size < 32 )
		return;

	int32_t devices = x11_read16 ( reply + 8 );
	int64_t at = 32;

	for ( int32_t d = 0; d < devices && at + X11_RAW_DEVICE_HEAD <= size; d++ ) {

		uint32_t source = x11_read16 ( reply + at );
		int32_t classes = x11_read16 ( reply + at + 6 );

		at += X11_RAW_DEVICE_HEAD + ( ( x11_read16 ( reply + at + 8 ) + 3 ) & ~3 );

		for ( int32_t c = 0; c < classes && at + 4 <= size; c++ ) {

			int64_t length = static_cast < int64_t > ( x11_read16 ( reply + at + 2 ) ) * 4;

			if ( length < 4 )
				return;

			if ( x11_read16 ( reply + at ) == X11_RAW_VALUATOR && length >= X11_RAW_VALUATOR_SIZE && at + length <= size && reply [ at + 40 ] == X11_RAW_ABSOLUTE ) {

				x11_axis made;

				made.source = source;
				made.number = x11_read16 ( reply + at + 6 );
				made.least = x11_raw_number ( reply + at + 12 );
				made.most = x11_raw_number ( reply + at + 20 );

				if ( made.number < 2 && made.most > made.least )
					out.push ( made );

			}

			at += length;

		}

	}

}

bool os::x11_raw_pack ( x11_link& link, const uint8_t* packet, int64_t size, uint8_t* event ) {

	if ( link.raw.spot == 0 || packet [ 1 ] != link.raw.major || x11_read16 ( packet + 8 ) != X11_RAW_MOTION )
		return false;

	const int32_t sides [ 2 ] = { link.screen.width, link.screen.height };
	double travel [ 2 ] = { };
	int32_t bits = x11_read16 ( packet + 22 ) * 32;
	int32_t given = 0;

	if ( 32 + bits / 8 > size )
		return false;

	for ( int32_t i = 0; i < bits; i++ )
		given += packet [ 32 + i / 8 ] >> i % 8 & 1;

	int64_t at = 32 + bits / 8 + static_cast < int64_t > ( given ) * 8;

	if ( at + static_cast < int64_t > ( given ) * 8 > size )
		return false;

	for ( int32_t i = 0; i < 2 && i < bits; i++ ) {

		if ( ( packet [ 32 ] >> i & 1 ) == 0 )
			continue;

		double value = x11_raw_number ( packet + at );

		at += 8;
		travel [ i ] = value;

		for ( x11_axis& axis : link.raw.axes ) {

			if ( axis.source != x11_read16 ( packet + 20 ) || axis.number != i )
				continue;

			travel [ i ] = axis.known ? ( value - axis.last ) * sides [ i ] / ( axis.most - axis.least ) : 0.0;
			axis.last = value;
			axis.known = true;

		}

	}

	stock::bytes_zero ( event, X11_EVENT_SIZE );
	stock::bytes_copy ( event, packet, 16 );
	stock::bytes_copy ( event + 16, travel, sizeof ( travel ) );

	return true;

}

double os::x11_raw_number ( const uint8_t* at ) {

	return static_cast < double > ( static_cast < int32_t > ( x11_read32 ( at ) ) ) + static_cast < double > ( x11_read32 ( at + 4 ) ) / 4294967296.0;

}

uint32_t os::x11_blank_cursor ( x11_link& link ) {

	if ( link.raw.blank != 0 )
		return link.raw.blank;

	uint32_t bits = x11_new_id ( link );
	uint32_t pen = x11_new_id ( link );

	link.raw.blank = x11_new_id ( link );
	x11_begin ( link, X11_CREATE_PIXMAP, 1, 4 );
	x11_put32 ( link.out, bits );
	x11_put32 ( link.out, link.screen.root );
	x11_put16 ( link.out, 1 );
	x11_put16 ( link.out, 1 );
	x11_begin ( link, X11_CREATE_GC, 0, 4 );
	x11_put32 ( link.out, pen );
	x11_put32 ( link.out, bits );
	x11_put32 ( link.out, 0 );
	x11_begin ( link, X11_FILL_RECTANGLES, 0, 5 );
	x11_put32 ( link.out, bits );
	x11_put32 ( link.out, pen );
	x11_put32 ( link.out, 0 );
	x11_put16 ( link.out, 1 );
	x11_put16 ( link.out, 1 );
	x11_begin ( link, X11_CREATE_CURSOR, 0, 8 );
	x11_put32 ( link.out, link.raw.blank );
	x11_put32 ( link.out, bits );
	x11_put32 ( link.out, bits );

	for ( int32_t i = 0; i < 4; i++ )
		x11_put32 ( link.out, 0 );

	x11_begin ( link, X11_FREE_GC, 0, 2 );
	x11_put32 ( link.out, pen );
	x11_begin ( link, X11_FREE_PIXMAP, 0, 2 );
	x11_put32 ( link.out, bits );

	return link.raw.blank;

}

#endif