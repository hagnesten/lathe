#include "os/devices/pads/pad_state/pad_state.h"
#include "stock/essentials/basics/basics.h"

const char* os::pad_button_name ( pad_button which ) {

	const char* names [ static_cast < int32_t > ( pad_button::EXTRA ) ] = { "south", "east", "west", "north", "left_shoulder", "right_shoulder", "left_trigger", "right_trigger", "select", "start", "home", "left_stick", "right_stick", "dpad_up", "dpad_down", "dpad_left", "dpad_right", "touchpad", "share", "mute", "paddle_1", "paddle_2", "paddle_3", "paddle_4" };
	const char* extras [ PAD_EXTRA_COUNT ] = { "extra_0", "extra_1", "extra_2", "extra_3", "extra_4", "extra_5", "extra_6", "extra_7", "extra_8", "extra_9", "extra_10", "extra_11", "extra_12", "extra_13", "extra_14", "extra_15", "extra_16", "extra_17", "extra_18", "extra_19", "extra_20", "extra_21", "extra_22", "extra_23", "extra_24", "extra_25", "extra_26", "extra_27", "extra_28", "extra_29", "extra_30", "extra_31" };
	int32_t at = static_cast < int32_t > ( which );

	if ( at >= 0 && at < static_cast < int32_t > ( pad_button::EXTRA ) )
		return names [ at ];

	if ( at >= static_cast < int32_t > ( pad_button::EXTRA ) && at < static_cast < int32_t > ( pad_button::COUNT ) )
		return extras [ at - static_cast < int32_t > ( pad_button::EXTRA ) ];

	return "none";

}

const char* os::pad_axis_name ( pad_axis which ) {

	const char* names [ static_cast < int32_t > ( pad_axis::COUNT ) ] = { "left_x", "left_y", "right_x", "right_y", "left_trigger", "right_trigger", "steer", "throttle", "brake", "clutch", "twist", "slider" };
	int32_t at = static_cast < int32_t > ( which );

	return at >= 0 && at < static_cast < int32_t > ( pad_axis::COUNT ) ? names [ at ] : "none";

}

const char* os::pad_kind_name ( pad_kind which ) {

	const char* names [ 8 ] = { "gamepad", "wheel", "flight_stick", "arcade_stick", "dance_pad", "guitar", "drums", "other" };
	int32_t at = static_cast < int32_t > ( which );

	return at >= 0 && at < 8 ? names [ at ] : "other";

}

const char* os::pad_family_name ( pad_family which ) {

	const char* names [ 7 ] = { "generic", "xinput", "dualshock", "dualsense", "switch_pro", "joycon_left", "joycon_right" };
	int32_t at = static_cast < int32_t > ( which );

	return at >= 0 && at < 7 ? names [ at ] : "generic";

}

const char* os::pad_link_name ( pad_link which ) {

	const char* names [ 3 ] = { "unknown", "wired", "wireless" };
	int32_t at = static_cast < int32_t > ( which );

	return at >= 0 && at < 3 ? names [ at ] : "unknown";

}

os::pad_button os::pad_button_named ( const char* name ) {

	if ( !name )
		return pad_button::NONE;

	for ( int32_t at = 0; at < static_cast < int32_t > ( pad_button::COUNT ); at++ )
		if ( stock::equal ( name, pad_button_name ( static_cast < pad_button > ( at ) ) ) )
			return static_cast < pad_button > ( at );

	return pad_button::NONE;

}

os::pad_axis os::pad_axis_named ( const char* name ) {

	if ( !name )
		return pad_axis::NONE;

	for ( int32_t at = 0; at < static_cast < int32_t > ( pad_axis::COUNT ); at++ )
		if ( stock::equal ( name, pad_axis_name ( static_cast < pad_axis > ( at ) ) ) )
			return static_cast < pad_axis > ( at );

	return pad_axis::NONE;

}

void os::pad_hat_press ( pad_state& state, int32_t direction ) {

	bool inside = direction >= 0 && direction <= 7;

	pad_press ( state, pad_button::DPAD_UP, inside && ( direction == 7 || direction <= 1 ) );
	pad_press ( state, pad_button::DPAD_RIGHT, inside && direction >= 1 && direction <= 3 );
	pad_press ( state, pad_button::DPAD_DOWN, inside && direction >= 3 && direction <= 5 );
	pad_press ( state, pad_button::DPAD_LEFT, inside && direction >= 5 && direction <= 7 );

}

int32_t os::pad_hat_direction ( const pad_state& state ) {

	bool up = pad_held ( state, pad_button::DPAD_UP );
	bool down = pad_held ( state, pad_button::DPAD_DOWN );
	bool left = pad_held ( state, pad_button::DPAD_LEFT );
	bool right = pad_held ( state, pad_button::DPAD_RIGHT );

	if ( up == down )
		up = down = false;

	if ( left == right )
		left = right = false;

	if ( up )
		return right ? 1 : left ? 7 : 0;

	if ( down )
		return right ? 3 : left ? 5 : 4;

	if ( right )
		return 2;

	if ( left )
		return 6;

	return PAD_HAT_CENTER;

}

float os::pad_stick ( int32_t value, int32_t least, int32_t most ) {

	if ( most <= least )
		return 0.0f;

	int64_t center = static_cast < int64_t > ( least ) + ( static_cast < int64_t > ( most ) - least + 1 ) / 2;
	int64_t at = stock::clamp ( static_cast < int64_t > ( value ), static_cast < int64_t > ( least ), static_cast < int64_t > ( most ) );

	if ( at < center )
		return static_cast < float > ( static_cast < double > ( at - center ) / static_cast < double > ( center - least ) );

	if ( most == center )
		return 0.0f;

	return static_cast < float > ( static_cast < double > ( at - center ) / static_cast < double > ( most - center ) );

}

float os::pad_fraction ( int32_t value, int32_t least, int32_t most ) {

	if ( most <= least )
		return 0.0f;

	int64_t at = stock::clamp ( static_cast < int64_t > ( value ), static_cast < int64_t > ( least ), static_cast < int64_t > ( most ) );

	return static_cast < float > ( static_cast < double > ( at - least ) / ( static_cast < double > ( most ) - least ) );

}

bool os::pad_same ( const pad_state& a, const pad_state& b ) {

	if ( a.buttons != b.buttons || a.battery != b.battery || a.charging != b.charging )
		return false;

	for ( int32_t i = 0; i < static_cast < int32_t > ( pad_axis::COUNT ); i++ )
		if ( a.axes [ i ] != b.axes [ i ] )
			return false;

	for ( int32_t i = 0; i < 3; i++ )
		if ( a.gyro [ i ] != b.gyro [ i ] || a.acceleration [ i ] != b.acceleration [ i ] )
			return false;

	for ( int32_t i = 0; i < PAD_TOUCH_COUNT; i++ )
		if ( a.touches [ i ].down != b.touches [ i ].down || a.touches [ i ].id != b.touches [ i ].id || a.touches [ i ].x != b.touches [ i ].x || a.touches [ i ].y != b.touches [ i ].y )
			return false;

	return true;

}