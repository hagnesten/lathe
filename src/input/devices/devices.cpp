#include "input/devices/devices.h"
#include "os/window/window_input/window_input.h"
#include "stock/strings/text/text.h"
#include "stock/essentials/bits/bits.h"

void input::devices_sample ( const os::window* shown, const os::pad_readings& pads, int64_t now, device_frame& out ) {

	for ( int32_t i = 1; i < DEVICES_KEYS; i++ )
		out.keys [ i ] = shown && os::key_down ( shown, static_cast < os::key > ( i ) );

	for ( int32_t i = 0; i < DEVICES_MOUSE; i++ )
		out.mouse [ i ] = shown && os::mouse_down ( shown, static_cast < os::mouse_button > ( i ) );

	for ( const os::pad_report& one : pads.reports )
		devices_pad_reported ( one, one.time, out );

	for ( int32_t i = 0; i < DEVICES_PADS; i++ ) {

		os::pad_report ended = pads.latest [ i ];

		ended.seat = i;
		devices_pad_reported ( ended, now, out );

	}

}

void input::devices_pad_reported ( const os::pad_report& one, int64_t time, device_frame& out ) {

	devices_turn ( one.state, one.seat, time, out );
	devices_pad ( out.pads [ one.seat ], one.state, one.seat, time, out.changes );
	out.pads [ one.seat ] = one.state;
	out.connected [ one.seat ] = one.connected;
	out.families [ one.seat ] = one.family;

}

void input::devices_pad ( const os::pad_state& before, const os::pad_state& after, int32_t pad, int64_t now, change_log& log ) {

	device_change made;

	made.time = now;
	made.pad = pad;
	made.kind = change_kind::PAD_BUTTON;

	for ( uint64_t differ = before.buttons ^ after.buttons; differ != 0; differ &= differ - 1 ) {

		made.code = stock::trailing_zeros ( differ );
		made.down = os::pad_held ( after, static_cast < os::pad_button > ( made.code ) );
		stamps_add ( log, made );

	}

	made.kind = change_kind::PAD_AXIS;
	made.down = false;

	for ( made.code = 0; made.code < static_cast < int32_t > ( os::pad_axis::COUNT ); made.code++ ) {

		made.before = before.axes [ made.code ];
		made.after = after.axes [ made.code ];

		if ( made.before != made.after )
			stamps_add ( log, made );

	}

}

void input::devices_turn ( const os::pad_state& after, int32_t pad, int64_t now, device_frame& out ) {

	int64_t passed = now - out.turned_at [ pad ];
	double seconds = static_cast < double > ( passed ) / 1.0e9;
	device_change made;

	if ( passed <= 0 )
		return;

	out.turned_at [ pad ] = now;

	if ( passed > DEVICES_TURN_LONGEST )
		return;

	made.time = now;
	made.kind = change_kind::PAD_TURN;
	made.pad = pad;
	made.dx = static_cast < float > ( -after.gyro [ 1 ] * seconds );
	made.dy = static_cast < float > ( -after.gyro [ 0 ] * seconds );

	if ( made.dx != 0.0f || made.dy != 0.0f )
		stamps_add ( out.changes, made );

}

void input::devices_apply ( device_state& to, const device_change& one, bool forward ) {

	bool down = one.down == forward;

	if ( one.kind == change_kind::KEY && one.code > 0 && one.code < DEVICES_KEYS )
		to.keys [ one.code ] = down;
	else if ( one.kind == change_kind::MOUSE && one.code >= 0 && one.code < DEVICES_MOUSE )
		to.mouse [ one.code ] = down;
	else if ( one.kind == change_kind::PAD_BUTTON )
		os::pad_press ( to.pads [ one.pad ], static_cast < os::pad_button > ( one.code ), down );
	else if ( one.kind == change_kind::PAD_AXIS )
		os::pad_move ( to.pads [ one.pad ], static_cast < os::pad_axis > ( one.code ), forward ? one.after : one.before );
	else if ( one.kind == change_kind::GESTURE )
		to.touch.gestures [ one.code ] = down;
	else if ( one.kind == change_kind::GESTURE_AXIS )
		to.touch.spans [ one.code ] = forward ? one.after : one.before;
	else if ( one.kind == change_kind::SCREEN_PRESS )
		to.touch.presses [ one.code ] = down;
	else if ( one.kind == change_kind::SCREEN_AXIS )
		to.touch.sticks [ one.code ] = forward ? one.after : one.before;

}

os::key input::devices_key_named ( const char* name ) {

	stock::text wanted ( name ? name : "" );

	for ( int32_t i = 1; i < DEVICES_KEYS; i++ )
		if ( wanted == os::key_name ( static_cast < os::key > ( i ) ) )
			return static_cast < os::key > ( i );

	return os::key::NONE;

}

os::mouse_button input::devices_mouse_named ( const char* name ) {

	stock::text wanted ( name ? name : "" );

	for ( int32_t i = 0; i < DEVICES_MOUSE; i++ )
		if ( wanted == devices_mouse_name ( static_cast < os::mouse_button > ( i ) ) )
			return static_cast < os::mouse_button > ( i );

	return os::mouse_button::COUNT;

}

const char* input::devices_mouse_name ( os::mouse_button which ) {

	const char* names [ DEVICES_MOUSE ] = { "left", "right", "middle", "back", "forward" };
	int32_t at = static_cast < int32_t > ( which );

	return at >= 0 && at < DEVICES_MOUSE ? names [ at ] : "none";

}

int32_t input::devices_gesture_named ( const char* name ) {

	int32_t found = DEVICES_GESTURES - 1;

	while ( found >= 0 && !stock::equal ( devices_gesture_name ( found ), name ) )
		found--;

	return found;

}

const char* input::devices_gesture_name ( int32_t which ) {

	const char* names [ DEVICES_GESTURES ] = { "tap", "double_tap", "long_press", "swipe_left", "swipe_right", "swipe_up", "swipe_down" };

	return which >= 0 && which < DEVICES_GESTURES ? names [ which ] : "none";

}

int32_t input::devices_span_named ( const char* name ) {

	int32_t found = DEVICES_SPANS - 1;

	while ( found >= 0 && !stock::equal ( devices_span_name ( found ), name ) )
		found--;

	return found;

}

const char* input::devices_span_name ( int32_t which ) {

	const char* names [ DEVICES_SPANS ] = { "spread", "twist" };

	return which >= 0 && which < DEVICES_SPANS ? names [ which ] : "none";

}