#include "tests/evdev_tests/evdev_tests.h"
#include "os/devices/pads/sony/sony.h"
#include "os/devices/pads/switch_pro/switch_pro.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/math/scalar/scalar.h"

void tests::evdev_test_range ( os::evdev_abilities& abilities, int32_t code, int32_t least, int32_t most, int32_t value ) {

	os::evdev_bit_set ( abilities.axes, EVDEV_AXES / 8, code );
	abilities.ranges [ code ].least = least;
	abilities.ranges [ code ].most = most;
	abilities.ranges [ code ].value = value;

}

os::evdev_abilities tests::evdev_test_xbox ( ) {

	os::evdev_abilities made;
	const int32_t keys [ 11 ] = { EVDEV_BUTTON_SOUTH, EVDEV_BUTTON_EAST, EVDEV_BUTTON_NORTH, EVDEV_BUTTON_WEST, EVDEV_BUTTON_LEFT_SHOULDER, EVDEV_BUTTON_RIGHT_SHOULDER, EVDEV_BUTTON_SELECT, EVDEV_BUTTON_START, EVDEV_BUTTON_MODE, EVDEV_BUTTON_LEFT_STICK, EVDEV_BUTTON_RIGHT_STICK };

	made.id.bus = EVDEV_BUS_USB;
	made.id.vendor = EVDEV_VENDOR_MICROSOFT;
	made.id.product = 0x028E;
	made.name = stock::text ( "Microsoft X-Box 360 pad" );
	os::evdev_bit_set ( made.kinds, EVDEV_KINDS / 8, EVDEV_KEY );
	os::evdev_bit_set ( made.kinds, EVDEV_KINDS / 8, EVDEV_ABSOLUTE );
	os::evdev_bit_set ( made.kinds, EVDEV_KINDS / 8, EVDEV_FORCE );
	os::evdev_bit_set ( made.forces, EVDEV_FORCES / 8, EVDEV_FORCE_RUMBLE );

	for ( int32_t code : keys )
		os::evdev_bit_set ( made.keys, EVDEV_KEYS / 8, code );

	evdev_test_range ( made, EVDEV_AXIS_X, -32768, 32767, 0 );
	evdev_test_range ( made, EVDEV_AXIS_Y, -32768, 32767, 0 );
	evdev_test_range ( made, EVDEV_AXIS_RX, -32768, 32767, 0 );
	evdev_test_range ( made, EVDEV_AXIS_RY, -32768, 32767, 0 );
	evdev_test_range ( made, EVDEV_AXIS_Z, 0, 255, 0 );
	evdev_test_range ( made, EVDEV_AXIS_RZ, 0, 255, 0 );
	evdev_test_range ( made, EVDEV_AXIS_HAT_X, -1, 1, 0 );
	evdev_test_range ( made, EVDEV_AXIS_HAT_Y, -1, 1, 0 );

	return made;

}

os::evdev_event tests::evdev_test_event ( uint16_t type, uint16_t code, int32_t value ) {

	os::evdev_event made;

	made.type = type;
	made.code = code;
	made.value = value;

	return made;

}

void tests::evdev_finds_pads_and_passes_over_other_devices ( check& report ) {

	os::evdev_abilities pad = evdev_test_xbox ( );
	os::evdev_abilities keyboard;
	os::evdev_abilities motion = evdev_test_xbox ( );
	os::evdev_abilities silent = evdev_test_xbox ( );
	os::evdev_abilities stick;

	os::evdev_bit_set ( keyboard.kinds, EVDEV_KINDS / 8, EVDEV_KEY );

	for ( int32_t code = 1; code < 0x80; code++ )
		os::evdev_bit_set ( keyboard.keys, EVDEV_KEYS / 8, code );

	os::evdev_bit_set ( motion.properties, EVDEV_PROPERTIES / 8, EVDEV_PROPERTY_ACCELEROMETER );
	silent.kinds [ 0 ] = 0;
	os::evdev_bit_set ( stick.kinds, EVDEV_KINDS / 8, EVDEV_KEY );
	os::evdev_bit_set ( stick.keys, EVDEV_KEYS / 8, EVDEV_BUTTON_JOYSTICK );
	evdev_test_range ( stick, EVDEV_AXIS_X, 0, 1023, 512 );
	evdev_test_range ( stick, EVDEV_AXIS_THROTTLE, 0, 255, 0 );

	report.expect ( os::evdev_is_pad ( pad ), "a device with face buttons is a pad" );
	report.expect ( !os::evdev_is_pad ( keyboard ), "a keyboard is not" );
	report.expect ( !os::evdev_is_pad ( motion ), "nor is the motion sensor node a pad exposes beside it" );
	report.expect ( !os::evdev_is_pad ( silent ), "nor a device that sends no keys" );
	report.expect ( os::evdev_is_pad ( stick ), "a joystick with a trigger button is a pad" );
	report.expect ( os::evdev_kind ( pad ) == os::pad_kind::GAMEPAD && os::evdev_kind ( stick ) == os::pad_kind::FLIGHT_STICK, "face buttons make a gamepad, a trigger and a throttle make a flight stick" );
	report.expect ( os::evdev_family ( pad ) == os::pad_family::XINPUT, "a Microsoft pad belongs to the XInput family" );

	pad.id.vendor = SONY_VENDOR;
	pad.id.product = SONY_DUALSENSE;
	report.expect ( os::evdev_family ( pad ) == os::pad_family::DUALSENSE, "a DualSense is known by its product" );
	pad.id.product = SONY_DUALSHOCK_SECOND;
	report.expect ( os::evdev_family ( pad ) == os::pad_family::DUALSHOCK, "and a DualShock 4" );
	pad.id.vendor = SWITCH_VENDOR;
	pad.id.product = SWITCH_PRO_CONTROLLER;
	report.expect ( os::evdev_family ( pad ) == os::pad_family::SWITCH_PRO, "and a Switch Pro Controller" );
	pad.id.product = SWITCH_JOYCON_LEFT;
	report.expect ( os::evdev_family ( pad ) == os::pad_family::JOYCON_LEFT, "and a left Joy-Con" );
	pad.id.vendor = 0x1234;
	report.expect ( os::evdev_family ( pad ) == os::pad_family::GENERIC, "anything else is generic" );

}

void tests::evdev_names_buttons_by_position ( check& report ) {

	os::evdev_abilities abilities = evdev_test_xbox ( );
	os::evdev_layout layout;
	os::pad_info info;
	os::pad_state state;

	os::evdev_describe ( abilities, info, layout );
	os::evdev_apply ( layout, abilities, evdev_test_event ( EVDEV_KEY, EVDEV_BUTTON_NORTH, 1 ), state );
	report.expect ( state.buttons == os::pad_bit ( os::pad_button::WEST ), "an Xbox pad's X, which the kernel calls north, is the left face button" );
	os::evdev_apply ( layout, abilities, evdev_test_event ( EVDEV_KEY, EVDEV_BUTTON_NORTH, 0 ), state );
	os::evdev_apply ( layout, abilities, evdev_test_event ( EVDEV_KEY, EVDEV_BUTTON_WEST, 1 ), state );
	report.expect ( state.buttons == os::pad_bit ( os::pad_button::NORTH ), "and its Y is the top one" );
	os::evdev_apply ( layout, abilities, evdev_test_event ( EVDEV_KEY, EVDEV_BUTTON_WEST, 0 ), state );
	report.same ( static_cast < int64_t > ( state.buttons ), 0, "letting go releases it" );

	const int32_t codes [ 9 ] = { EVDEV_BUTTON_SOUTH, EVDEV_BUTTON_EAST, EVDEV_BUTTON_LEFT_SHOULDER, EVDEV_BUTTON_RIGHT_SHOULDER, EVDEV_BUTTON_SELECT, EVDEV_BUTTON_START, EVDEV_BUTTON_MODE, EVDEV_BUTTON_LEFT_STICK, EVDEV_BUTTON_RIGHT_STICK };
	const os::pad_button wanted [ 9 ] = { os::pad_button::SOUTH, os::pad_button::EAST, os::pad_button::LEFT_SHOULDER, os::pad_button::RIGHT_SHOULDER, os::pad_button::SELECT, os::pad_button::START, os::pad_button::HOME, os::pad_button::LEFT_STICK, os::pad_button::RIGHT_STICK };
	bool every = true;

	for ( int32_t i = 0; i < 9; i++ ) {

		os::pad_state one;

		os::evdev_apply ( layout, abilities, evdev_test_event ( EVDEV_KEY, static_cast < uint16_t > ( codes [ i ] ), 1 ), one );
		every = every && one.buttons == os::pad_bit ( wanted [ i ] );

	}

	report.expect ( every, "every other gamepad button presses its own button" );

	abilities.id.vendor = SONY_VENDOR;
	abilities.id.product = SONY_DUALSENSE;
	os::evdev_describe ( abilities, info, layout );
	state = os::pad_state ( );
	os::evdev_apply ( layout, abilities, evdev_test_event ( EVDEV_KEY, EVDEV_BUTTON_NORTH, 1 ), state );
	report.expect ( state.buttons == os::pad_bit ( os::pad_button::NORTH ), "a PlayStation pad's triangle is reported where it is" );
	os::evdev_apply ( layout, abilities, evdev_test_event ( EVDEV_KEY, EVDEV_BUTTON_NORTH, 0 ), state );
	os::evdev_apply ( layout, abilities, evdev_test_event ( EVDEV_KEY, EVDEV_BUTTON_WEST, 1 ), state );
	report.expect ( state.buttons == os::pad_bit ( os::pad_button::WEST ), "and so is its square" );
	state = os::pad_state ( );
	os::evdev_apply ( layout, abilities, evdev_test_event ( EVDEV_KEY, EVDEV_BUTTON_C, 1 ), state );
	os::evdev_apply ( layout, abilities, evdev_test_event ( EVDEV_KEY, 0x2FF, 1 ), state );
	os::evdev_apply ( layout, abilities, evdev_test_event ( EVDEV_KEY, 0x300, 1 ), state );
	report.same ( static_cast < int64_t > ( state.buttons ), 0, "keys the device does not have and codes past the end press nothing" );

}

void tests::evdev_reads_sticks_triggers_and_the_hat ( check& report ) {

	os::evdev_abilities abilities = evdev_test_xbox ( );
	os::evdev_layout layout;
	os::pad_info info;
	os::pad_state state;

	os::evdev_describe ( abilities, info, layout );
	report.same ( info.name, "Microsoft X-Box 360 pad", "the pad keeps the name the kernel gives it" );
	report.expect ( info.kind == os::pad_kind::GAMEPAD && info.link == os::pad_link::WIRED && info.vendor == EVDEV_VENDOR_MICROSOFT && info.product == 0x028E, "and is a wired gamepad with its vendor and product" );
	report.expect ( ( info.features & PAD_FEATURE_RUMBLE ) != 0, "a pad with a rumble effect can rumble" );

	os::evdev_apply ( layout, abilities, evdev_test_event ( EVDEV_ABSOLUTE, EVDEV_AXIS_X, -32768 ), state );
	os::evdev_apply ( layout, abilities, evdev_test_event ( EVDEV_ABSOLUTE, EVDEV_AXIS_Y, -32768 ), state );
	os::evdev_apply ( layout, abilities, evdev_test_event ( EVDEV_ABSOLUTE, EVDEV_AXIS_RX, 32767 ), state );
	os::evdev_apply ( layout, abilities, evdev_test_event ( EVDEV_ABSOLUTE, EVDEV_AXIS_RY, 32767 ), state );
	report.expect ( os::pad_value ( state, os::pad_axis::LEFT_X ) == -1.0f && os::pad_value ( state, os::pad_axis::LEFT_Y ) == 1.0f, "sticks reach both ends, with +Y up" );
	report.expect ( os::pad_value ( state, os::pad_axis::RIGHT_X ) == 1.0f && os::pad_value ( state, os::pad_axis::RIGHT_Y ) == -1.0f, "on both sticks" );
	os::evdev_apply ( layout, abilities, evdev_test_event ( EVDEV_ABSOLUTE, EVDEV_AXIS_X, 0 ), state );
	os::evdev_apply ( layout, abilities, evdev_test_event ( EVDEV_ABSOLUTE, EVDEV_AXIS_Y, 99999 ), state );
	report.expect ( os::pad_value ( state, os::pad_axis::LEFT_X ) == 0.0f && os::pad_value ( state, os::pad_axis::LEFT_Y ) == -1.0f, "the middle of the range is zero and values past the range stop at the end" );

	os::evdev_apply ( layout, abilities, evdev_test_event ( EVDEV_ABSOLUTE, EVDEV_AXIS_Z, 255 ), state );
	report.expect ( os::pad_value ( state, os::pad_axis::LEFT_TRIGGER ) == 1.0f && os::pad_held ( state, os::pad_button::LEFT_TRIGGER ), "a trigger pulled all the way reads one and presses its button" );
	os::evdev_apply ( layout, abilities, evdev_test_event ( EVDEV_ABSOLUTE, EVDEV_AXIS_Z, 20 ), state );
	report.close ( os::pad_value ( state, os::pad_axis::LEFT_TRIGGER ), 20.0 / 255.0, 0.0001, "a trigger runs from zero to one" );
	report.expect ( !os::pad_held ( state, os::pad_button::LEFT_TRIGGER ), "and is not pressed just past rest" );
	os::evdev_apply ( layout, abilities, evdev_test_event ( EVDEV_ABSOLUTE, EVDEV_AXIS_RZ, 128 ), state );
	report.expect ( os::pad_held ( state, os::pad_button::RIGHT_TRIGGER ) && os::pad_value ( state, os::pad_axis::RIGHT_TRIGGER ) > 0.5f, "the right trigger is the RZ axis" );

	os::evdev_apply ( layout, abilities, evdev_test_event ( EVDEV_ABSOLUTE, EVDEV_AXIS_HAT_X, -1 ), state );
	os::evdev_apply ( layout, abilities, evdev_test_event ( EVDEV_ABSOLUTE, EVDEV_AXIS_HAT_Y, -1 ), state );
	report.expect ( os::pad_held ( state, os::pad_button::DPAD_LEFT ) && os::pad_held ( state, os::pad_button::DPAD_UP ), "the hat presses the d-pad" );
	report.expect ( !os::pad_held ( state, os::pad_button::DPAD_RIGHT ) && !os::pad_held ( state, os::pad_button::DPAD_DOWN ), "only on the side it leans to" );
	os::evdev_apply ( layout, abilities, evdev_test_event ( EVDEV_ABSOLUTE, EVDEV_AXIS_HAT_X, 1 ), state );
	report.expect ( os::pad_held ( state, os::pad_button::DPAD_RIGHT ) && !os::pad_held ( state, os::pad_button::DPAD_LEFT ), "leaning the other way swaps them" );
	os::evdev_apply ( layout, abilities, evdev_test_event ( EVDEV_ABSOLUTE, EVDEV_AXIS_HAT_X, 0 ), state );
	os::evdev_apply ( layout, abilities, evdev_test_event ( EVDEV_ABSOLUTE, EVDEV_AXIS_HAT_Y, 0 ), state );
	report.expect ( !os::pad_held ( state, os::pad_button::DPAD_LEFT ) && !os::pad_held ( state, os::pad_button::DPAD_RIGHT ) && !os::pad_held ( state, os::pad_button::DPAD_UP ), "and the hat at rest presses nothing" );
	os::evdev_apply ( layout, abilities, evdev_test_event ( EVDEV_ABSOLUTE, EVDEV_AXES, 7 ), state );
	os::evdev_apply ( layout, abilities, evdev_test_event ( EVDEV_ABSOLUTE, EVDEV_AXIS_THROTTLE, 7 ), state );
	report.expect ( os::pad_value ( state, os::pad_axis::THROTTLE ) == 0.0f, "axes the device does not have and codes past the end move nothing" );

}

void tests::evdev_rebuilds_the_state_after_dropped_events ( check& report ) {

	os::evdev_abilities abilities = evdev_test_xbox ( );
	os::evdev_layout layout;
	os::pad_info info;
	os::pad_state state;
	uint8_t down [ EVDEV_KEYS / 8 ] = { };

	os::evdev_describe ( abilities, info, layout );
	state.battery = 0.75f;
	state.charging = true;
	os::pad_press ( state, os::pad_button::EAST, true );
	os::pad_move ( state, os::pad_axis::RIGHT_X, 0.5f );
	os::evdev_bit_set ( down, EVDEV_KEYS / 8, EVDEV_BUTTON_SOUTH );
	os::evdev_bit_set ( down, EVDEV_KEYS / 8, EVDEV_BUTTON_START );
	abilities.ranges [ EVDEV_AXIS_X ].value = 32767;
	abilities.ranges [ EVDEV_AXIS_Z ].value = 255;
	os::evdev_resync ( layout, abilities, down, state );
	report.expect ( state.buttons == ( os::pad_bit ( os::pad_button::SOUTH ) | os::pad_bit ( os::pad_button::START ) | os::pad_bit ( os::pad_button::LEFT_TRIGGER ) ), "after a drop the buttons are what the device says is down now" );
	report.expect ( os::pad_value ( state, os::pad_axis::LEFT_X ) == 1.0f && os::pad_value ( state, os::pad_axis::RIGHT_X ) == 0.0f && os::pad_value ( state, os::pad_axis::LEFT_TRIGGER ) == 1.0f, "and the axes are where the device says they are" );
	report.expect ( state.battery == 0.75f && state.charging, "the battery is kept" );
	os::evdev_resync ( layout, abilities, nullptr, state );
	report.same ( static_cast < int64_t > ( state.buttons & os::pad_bit ( os::pad_button::SOUTH ) ), 0, "with no key state nothing stays held" );

}

void tests::evdev_describes_wheels_sticks_and_extra_buttons ( check& report ) {

	os::evdev_abilities wheel;
	os::evdev_abilities stick;
	os::evdev_abilities arcade;
	os::evdev_abilities both = evdev_test_xbox ( );
	os::evdev_layout layout;
	os::pad_info info;
	os::pad_state state;

	os::evdev_bit_set ( wheel.kinds, EVDEV_KINDS / 8, EVDEV_KEY );
	os::evdev_bit_set ( wheel.keys, EVDEV_KEYS / 8, EVDEV_BUTTON_SOUTH );
	evdev_test_range ( wheel, EVDEV_AXIS_WHEEL, 0, 65535, 32768 );
	evdev_test_range ( wheel, EVDEV_AXIS_GAS, 0, 255, 0 );
	evdev_test_range ( wheel, EVDEV_AXIS_BRAKE, 0, 255, 0 );
	os::evdev_describe ( wheel, info, layout );
	os::evdev_apply ( layout, wheel, evdev_test_event ( EVDEV_ABSOLUTE, EVDEV_AXIS_WHEEL, 65535 ), state );
	os::evdev_apply ( layout, wheel, evdev_test_event ( EVDEV_ABSOLUTE, EVDEV_AXIS_GAS, 255 ), state );
	os::evdev_apply ( layout, wheel, evdev_test_event ( EVDEV_ABSOLUTE, EVDEV_AXIS_BRAKE, 51 ), state );
	report.expect ( info.kind == os::pad_kind::WHEEL && ( info.features & PAD_FEATURE_RUMBLE ) == 0, "a device with a wheel axis is a wheel, and one with no force effects does not rumble" );
	report.expect ( os::pad_value ( state, os::pad_axis::STEER ) == 1.0f && os::pad_value ( state, os::pad_axis::THROTTLE ) == 1.0f, "it steers with the wheel and drives with the gas pedal" );
	report.close ( os::pad_value ( state, os::pad_axis::BRAKE ), 0.2, 0.0001, "and brakes with the brake pedal" );
	report.expect ( !os::pad_held ( state, os::pad_button::RIGHT_TRIGGER ) && !os::pad_held ( state, os::pad_button::LEFT_TRIGGER ), "a wheel's pedals are not triggers" );

	os::evdev_bit_set ( stick.kinds, EVDEV_KINDS / 8, EVDEV_KEY );
	os::evdev_bit_set ( stick.keys, EVDEV_KEYS / 8, EVDEV_BUTTON_JOYSTICK );
	os::evdev_bit_set ( stick.keys, EVDEV_KEYS / 8, EVDEV_BUTTON_JOYSTICK + 1 );
	evdev_test_range ( stick, EVDEV_AXIS_X, 0, 1023, 512 );
	evdev_test_range ( stick, EVDEV_AXIS_Y, 0, 1023, 512 );
	evdev_test_range ( stick, EVDEV_AXIS_THROTTLE, 0, 255, 0 );
	evdev_test_range ( stick, EVDEV_AXIS_RUDDER, 0, 255, 128 );
	os::evdev_describe ( stick, info, layout );
	state = os::pad_state ( );
	os::evdev_apply ( layout, stick, evdev_test_event ( EVDEV_KEY, EVDEV_BUTTON_JOYSTICK + 1, 1 ), state );
	os::evdev_apply ( layout, stick, evdev_test_event ( EVDEV_ABSOLUTE, EVDEV_AXIS_THROTTLE, 255 ), state );
	os::evdev_apply ( layout, stick, evdev_test_event ( EVDEV_ABSOLUTE, EVDEV_AXIS_RUDDER, 0 ), state );
	report.expect ( info.kind == os::pad_kind::FLIGHT_STICK, "a trigger and a throttle make a flight stick" );
	report.expect ( state.buttons == os::pad_bit ( os::pad_extra ( 1 ) ), "buttons with no gamepad name become extra buttons in code order" );
	report.expect ( os::pad_value ( state, os::pad_axis::THROTTLE ) == 1.0f && os::pad_value ( state, os::pad_axis::TWIST ) == -1.0f, "the throttle and the rudder have axes of their own" );

	os::evdev_bit_set ( arcade.kinds, EVDEV_KINDS / 8, EVDEV_KEY );
	os::evdev_bit_set ( arcade.keys, EVDEV_KEYS / 8, EVDEV_BUTTON_SOUTH );

	for ( int32_t i = 0; i < 4; i++ )
		os::evdev_bit_set ( arcade.keys, EVDEV_KEYS / 8, EVDEV_BUTTON_EXTRA_FIRST + i );

	os::evdev_describe ( arcade, info, layout );

	const os::pad_button sides [ 4 ] = { os::pad_button::DPAD_LEFT, os::pad_button::DPAD_RIGHT, os::pad_button::DPAD_UP, os::pad_button::DPAD_DOWN };
	bool dpad = true;

	for ( int32_t i = 0; i < 4; i++ ) {

		os::pad_state one;

		os::evdev_apply ( layout, arcade, evdev_test_event ( EVDEV_KEY, static_cast < uint16_t > ( EVDEV_BUTTON_EXTRA_FIRST + i ), 1 ), one );
		dpad = dpad && one.buttons == os::pad_bit ( sides [ i ] );

	}

	report.expect ( dpad, "a pad with no hat and no d-pad keys sends its d-pad as the first extra buttons" );

	os::evdev_bit_set ( both.keys, EVDEV_KEYS / 8, EVDEV_BUTTON_LEFT_TRIGGER );
	os::evdev_describe ( both, info, layout );
	state = os::pad_state ( );
	os::evdev_apply ( layout, both, evdev_test_event ( EVDEV_KEY, EVDEV_BUTTON_LEFT_TRIGGER, 1 ), state );
	report.same ( static_cast < int64_t > ( state.buttons ), 0, "an analog trigger owns its button, so the digital report presses nothing" );

	both.axes [ 0 ] = 0;
	both.axes [ 1 ] = 0;
	os::evdev_describe ( both, info, layout );
	state = os::pad_state ( );
	os::evdev_apply ( layout, both, evdev_test_event ( EVDEV_KEY, EVDEV_BUTTON_LEFT_TRIGGER, 1 ), state );
	report.expect ( os::pad_held ( state, os::pad_button::LEFT_TRIGGER ) && os::pad_value ( state, os::pad_axis::LEFT_TRIGGER ) == 1.0f, "a digital trigger presses the button and pulls the axis all the way" );

}

void tests::evdev_unpacks_events_and_makes_rumble ( check& report ) {

	os::evdev_event events [ 2 ];
	os::evdev_event out [ 3 ];
	uint8_t bytes [ EVDEV_EVENT_SIZE * 2 + 10 ] = { };

	events [ 0 ] = evdev_test_event ( EVDEV_KEY, EVDEV_BUTTON_SOUTH, 1 );
	events [ 0 ].seconds = 12;
	events [ 0 ].microseconds = 345;
	events [ 1 ] = evdev_test_event ( EVDEV_ABSOLUTE, EVDEV_AXIS_HAT_Y, -1 );
	stock::bytes_copy ( bytes, events, sizeof ( events ) );

	report.same ( os::evdev_unpack ( bytes, sizeof ( bytes ), out, 3 ), 2, "a read holding two and a half events gives two" );
	report.expect ( out [ 0 ].seconds == 12 && out [ 0 ].microseconds == 345 && out [ 0 ].type == EVDEV_KEY && out [ 0 ].code == EVDEV_BUTTON_SOUTH && out [ 0 ].value == 1, "with every field in place" );
	report.expect ( out [ 1 ].type == EVDEV_ABSOLUTE && out [ 1 ].code == EVDEV_AXIS_HAT_Y && out [ 1 ].value == -1, "negative values included" );
	report.same ( os::evdev_unpack ( bytes, sizeof ( bytes ), out, 1 ), 1, "no more than there is room for" );
	report.same ( os::evdev_unpack ( bytes, EVDEV_EVENT_SIZE - 1, out, 3 ), 0, "and none from less than one event" );
	report.same ( os::evdev_unpack ( nullptr, 100, out, 3 ), 0, "or from nothing" );

	os::evdev_rumble_effect effect = os::evdev_rumble ( 1.0f, 0.5f, 250000000ll, -1 );

	report.expect ( effect.type == EVDEV_FORCE_RUMBLE && effect.id == -1 && effect.replay_length == 250, "a rumble asks for a new effect lasting the time in milliseconds" );
	report.expect ( effect.strong == 65535 && effect.weak >= 32767 && effect.weak <= 32768, "the low motor is the strong one and the high motor the weak one" );
	effect = os::evdev_rumble ( -1.0f, 2.0f, 1, 4 );
	report.expect ( effect.strong == 0 && effect.weak == 65535 && effect.id == 4 && effect.replay_length == 1, "strengths stop at the ends, an old effect keeps its id and a moment lasts a millisecond" );
	report.same ( os::evdev_rumble ( 1.0f, 1.0f, 100000000000ll, 0 ).replay_length, EVDEV_LONGEST_RUMBLE, "the longest rumble is what the kernel can hold" );
	report.same ( os::evdev_rumble ( 1.0f, 1.0f, 0, 0 ).replay_length, 0, "and no time asks for one that runs until stopped" );

	os::evdev_pull_effect push = os::evdev_pull ( os::pad_pull::PUSH, -0.5f, -1 );
	os::evdev_pull_effect center = os::evdev_pull ( os::pad_pull::CENTER, 1.0f, 3 );

	report.expect ( push.type == 0x52 && push.id == -1 && push.direction == 0xC000 && push.level == -16384 && push.replay_length == 0, "a push to the left is a constant force against the right that runs until stopped" );
	report.expect ( center.type == 0x53 && center.id == 3 && center.held [ 0 ].left == 32767 && center.held [ 0 ].right == 32767 && center.held [ 0 ].left_most == 65535 && center.held [ 0 ].center == 0, "a full spring pulls back to the middle from both sides" );
	report.same ( os::evdev_pull ( os::pad_pull::DRAG, 0.1f, 0 ).type, 0x55, "and a drag is a damper" );

	os::evdev_abilities wheel = evdev_test_xbox ( );
	os::evdev_layout layout;
	os::pad_info info;

	os::evdev_bit_set ( wheel.forces, EVDEV_FORCES / 8, EVDEV_FORCE_CONSTANT );
	os::evdev_describe ( wheel, info, layout );
	report.expect ( ( info.features & PAD_FEATURE_FORCE ) == 0, "a gamepad is not pulled" );
	os::evdev_bit_set ( wheel.keys, EVDEV_KEYS / 8, EVDEV_BUTTON_WHEEL );
	os::evdev_describe ( wheel, info, layout );
	report.expect ( info.kind == os::pad_kind::WHEEL && ( info.features & PAD_FEATURE_FORCE ) != 0 && layout.pulls [ 0 ] && !layout.pulls [ 1 ] && !layout.pulls [ 2 ], "a wheel is, by the forces it has" );

}

void tests::evdev_tests ( suite& into ) {

	into.add ( "evdev_finds_pads_and_passes_over_other_devices", evdev_finds_pads_and_passes_over_other_devices );
	into.add ( "evdev_names_buttons_by_position", evdev_names_buttons_by_position );
	into.add ( "evdev_reads_sticks_triggers_and_the_hat", evdev_reads_sticks_triggers_and_the_hat );
	into.add ( "evdev_rebuilds_the_state_after_dropped_events", evdev_rebuilds_the_state_after_dropped_events );
	into.add ( "evdev_describes_wheels_sticks_and_extra_buttons", evdev_describes_wheels_sticks_and_extra_buttons );
	into.add ( "evdev_unpacks_events_and_makes_rumble", evdev_unpacks_events_and_makes_rumble );

}