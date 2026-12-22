#include "input/stamps/stamps.h"

bool input::stamps_note ( change_log& log, const os::event& got ) {

	device_change made;

	made.time = got.time;

	if ( ( got.kind == os::event_kind::KEY_DOWN || got.kind == os::event_kind::KEY_UP ) && !got.repeat ) {

		made.kind = change_kind::KEY;
		made.code = static_cast < int32_t > ( got.pressed );
		made.down = got.kind == os::event_kind::KEY_DOWN;

	} else if ( got.kind == os::event_kind::MOUSE_DOWN || got.kind == os::event_kind::MOUSE_UP ) {

		made.kind = change_kind::MOUSE;
		made.code = static_cast < int32_t > ( got.button );
		made.down = got.kind == os::event_kind::MOUSE_DOWN;

	} else if ( got.kind == os::event_kind::MOUSE_MOTION ) {

		made.kind = change_kind::MOTION;
		made.dx = got.delta_x;
		made.dy = got.delta_y;

	} else {

		return false;

	}

	stamps_add ( log, made );

	return true;

}

void input::stamps_add ( change_log& log, const device_change& one ) {

	if ( log.count >= STAMPS_MOST )
		stamps_make_room ( log );

	int32_t at = log.count;

	while ( at > 0 && log.changes [ at - 1 ].time > one.time ) {

		log.changes [ at ] = log.changes [ at - 1 ];
		at--;

	}

	log.changes [ at ] = one;
	log.count++;

}

void input::stamps_make_room ( change_log& log ) {

	int32_t taken = 0;

	for ( int32_t i = 0; i + 1 < log.count && taken == 0; i++ )
		if ( log.changes [ i ].kind == change_kind::MOTION && log.changes [ i + 1 ].kind == change_kind::MOTION )
			taken = i + 1;

	if ( taken > 0 ) {

		log.changes [ taken ].dx += log.changes [ taken - 1 ].dx;
		log.changes [ taken ].dy += log.changes [ taken - 1 ].dy;

	} else {

		taken = 1;
		log.lost++;

	}

	for ( int32_t i = taken; i < log.count; i++ )
		log.changes [ i - 1 ] = log.changes [ i ];

	log.count--;

}

void input::stamps_prune ( change_log& log, int64_t before ) {

	int32_t kept = 0;

	log.lost = 0;

	for ( int32_t i = 0; i < log.count; i++ )
		if ( log.changes [ i ].time >= before )
			log.changes [ kept++ ] = log.changes [ i ];

	log.count = kept;

}

void input::stamps_window ( change_log& log, int64_t start, int64_t length ) {

	log.window_start = start;
	log.window_length = length;

}