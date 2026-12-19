#include "os/linux/x11_randr/x11_randr.h"
#include "os/process/environment/environment.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/essentials/basics/basics.h"

#if defined ( __linux__ )

bool os::x11_randr_start ( x11_link& link ) {

	stock::list < uint8_t > reply;
	int32_t size = stock::length ( X11_RANDR_NAME );

	if ( link.randr_probed )
		return link.randr_major != 0;

	link.randr_probed = true;

	uint32_t sequence = x11_begin ( link, X11_QUERY_EXTENSION, 0, 2 + ( size + 3 ) / 4 );

	x11_put16 ( link.out, static_cast < uint32_t > ( size ) );
	x11_put16 ( link.out, 0 );
	x11_put_bytes ( link.out, X11_RANDR_NAME, size );

	if ( !x11_reply ( link, sequence, reply ) || reply.count ( ) < 32 || reply [ 8 ] == 0 )
		return false;

	uint8_t major = reply [ 9 ];
	uint8_t event = reply [ 10 ];

	sequence = x11_begin ( link, major, X11_RANDR_QUERY_VERSION, 3 );
	x11_put32 ( link.out, 1 );
	x11_put32 ( link.out, 5 );

	if ( !x11_reply ( link, sequence, reply ) || reply.count ( ) < 32 || x11_read32 ( reply.data ( ) + 8 ) != 1 || x11_read32 ( reply.data ( ) + 12 ) < 2 )
		return false;

	link.randr_major = major;
	link.randr_event = event;
	link.randr_minor = x11_read32 ( reply.data ( ) + 12 );

	return true;

}

void os::x11_randr_watch ( x11_link& link ) {

	if ( !x11_randr_start ( link ) )
		return;

	x11_begin ( link, link.randr_major, X11_RANDR_SELECT_INPUT, 3 );
	x11_put32 ( link.out, link.screen.root );
	x11_put16 ( link.out, X11_RANDR_WATCH );
	x11_put16 ( link.out, 0 );
	x11_flush ( link );

}

bool os::x11_randr_event ( const x11_link& link, const uint8_t* event ) {

	uint8_t code = event [ 0 ] & 0x7Fu;

	return link.randr_major != 0 && link.randr_event != 0 && ( code == link.randr_event || code == link.randr_event + 1 );

}

bool os::x11_randr_crtcs ( x11_link& link, stock::list < x11_crtc >& out ) {

	stock::list < uint8_t > resources;
	stock::list < uint8_t > reply;

	out.clear ( );

	if ( !x11_randr_start ( link ) )
		return false;

	uint32_t sequence = x11_begin ( link, link.randr_major, X11_RANDR_GET_RESOURCES_CURRENT, 2 );

	x11_put32 ( link.out, link.screen.root );

	if ( !x11_reply ( link, sequence, resources ) || resources.count ( ) < 32 )
		return false;

	uint32_t stamp = x11_read32 ( resources.data ( ) + 12 );
	int32_t crtcs = x11_read16 ( resources.data ( ) + 16 );
	int32_t outputs = x11_read16 ( resources.data ( ) + 18 );
	int32_t modes = x11_read16 ( resources.data ( ) + 20 );
	int64_t mode_at = 32 + static_cast < int64_t > ( crtcs + outputs ) * 4;

	if ( mode_at + static_cast < int64_t > ( modes ) * X11_RANDR_MODE_SIZE > resources.count ( ) )
		return false;

	for ( int32_t i = 0; i < crtcs; i++ ) {

		x11_crtc made;

		made.id = x11_read32 ( resources.data ( ) + 32 + i * 4 );
		sequence = x11_begin ( link, link.randr_major, X11_RANDR_GET_CRTC_INFO, 3 );
		x11_put32 ( link.out, made.id );
		x11_put32 ( link.out, stamp );

		if ( !x11_reply ( link, sequence, reply ) || reply.count ( ) < 32 || reply [ 1 ] != 0 )
			continue;

		made.x = static_cast < int16_t > ( x11_read16 ( reply.data ( ) + 12 ) );
		made.y = static_cast < int16_t > ( x11_read16 ( reply.data ( ) + 14 ) );
		made.width = x11_read16 ( reply.data ( ) + 16 );
		made.height = x11_read16 ( reply.data ( ) + 18 );
		made.mode = x11_read32 ( reply.data ( ) + 20 );

		if ( made.mode == 0 || made.width <= 0 || made.height <= 0 )
			continue;

		if ( x11_read16 ( reply.data ( ) + 28 ) > 0 && reply.count ( ) >= 36 )
			made.output = x11_read32 ( reply.data ( ) + 32 );

		made.refresh = x11_mode_refresh ( resources.data ( ) + mode_at, modes, made.mode );
		out.push ( made );

	}

	return true;

}

bool os::x11_randr_list ( x11_link& link, const stock::list < x11_crtc >& crtcs, stock::list < monitor >& out ) {

	stock::list < uint8_t > reply;

	out.clear ( );

	if ( link.randr_major == 0 )
		return false;

	if ( link.randr_minor >= 5 ) {

		uint32_t sequence = x11_begin ( link, link.randr_major, X11_RANDR_GET_MONITORS, 3 );

		x11_put32 ( link.out, link.screen.root );
		x11_put8 ( link.out, 1 );
		x11_put8 ( link.out, 0 );
		x11_put16 ( link.out, 0 );

		if ( !x11_reply ( link, sequence, reply ) || reply.count ( ) < 32 )
			return false;

		int64_t count = x11_read32 ( reply.data ( ) + 12 );
		int64_t at = 32;
		stock::list < uint32_t > names;

		for ( int64_t i = 0; i < count && at + X11_RANDR_MONITOR_HEAD <= reply.count ( ); i++ ) {

			const uint8_t* each = reply.data ( ) + at;
			monitor made;

			made.id = X11_MONITOR_ID | x11_read32 ( each );
			made.primary = each [ 4 ] != 0;
			made.x = static_cast < int16_t > ( x11_read16 ( each + 8 ) );
			made.y = static_cast < int16_t > ( x11_read16 ( each + 10 ) );
			made.width = x11_read16 ( each + 12 );
			made.height = x11_read16 ( each + 14 );
			names.push ( x11_read32 ( each ) );
			at += X11_RANDR_MONITOR_HEAD + static_cast < int64_t > ( x11_read16 ( each + 6 ) ) * 4;

			if ( made.width > 0 && made.height > 0 )
				out.push ( made );
			else
				names.pop ( );

		}

		for ( int32_t i = 0; i < out.count ( ); i++ ) {

			stock::text name = x11_atom_name ( link, names [ i ] );
			int32_t size = 0;

			while ( size < name.size ( ) && name [ size ] != 0 )
				size++;

			monitor_name ( out [ i ], name.get ( ), size );

			if ( size > 0 )
				out [ i ].id = X11_MONITOR_ID | x11_name_key ( name.get ( ), size );

		}

		return !out.empty ( );

	}

	uint32_t primary = 0;
	uint32_t sequence = x11_begin ( link, link.randr_major, X11_RANDR_GET_OUTPUT_PRIMARY, 2 );

	x11_put32 ( link.out, link.screen.root );

	if ( x11_reply ( link, sequence, reply ) && reply.count ( ) >= 12 )
		primary = x11_read32 ( reply.data ( ) + 8 );

	for ( const x11_crtc& one : crtcs ) {

		monitor made;
		stock::text name = x11_output_name ( link, one.output );

		made.id = X11_MONITOR_ID | ( name.empty ( ) ? one.id : x11_name_key ( name.get ( ), name.size ( ) ) );
		made.primary = one.output != 0 && one.output == primary;
		made.x = one.x;
		made.y = one.y;
		made.width = one.width;
		made.height = one.height;
		monitor_name ( made, name.get ( ), name.size ( ) );
		out.push ( made );

	}

	return !out.empty ( );

}

void os::x11_monitors ( x11_link& link, int32_t dpi, stock::list < monitor >& out ) {

	stock::list < x11_crtc > crtcs;
	int32_t area [ 4 ] = { };
	float scale = static_cast < float > ( dpi > 0 ? dpi : 96 ) / 96.0f;

	out.clear ( );
	x11_randr_crtcs ( link, crtcs );

	if ( !x11_randr_list ( link, crtcs, out ) ) {

		monitor made;

		made.id = X11_MONITOR_SCREEN;
		made.width = link.screen.width;
		made.height = link.screen.height;
		made.primary = true;
		monitor_name ( made, "X screen", 8 );
		out.push ( made );

	}

	bool worked = x11_work_area ( link, area );

	for ( int32_t i = 0; i < out.count ( ); i++ ) {

		monitor& one = out [ i ];
		int64_t best = 0;

		for ( const x11_crtc& crtc : crtcs ) {

			int64_t shared = monitors_overlap ( one, crtc.x, crtc.y, crtc.width, crtc.height );

			if ( shared > best ) {

				best = shared;
				one.refresh = crtc.refresh;

			}

		}

		one.work_x = one.x;
		one.work_y = one.y;
		one.work_width = one.width;
		one.work_height = one.height;

		if ( worked )
			monitors_clip_work ( one, area );

		one.scale = x11_monitor_scale ( one.name, i, scale );

	}

	monitors_order ( out );

}

stock::text os::x11_atom_name ( x11_link& link, uint32_t atom ) {

	stock::list < uint8_t > reply;

	if ( atom == 0 )
		return stock::text ( );

	uint32_t sequence = x11_begin ( link, X11_GET_ATOM_NAME, 0, 2 );

	x11_put32 ( link.out, atom );

	if ( !x11_reply ( link, sequence, reply ) || reply.count ( ) < 32 )
		return stock::text ( );

	int32_t size = x11_read16 ( reply.data ( ) + 8 );

	if ( 32 + size > reply.count ( ) )
		return stock::text ( );

	return stock::text ( reinterpret_cast < const char* > ( reply.data ( ) + 32 ), size );

}

stock::text os::x11_output_name ( x11_link& link, uint32_t output ) {

	stock::list < uint8_t > reply;

	if ( output == 0 || link.randr_major == 0 )
		return stock::text ( );

	uint32_t sequence = x11_begin ( link, link.randr_major, X11_RANDR_GET_OUTPUT_INFO, 3 );

	x11_put32 ( link.out, output );
	x11_put32 ( link.out, 0 );

	if ( !x11_reply ( link, sequence, reply ) || reply.count ( ) < 36 )
		return stock::text ( );

	int64_t at = 36 + ( static_cast < int64_t > ( x11_read16 ( reply.data ( ) + 26 ) ) + x11_read16 ( reply.data ( ) + 28 ) + x11_read16 ( reply.data ( ) + 32 ) ) * 4;
	int32_t size = x11_read16 ( reply.data ( ) + 34 );

	if ( at + size > reply.count ( ) )
		return stock::text ( );

	return stock::text ( reinterpret_cast < const char* > ( reply.data ( ) + at ), size );

}

bool os::x11_work_area ( x11_link& link, int32_t* area ) {

	stock::list < uint8_t > value;
	uint32_t desktop = 0;
	uint32_t current = x11_atom ( link, "_NET_CURRENT_DESKTOP" );
	uint32_t whole = x11_atom ( link, "_NET_WORKAREA" );

	if ( current != 0 && x11_get_property ( link, link.screen.root, current, X11_ATOM_CARDINAL, value ) && value.count ( ) >= 4 )
		desktop = x11_read32 ( value.data ( ) );

	if ( whole == 0 || !x11_get_property ( link, link.screen.root, whole, X11_ATOM_CARDINAL, value ) || value.count ( ) < 16 )
		return false;

	if ( static_cast < int64_t > ( desktop + 1 ) * 16 > value.count ( ) )
		desktop = 0;

	for ( int32_t i = 0; i < 4; i++ )
		area [ i ] = static_cast < int32_t > ( x11_read32 ( value.data ( ) + desktop * 16 + i * 4 ) );

	return area [ 2 ] > 0 && area [ 3 ] > 0;

}

float os::x11_monitor_scale ( const char* name, int32_t index, float fallback ) {

	stock::text factors;
	int32_t place = 0;
	int32_t start = 0;

	if ( !environment_get ( X11_SCALE_FACTORS, factors ) || factors.empty ( ) )
		return fallback;

	for ( int32_t at = 0; at <= factors.size ( ); at++ ) {

		if ( at < factors.size ( ) && factors [ at ] != ';' && factors [ at ] != ',' )
			continue;

		int32_t equal = -1;

		for ( int32_t i = start; i < at; i++ )
			if ( factors [ i ] == '=' )
				equal = i;

		float value = x11_scale_number ( factors, equal >= 0 ? equal + 1 : start, at );
		bool named = equal >= 0 && name && equal - start == stock::length ( name ) && stock::bytes_equal ( factors.get ( ) + start, name, equal - start );

		if ( at > start && value > 0.0f && ( named || ( equal < 0 && place == index ) ) )
			return value;

		place += at > start && equal < 0 ? 1 : 0;
		start = at + 1;

	}

	return fallback;

}

float os::x11_scale_number ( const stock::text& words, int32_t from, int32_t to ) {

	double whole = 0.0;
	double part = 0.0;
	double step = 1.0;
	bool dot = false;
	bool digits = false;

	for ( int32_t i = from; i < to; i++ ) {

		char letter = words [ i ];

		if ( letter == '.' && !dot ) {

			dot = true;

			continue;

		}

		if ( letter < '0' || letter > '9' )
			return 0.0f;

		digits = true;

		if ( dot ) {

			step /= 10.0;
			part += static_cast < double > ( letter - '0' ) * step;

		} else {

			whole = whole * 10.0 + static_cast < double > ( letter - '0' );

		}

	}

	double value = whole + part;

	return digits && value >= 0.25 && value <= 8.0 ? static_cast < float > ( value ) : 0.0f;

}

uint32_t os::x11_name_key ( const char* name, int32_t size ) {

	uint32_t made = 2166136261u;

	for ( int32_t i = 0; i < size; i++ )
		made = ( made ^ static_cast < uint8_t > ( name [ i ] ) ) * 16777619u;

	return made != 0 ? made : 1u;

}

float os::x11_mode_refresh ( const uint8_t* modes, int32_t count, uint32_t mode ) {

	for ( int32_t i = 0; i < count; i++ ) {

		const uint8_t* each = modes + i * X11_RANDR_MODE_SIZE;

		if ( x11_read32 ( each ) != mode )
			continue;

		double clock = static_cast < double > ( x11_read32 ( each + 8 ) );
		double lines = static_cast < double > ( x11_read16 ( each + 24 ) );
		double columns = static_cast < double > ( x11_read16 ( each + 16 ) );
		uint32_t flags = x11_read32 ( each + 28 );

		if ( ( flags & X11_RANDR_INTERLACE ) != 0 )
			lines /= 2.0;

		if ( ( flags & X11_RANDR_DOUBLE_SCAN ) != 0 )
			lines *= 2.0;

		return clock > 0.0 && lines > 0.0 && columns > 0.0 ? static_cast < float > ( clock / ( lines * columns ) ) : 0.0f;

	}

	return 0.0f;

}

#endif