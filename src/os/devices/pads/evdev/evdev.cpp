#include "os/devices/pads/evdev/evdev.h"
#include "os/devices/pads/sony/sony.h"
#include "os/devices/pads/switch_pro/switch_pro.h"
#include "stock/essentials/basics/basics.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/math/scalar/scalar.h"

bool os::evdev_bit ( const uint8_t* bits, int32_t room, int32_t code ) {

	return code >= 0 && code < room * 8 && ( bits [ code / 8 ] & ( 1u << ( code % 8 ) ) ) != 0;

}

void os::evdev_bit_set ( uint8_t* bits, int32_t room, int32_t code ) {

	if ( code >= 0 && code < room * 8 )
		bits [ code / 8 ] = static_cast < uint8_t > ( bits [ code / 8 ] | ( 1u << ( code % 8 ) ) );

}

bool os::evdev_has_key ( const evdev_abilities& abilities, int32_t code ) {

	return evdev_bit ( abilities.keys, EVDEV_KEYS / 8, code );

}

bool os::evdev_has_axis ( const evdev_abilities& abilities, int32_t code ) {

	return evdev_bit ( abilities.axes, EVDEV_AXES / 8, code );

}

bool os::evdev_is_pad ( const evdev_abilities& abilities ) {

	if ( evdev_bit ( abilities.properties, EVDEV_PROPERTIES / 8, EVDEV_PROPERTY_ACCELEROMETER ) || !evdev_bit ( abilities.kinds, EVDEV_KINDS / 8, EVDEV_KEY ) )
		return false;

	for ( int32_t code = EVDEV_BUTTON_JOYSTICK; code <= EVDEV_BUTTON_RIGHT_STICK; code++ )
		if ( evdev_has_key ( abilities, code ) )
			return true;

	return false;

}

bool os::evdev_positional ( const evdev_abilities& abilities ) {

	return abilities.id.vendor == SONY_VENDOR || abilities.id.vendor == SWITCH_VENDOR;

}

os::pad_family os::evdev_family ( const evdev_abilities& abilities ) {

	uint16_t vendor = abilities.id.vendor;
	uint16_t product = abilities.id.product;

	if ( sony_is_dualsense ( vendor, product ) )
		return pad_family::DUALSENSE;

	if ( sony_is_dualshock ( vendor, product ) )
		return pad_family::DUALSHOCK;

	if ( vendor == SWITCH_VENDOR && product == SWITCH_PRO_CONTROLLER )
		return pad_family::SWITCH_PRO;

	if ( vendor == SWITCH_VENDOR && product == SWITCH_JOYCON_LEFT )
		return pad_family::JOYCON_LEFT;

	if ( vendor == SWITCH_VENDOR && product == SWITCH_JOYCON_RIGHT )
		return pad_family::JOYCON_RIGHT;

	if ( vendor == EVDEV_VENDOR_MICROSOFT )
		return pad_family::XINPUT;

	return pad_family::GENERIC;

}

os::pad_kind os::evdev_kind ( const evdev_abilities& abilities ) {

	if ( evdev_has_axis ( abilities, EVDEV_AXIS_WHEEL ) || evdev_has_key ( abilities, EVDEV_BUTTON_WHEEL ) )
		return pad_kind::WHEEL;

	if ( evdev_has_key ( abilities, EVDEV_BUTTON_SOUTH ) )
		return pad_kind::GAMEPAD;

	if ( evdev_has_key ( abilities, EVDEV_BUTTON_JOYSTICK ) && ( evdev_has_axis ( abilities, EVDEV_AXIS_THROTTLE ) || evdev_has_axis ( abilities, EVDEV_AXIS_RUDDER ) ) )
		return pad_kind::FLIGHT_STICK;

	return pad_kind::OTHER;

}

void os::evdev_describe ( const evdev_abilities& abilities, pad_info& info, evdev_layout& layout ) {

	layout = evdev_layout ( );

	for ( pad_button& each : layout.buttons )
		each = pad_button::NONE;

	bool positional = evdev_positional ( abilities );
	auto give = [ & ] ( int32_t code, pad_button which ) {

		if ( evdev_has_key ( abilities, code ) )
			layout.buttons [ code ] = which;

	};
	auto axis = [ & ] ( int32_t code, evdev_use use, pad_axis which, pad_button button ) {

		if ( !evdev_has_axis ( abilities, code ) )
			return false;

		layout.axes [ code ].use = use;
		layout.axes [ code ].axis = which;
		layout.axes [ code ].button = button;

		return true;

	};

	give ( EVDEV_BUTTON_SOUTH, pad_button::SOUTH );
	give ( EVDEV_BUTTON_EAST, pad_button::EAST );
	give ( EVDEV_BUTTON_NORTH, positional ? pad_button::NORTH : pad_button::WEST );
	give ( EVDEV_BUTTON_WEST, positional ? pad_button::WEST : pad_button::NORTH );
	give ( EVDEV_BUTTON_LEFT_SHOULDER, pad_button::LEFT_SHOULDER );
	give ( EVDEV_BUTTON_RIGHT_SHOULDER, pad_button::RIGHT_SHOULDER );
	give ( EVDEV_BUTTON_LEFT_TRIGGER, pad_button::LEFT_TRIGGER );
	give ( EVDEV_BUTTON_RIGHT_TRIGGER, pad_button::RIGHT_TRIGGER );
	give ( EVDEV_BUTTON_SELECT, pad_button::SELECT );
	give ( EVDEV_BUTTON_START, pad_button::START );
	give ( EVDEV_BUTTON_MODE, pad_button::HOME );
	give ( EVDEV_BUTTON_LEFT_STICK, pad_button::LEFT_STICK );
	give ( EVDEV_BUTTON_RIGHT_STICK, pad_button::RIGHT_STICK );
	give ( EVDEV_BUTTON_DPAD_UP, pad_button::DPAD_UP );
	give ( EVDEV_BUTTON_DPAD_DOWN, pad_button::DPAD_DOWN );
	give ( EVDEV_BUTTON_DPAD_LEFT, pad_button::DPAD_LEFT );
	give ( EVDEV_BUTTON_DPAD_RIGHT, pad_button::DPAD_RIGHT );
	give ( EVDEV_KEY_RECORD, pad_button::SHARE );

	if ( !evdev_has_key ( abilities, EVDEV_BUTTON_SELECT ) )
		give ( EVDEV_KEY_BACK, pad_button::SELECT );

	if ( !evdev_has_key ( abilities, EVDEV_BUTTON_MODE ) )
		give ( EVDEV_KEY_HOMEPAGE, pad_button::HOME );

	if ( !evdev_has_key ( abilities, EVDEV_BUTTON_START ) )
		give ( EVDEV_KEY_MENU, pad_button::START );

	bool dpad_keys = evdev_has_key ( abilities, EVDEV_BUTTON_DPAD_UP ) || evdev_has_key ( abilities, EVDEV_BUTTON_DPAD_LEFT );

	if ( !dpad_keys && !evdev_has_axis ( abilities, EVDEV_AXIS_HAT_X ) ) {

		give ( EVDEV_BUTTON_EXTRA_FIRST, pad_button::DPAD_LEFT );
		give ( EVDEV_BUTTON_EXTRA_FIRST + 1, pad_button::DPAD_RIGHT );
		give ( EVDEV_BUTTON_EXTRA_FIRST + 2, pad_button::DPAD_UP );
		give ( EVDEV_BUTTON_EXTRA_FIRST + 3, pad_button::DPAD_DOWN );

	}

	bool wheel = evdev_kind ( abilities ) == pad_kind::WHEEL;
	bool right_stick = evdev_has_axis ( abilities, EVDEV_AXIS_RX ) && evdev_has_axis ( abilities, EVDEV_AXIS_RY );
	bool left_analog = false;
	bool right_analog = false;

	axis ( EVDEV_AXIS_X, evdev_use::STICK, wheel && !evdev_has_axis ( abilities, EVDEV_AXIS_WHEEL ) ? pad_axis::STEER : pad_axis::LEFT_X, pad_button::NONE );
	axis ( EVDEV_AXIS_Y, evdev_use::STICK_FLIPPED, pad_axis::LEFT_Y, pad_button::NONE );

	if ( right_stick ) {

		axis ( EVDEV_AXIS_RX, evdev_use::STICK, pad_axis::RIGHT_X, pad_button::NONE );
		axis ( EVDEV_AXIS_RY, evdev_use::STICK_FLIPPED, pad_axis::RIGHT_Y, pad_button::NONE );
		left_analog = axis ( EVDEV_AXIS_Z, evdev_use::TRIGGER, pad_axis::LEFT_TRIGGER, pad_button::LEFT_TRIGGER );
		right_analog = axis ( EVDEV_AXIS_RZ, evdev_use::TRIGGER, pad_axis::RIGHT_TRIGGER, pad_button::RIGHT_TRIGGER );

	} else {

		axis ( EVDEV_AXIS_Z, evdev_use::STICK, pad_axis::RIGHT_X, pad_button::NONE );
		axis ( EVDEV_AXIS_RZ, evdev_use::STICK_FLIPPED, pad_axis::RIGHT_Y, pad_button::NONE );

	}

	if ( wheel ) {

		axis ( EVDEV_AXIS_WHEEL, evdev_use::STICK, pad_axis::STEER, pad_button::NONE );
		axis ( EVDEV_AXIS_GAS, evdev_use::TRIGGER, pad_axis::THROTTLE, pad_button::NONE );
		axis ( EVDEV_AXIS_BRAKE, evdev_use::TRIGGER, pad_axis::BRAKE, pad_button::NONE );

	} else {

		if ( !right_analog )
			right_analog = axis ( EVDEV_AXIS_GAS, evdev_use::TRIGGER, pad_axis::RIGHT_TRIGGER, pad_button::RIGHT_TRIGGER );

		if ( !left_analog )
			left_analog = axis ( EVDEV_AXIS_BRAKE, evdev_use::TRIGGER, pad_axis::LEFT_TRIGGER, pad_button::LEFT_TRIGGER );

	}

	axis ( EVDEV_AXIS_THROTTLE, evdev_use::TRIGGER, pad_axis::THROTTLE, pad_button::NONE );
	axis ( EVDEV_AXIS_RUDDER, evdev_use::STICK, pad_axis::TWIST, pad_button::NONE );

	if ( axis ( EVDEV_AXIS_HAT_X, evdev_use::HAT_X, pad_axis::NONE, pad_button::NONE ) ) {

		layout.axes [ EVDEV_AXIS_HAT_X ].minus = pad_button::DPAD_LEFT;
		layout.axes [ EVDEV_AXIS_HAT_X ].plus = pad_button::DPAD_RIGHT;

	}

	if ( axis ( EVDEV_AXIS_HAT_Y, evdev_use::HAT_Y, pad_axis::NONE, pad_button::NONE ) ) {

		layout.axes [ EVDEV_AXIS_HAT_Y ].minus = pad_button::DPAD_UP;
		layout.axes [ EVDEV_AXIS_HAT_Y ].plus = pad_button::DPAD_DOWN;

	}

	if ( left_analog )
		layout.buttons [ EVDEV_BUTTON_LEFT_TRIGGER ] = pad_button::NONE;

	if ( right_analog )
		layout.buttons [ EVDEV_BUTTON_RIGHT_TRIGGER ] = pad_button::NONE;

	int32_t extra = 0;

	for ( int32_t code = EVDEV_BUTTON_FIRST; code < EVDEV_KEYS && extra < PAD_EXTRA_COUNT; code++ ) {

		if ( !evdev_has_key ( abilities, code ) || layout.buttons [ code ] != pad_button::NONE )
			continue;

		bool owned = ( code == EVDEV_BUTTON_LEFT_TRIGGER && left_analog ) || ( code == EVDEV_BUTTON_RIGHT_TRIGGER && right_analog );

		if ( !owned )
			layout.buttons [ code ] = pad_extra ( extra++ );

	}

	bool forced = evdev_bit ( abilities.kinds, EVDEV_KINDS / 8, EVDEV_FORCE );

	layout.rumble = forced && evdev_bit ( abilities.forces, EVDEV_FORCES / 8, EVDEV_FORCE_RUMBLE );

	info.name = abilities.name.empty ( ) ? stock::text ( "Gamepad" ) : abilities.name;
	info.vendor = abilities.id.vendor;
	info.product = abilities.id.product;
	info.kind = evdev_kind ( abilities );
	info.family = evdev_family ( abilities );
	info.link = abilities.id.bus == EVDEV_BUS_BLUETOOTH ? pad_link::WIRELESS : abilities.id.bus == EVDEV_BUS_USB ? pad_link::WIRED : pad_link::UNKNOWN;
	info.features = layout.rumble ? PAD_FEATURE_RUMBLE : 0u;

	for ( int32_t i = 0; i < PAD_PULLS && ( info.kind == pad_kind::WHEEL || info.kind == pad_kind::FLIGHT_STICK ); i++ ) {

		layout.pulls [ i ] = forced && evdev_bit ( abilities.forces, EVDEV_FORCES / 8, evdev_pulls [ i ] );

		if ( layout.pulls [ i ] )
			info.features |= PAD_FEATURE_FORCE;

	}

}

void os::evdev_apply ( const evdev_layout& layout, const evdev_abilities& abilities, const evdev_event& event, pad_state& state ) {

	if ( event.type == EVDEV_KEY && event.code < EVDEV_KEYS ) {

		pad_button which = layout.buttons [ event.code ];

		if ( which == pad_button::NONE )
			return;

		pad_press ( state, which, event.value != 0 );

		if ( which == pad_button::LEFT_TRIGGER )
			pad_move ( state, pad_axis::LEFT_TRIGGER, event.value != 0 ? 1.0f : 0.0f );

		if ( which == pad_button::RIGHT_TRIGGER )
			pad_move ( state, pad_axis::RIGHT_TRIGGER, event.value != 0 ? 1.0f : 0.0f );

		return;

	}

	if ( event.type != EVDEV_ABSOLUTE || event.code >= EVDEV_AXES )
		return;

	const evdev_axis& axis = layout.axes [ event.code ];
	const evdev_range& range = abilities.ranges [ event.code ];

	if ( axis.use == evdev_use::STICK ) {

		pad_move ( state, axis.axis, pad_stick ( event.value, range.least, range.most ) );

	} else if ( axis.use == evdev_use::STICK_FLIPPED ) {

		pad_move ( state, axis.axis, 0.0f - pad_stick ( event.value, range.least, range.most ) );

	} else if ( axis.use == evdev_use::TRIGGER ) {

		float amount = pad_fraction ( event.value, range.least, range.most );

		pad_move ( state, axis.axis, amount );

		if ( axis.button != pad_button::NONE )
			pad_press ( state, axis.button, amount > EVDEV_TRIGGER_PRESSED );

	} else if ( axis.use == evdev_use::HAT_X || axis.use == evdev_use::HAT_Y ) {

		int64_t twice = static_cast < int64_t > ( event.value ) * 2 - range.least - range.most;

		pad_press ( state, axis.minus, twice < 0 );
		pad_press ( state, axis.plus, twice > 0 );

	}

}

void os::evdev_resync ( const evdev_layout& layout, const evdev_abilities& abilities, const uint8_t* keys_down, pad_state& state ) {

	float battery = state.battery;
	bool charging = state.charging;

	state = pad_state ( );
	state.battery = battery;
	state.charging = charging;

	for ( int32_t code = 0; code < EVDEV_KEYS; code++ ) {

		if ( !evdev_has_key ( abilities, code ) )
			continue;

		evdev_event made;

		made.type = EVDEV_KEY;
		made.code = static_cast < uint16_t > ( code );
		made.value = keys_down && evdev_bit ( keys_down, EVDEV_KEYS / 8, code ) ? 1 : 0;
		evdev_apply ( layout, abilities, made, state );

	}

	for ( int32_t code = 0; code < EVDEV_AXES; code++ ) {

		if ( !evdev_has_axis ( abilities, code ) )
			continue;

		evdev_event made;

		made.type = EVDEV_ABSOLUTE;
		made.code = static_cast < uint16_t > ( code );
		made.value = abilities.ranges [ code ].value;
		evdev_apply ( layout, abilities, made, state );

	}

}

int32_t os::evdev_unpack ( const uint8_t* bytes, int32_t size, evdev_event* out, int32_t room ) {

	int32_t count = bytes && size > 0 ? stock::min ( size / EVDEV_EVENT_SIZE, room ) : 0;

	for ( int32_t i = 0; i < count; i++ )
		stock::bytes_copy ( out + i, bytes + static_cast < int64_t > ( i ) * EVDEV_EVENT_SIZE, EVDEV_EVENT_SIZE );

	return count;

}

os::evdev_rumble_effect os::evdev_rumble ( float low, float high, int64_t lasting, int16_t id ) {

	evdev_rumble_effect made;
	int64_t milliseconds = lasting > 0 ? stock::clamp ( ( lasting + 999999 ) / 1000000, static_cast < int64_t > ( 1 ), static_cast < int64_t > ( EVDEV_LONGEST_RUMBLE ) ) : 0;

	made.id = id;
	made.replay_length = static_cast < uint16_t > ( milliseconds );
	made.strong = static_cast < uint16_t > ( stock::round ( stock::saturate ( low ) * 65535.0f ) );
	made.weak = static_cast < uint16_t > ( stock::round ( stock::saturate ( high ) * 65535.0f ) );

	return made;

}

os::evdev_pull_effect os::evdev_pull ( pad_pull which, float strength, int16_t id ) {

	evdev_pull_effect made;
	int16_t level = static_cast < int16_t > ( stock::round ( strength * 32767.0f ) );

	made.type = evdev_pulls [ static_cast < int32_t > ( which ) ];
	made.id = id;

	if ( which == pad_pull::PUSH ) {

		made.level = level;

		return made;

	}

	made.held [ 0 ] = evdev_condition ( );
	made.held [ 0 ].right = level;
	made.held [ 0 ].left = level;

	return made;

}