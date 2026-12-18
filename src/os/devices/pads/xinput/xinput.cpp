#include "os/devices/pads/xinput/xinput.h"
#include "stock/essentials/basics/basics.h"
#include "stock/math/scalar/scalar.h"

void os::xinput_read ( const xinput_gamepad& raw, pad_kind kind, pad_state& state ) {

	const uint16_t bits [ 14 ] = { XINPUT_A, XINPUT_B, XINPUT_X, XINPUT_Y, XINPUT_LEFT_SHOULDER, XINPUT_RIGHT_SHOULDER, XINPUT_BACK, XINPUT_START, XINPUT_LEFT_THUMB, XINPUT_RIGHT_THUMB, XINPUT_DPAD_UP, XINPUT_DPAD_DOWN, XINPUT_DPAD_LEFT, XINPUT_DPAD_RIGHT };
	const pad_button buttons [ 14 ] = { pad_button::SOUTH, pad_button::EAST, pad_button::WEST, pad_button::NORTH, pad_button::LEFT_SHOULDER, pad_button::RIGHT_SHOULDER, pad_button::SELECT, pad_button::START, pad_button::LEFT_STICK, pad_button::RIGHT_STICK, pad_button::DPAD_UP, pad_button::DPAD_DOWN, pad_button::DPAD_LEFT, pad_button::DPAD_RIGHT };
	float battery = state.battery;
	bool charging = state.charging;

	state = pad_state ( );
	state.battery = battery;
	state.charging = charging;

	for ( int32_t i = 0; i < 14; i++ )
		pad_press ( state, buttons [ i ], ( raw.buttons & bits [ i ] ) != 0 );

	pad_press ( state, pad_button::LEFT_TRIGGER, raw.left_trigger > XINPUT_TRIGGER_THRESHOLD );
	pad_press ( state, pad_button::RIGHT_TRIGGER, raw.right_trigger > XINPUT_TRIGGER_THRESHOLD );
	pad_move ( state, pad_axis::LEFT_X, pad_stick ( raw.left_x, -32768, 32767 ) );
	pad_move ( state, pad_axis::LEFT_Y, pad_stick ( raw.left_y, -32768, 32767 ) );
	pad_move ( state, pad_axis::RIGHT_X, pad_stick ( raw.right_x, -32768, 32767 ) );
	pad_move ( state, pad_axis::RIGHT_Y, pad_stick ( raw.right_y, -32768, 32767 ) );
	pad_move ( state, pad_axis::LEFT_TRIGGER, pad_fraction ( raw.left_trigger, 0, 255 ) );
	pad_move ( state, pad_axis::RIGHT_TRIGGER, pad_fraction ( raw.right_trigger, 0, 255 ) );

	if ( kind == pad_kind::WHEEL ) {

		pad_move ( state, pad_axis::STEER, pad_value ( state, pad_axis::LEFT_X ) );
		pad_move ( state, pad_axis::THROTTLE, pad_value ( state, pad_axis::RIGHT_TRIGGER ) );
		pad_move ( state, pad_axis::BRAKE, pad_value ( state, pad_axis::LEFT_TRIGGER ) );

	}

}

os::pad_kind os::xinput_kind ( uint8_t subtype ) {

	switch ( subtype ) {

		case XINPUT_SUBTYPE_UNKNOWN:
		case XINPUT_SUBTYPE_GAMEPAD:
		case XINPUT_SUBTYPE_ARCADE_PAD:
			return pad_kind::GAMEPAD;

		case XINPUT_SUBTYPE_WHEEL:
			return pad_kind::WHEEL;

		case XINPUT_SUBTYPE_ARCADE_STICK:
			return pad_kind::ARCADE_STICK;

		case XINPUT_SUBTYPE_FLIGHT_STICK:
			return pad_kind::FLIGHT_STICK;

		case XINPUT_SUBTYPE_DANCE_PAD:
			return pad_kind::DANCE_PAD;

		case XINPUT_SUBTYPE_GUITAR:
		case XINPUT_SUBTYPE_GUITAR_ALTERNATE:
		case XINPUT_SUBTYPE_GUITAR_BASS:
			return pad_kind::GUITAR;

		case XINPUT_SUBTYPE_DRUM_KIT:
			return pad_kind::DRUMS;

		default:
			return pad_kind::OTHER;

	}

}

void os::xinput_describe ( const xinput_abilities& abilities, pad_info& info ) {

	info.kind = xinput_kind ( abilities.subtype );
	info.family = pad_family::XINPUT;
	info.link = ( abilities.flags & XINPUT_CAPS_WIRELESS ) != 0 ? pad_link::WIRELESS : pad_link::WIRED;
	info.features = 0;

	if ( abilities.motors.low != 0 || abilities.motors.high != 0 )
		info.features |= PAD_FEATURE_RUMBLE;

	if ( info.link == pad_link::WIRELESS )
		info.features |= PAD_FEATURE_BATTERY;

	info.name = stock::text ( info.kind == pad_kind::GAMEPAD ? "XInput gamepad" : info.kind == pad_kind::WHEEL ? "XInput wheel" : "XInput controller" );

}

void os::xinput_read_battery ( const xinput_battery& battery, pad_state& state ) {

	state.charging = false;

	if ( battery.type == XINPUT_BATTERY_ALKALINE || battery.type == XINPUT_BATTERY_NIMH ) {

		state.battery = static_cast < float > ( stock::min ( static_cast < int32_t > ( battery.level ), XINPUT_BATTERY_FULL ) ) / XINPUT_BATTERY_FULL;

		return;

	}

	state.battery = -1.0f;

}

os::xinput_motors os::xinput_motors_for ( float low, float high ) {

	xinput_motors made;

	made.low = static_cast < uint16_t > ( stock::round ( stock::saturate ( low ) * 65535.0f ) );
	made.high = static_cast < uint16_t > ( stock::round ( stock::saturate ( high ) * 65535.0f ) );

	return made;

}