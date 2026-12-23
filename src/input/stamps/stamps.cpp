#include "input/stamps/stamps.h"

bool input::stamps_note ( change_log& log, const os::event& got ) {

	device_change made;

	made.time = got.time;

	if ( got.touched )
		return false;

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

	for ( int32_t i = 0; i < log.count && taken == 0; i++ )
		if ( stamps_merge ( log, i ) )
			taken = i + 1;

	if ( taken == 0 ) {

		taken = 1;
		log.lost++;

	}

	for ( int32_t i = taken; i < log.count; i++ )
		log.changes [ i - 1 ] = log.changes [ i ];

	log.count--;

}

bool input::stamps_merge ( change_log& log, int32_t at ) {

	const device_change& one = log.changes [ at ];

	if ( !stamps_flows ( one.kind ) )
		return false;

	for ( int32_t i = at + 1; i < log.count; i++ ) {

		device_change& next = log.changes [ i ];

		if ( !stamps_flows ( next.kind ) )
			return false;

		if ( next.kind != one.kind || next.code != one.code || next.pad != one.pad )
			continue;

		next.dx += one.dx;
		next.dy += one.dy;
		next.before = one.before;

		return true;

	}

	return false;

}

bool input::stamps_flows ( change_kind kind ) {

	return kind == change_kind::MOTION || kind == change_kind::PAD_AXIS || kind == change_kind::PAD_TURN || kind == change_kind::DRAG || kind == change_kind::GESTURE_AXIS || kind == change_kind::SCREEN_AXIS;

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