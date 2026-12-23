#include "tests/pad_hub_tests/pad_hub_tests.h"
#include "stock/math/scalar/scalar.h"

constinit tests::pad_hub_fake tests::pad_hub_faked;

uint32_t __stdcall tests::pad_hub_fake_state ( uint32_t slot, os::xinput_report* out ) {

	if ( slot >= XINPUT_SLOTS )
		return XINPUT_NOT_CONNECTED;

	pad_hub_faked.asks [ slot ]++;

	if ( !pad_hub_faked.connected [ slot ] )
		return XINPUT_NOT_CONNECTED;

	*out = pad_hub_faked.reports [ slot ];

	return 0;

}

uint32_t __stdcall tests::pad_hub_fake_set ( uint32_t slot, os::xinput_motors* motors ) {

	if ( slot >= XINPUT_SLOTS || !pad_hub_faked.connected [ slot ] )
		return XINPUT_NOT_CONNECTED;

	pad_hub_faked.motors [ slot ] = *motors;
	pad_hub_faked.motor_calls++;

	return 0;

}

uint32_t __stdcall tests::pad_hub_fake_abilities ( uint32_t slot, uint32_t flags, os::xinput_abilities* out ) {

	if ( slot >= XINPUT_SLOTS || !pad_hub_faked.connected [ slot ] )
		return XINPUT_NOT_CONNECTED;

	*out = os::xinput_abilities ( );
	out->subtype = pad_hub_faked.subtype;
	out->flags = pad_hub_faked.flags;
	out->motors.low = 0xFFFF;
	out->motors.high = 0xFFFF;

	return 0;

}

uint32_t __stdcall tests::pad_hub_fake_battery ( uint32_t slot, uint8_t kind, os::xinput_battery* out ) {

	if ( slot >= XINPUT_SLOTS || !pad_hub_faked.connected [ slot ] )
		return XINPUT_NOT_CONNECTED;

	out->type = pad_hub_faked.battery_type;
	out->level = pad_hub_faked.battery_level;

	return 0;

}

void tests::pad_hub_fake_attach ( os::pad_hub& hub ) {

	pad_hub_faked = pad_hub_fake ( );
	hub.get_state = pad_hub_fake_state;
	hub.set_state = pad_hub_fake_set;
	hub.get_abilities = pad_hub_fake_abilities;
	hub.get_battery = pad_hub_fake_battery;

}

void tests::pads_xinput_reads_every_control ( check& report ) {

	os::xinput_gamepad raw;
	os::pad_state state;

	raw.buttons = 0xF3FF;
	raw.left_trigger = 255;
	raw.right_trigger = 31;
	raw.left_x = -32768;
	raw.left_y = 32767;
	raw.right_x = 16384;
	raw.right_y = 0;
	state.battery = 0.5f;
	os::xinput_read ( raw, os::pad_kind::GAMEPAD, state );

	const os::pad_button every [ 16 ] = { os::pad_button::SOUTH, os::pad_button::EAST, os::pad_button::WEST, os::pad_button::NORTH, os::pad_button::LEFT_SHOULDER, os::pad_button::RIGHT_SHOULDER, os::pad_button::SELECT, os::pad_button::START, os::pad_button::LEFT_STICK, os::pad_button::RIGHT_STICK, os::pad_button::DPAD_UP, os::pad_button::DPAD_DOWN, os::pad_button::DPAD_LEFT, os::pad_button::DPAD_RIGHT, os::pad_button::LEFT_TRIGGER, os::pad_button::RIGHT_TRIGGER };
	bool all = true;

	for ( os::pad_button one : every )
		all = all && os::pad_held ( state, one );

	report.expect ( all, "every XInput button and both triggers press their buttons" );
	report.expect ( !os::pad_held ( state, os::pad_button::HOME ) && !os::pad_held ( state, os::pad_button::TOUCHPAD ), "and nothing else" );
	report.expect ( os::pad_value ( state, os::pad_axis::LEFT_X ) == -1.0f && os::pad_value ( state, os::pad_axis::LEFT_Y ) == 1.0f, "sticks reach both ends, with +Y up" );
	report.expect ( stock::abs ( os::pad_value ( state, os::pad_axis::RIGHT_X ) - 0.5f ) < 0.0001f && os::pad_value ( state, os::pad_axis::RIGHT_Y ) == 0.0f, "and are centered at zero" );
	report.expect ( os::pad_value ( state, os::pad_axis::LEFT_TRIGGER ) == 1.0f && stock::abs ( os::pad_value ( state, os::pad_axis::RIGHT_TRIGGER ) - 31.0f / 255.0f ) < 0.0001f, "triggers run from 0 to 1" );
	report.expect ( state.battery == 0.5f, "reading a report keeps the battery" );

	raw = os::xinput_gamepad ( );
	raw.left_trigger = XINPUT_TRIGGER_THRESHOLD;
	raw.left_x = 32767;
	raw.right_trigger = 200;
	os::xinput_read ( raw, os::pad_kind::GAMEPAD, state );
	report.expect ( state.buttons == os::pad_bit ( os::pad_button::RIGHT_TRIGGER ), "a trigger at the threshold is not pressed yet" );
	os::xinput_read ( raw, os::pad_kind::WHEEL, state );
	report.expect ( os::pad_value ( state, os::pad_axis::STEER ) == 1.0f && stock::abs ( os::pad_value ( state, os::pad_axis::THROTTLE ) - 200.0f / 255.0f ) < 0.0001f && os::pad_value ( state, os::pad_axis::BRAKE ) < 0.12f, "a wheel steers with the stick and drives with the triggers" );

}

void tests::pads_xinput_describes_kinds_and_batteries ( check& report ) {

	report.expect ( os::xinput_kind ( XINPUT_SUBTYPE_GAMEPAD ) == os::pad_kind::GAMEPAD && os::xinput_kind ( XINPUT_SUBTYPE_ARCADE_PAD ) == os::pad_kind::GAMEPAD, "gamepads and arcade pads are gamepads" );
	report.expect ( os::xinput_kind ( XINPUT_SUBTYPE_WHEEL ) == os::pad_kind::WHEEL && os::xinput_kind ( XINPUT_SUBTYPE_FLIGHT_STICK ) == os::pad_kind::FLIGHT_STICK && os::xinput_kind ( XINPUT_SUBTYPE_ARCADE_STICK ) == os::pad_kind::ARCADE_STICK, "wheels and sticks are named" );
	report.expect ( os::xinput_kind ( XINPUT_SUBTYPE_GUITAR_BASS ) == os::pad_kind::GUITAR && os::xinput_kind ( XINPUT_SUBTYPE_DRUM_KIT ) == os::pad_kind::DRUMS && os::xinput_kind ( XINPUT_SUBTYPE_DANCE_PAD ) == os::pad_kind::DANCE_PAD, "and so are the music controllers" );
	report.expect ( os::xinput_kind ( 0x42 ) == os::pad_kind::OTHER, "unknown kinds are other" );

	os::xinput_abilities abilities;
	os::pad_info info;

	abilities.subtype = XINPUT_SUBTYPE_GAMEPAD;
	abilities.flags = XINPUT_CAPS_WIRELESS;
	abilities.motors.low = 0xFFFF;
	os::xinput_describe ( abilities, info );
	report.expect ( info.family == os::pad_family::XINPUT && info.link == os::pad_link::WIRELESS && info.features == ( PAD_FEATURE_RUMBLE | PAD_FEATURE_BATTERY ), "a wireless pad with motors rumbles and has a battery" );
	abilities.flags = 0;
	abilities.motors.low = 0;
	os::xinput_describe ( abilities, info );
	report.expect ( info.link == os::pad_link::WIRED && info.features == 0, "a wired pad without motors has neither" );

	os::pad_state state;
	os::xinput_battery battery;

	battery.type = XINPUT_BATTERY_ALKALINE;
	battery.level = 1;
	os::xinput_read_battery ( battery, state );
	report.expect ( stock::abs ( state.battery - 1.0f / 3.0f ) < 0.0001f, "battery levels become fractions" );
	battery.type = XINPUT_BATTERY_WIRED;
	os::xinput_read_battery ( battery, state );
	report.expect ( state.battery == -1.0f, "a wired pad's battery is unknown" );

	os::xinput_motors motors = os::xinput_motors_for ( 0.5f, 2.0f );

	report.expect ( motors.low == 32768 && motors.high == 65535, "motor strengths are scaled and clamped" );

}

void tests::pads_hub_follows_plugs_presses_and_rumble ( check& report ) {

	os::pad_hub hub;
	int64_t now = PAD_HUB_TEST_SECOND;

	pad_hub_fake_attach ( hub );
	os::pads_poll ( hub, now );
	report.same ( os::pads_connected ( hub ), 0, "no pads, none found" );
	report.expect ( pad_hub_faked.asks [ 0 ] == 1 && pad_hub_faked.asks [ 3 ] == 1, "every slot is asked once" );
	pad_hub_faked.connected [ 2 ] = true;
	pad_hub_faked.reports [ 2 ].packet = 1;
	pad_hub_faked.reports [ 2 ].pad.buttons = XINPUT_A;
	os::pads_poll ( hub, now + PAD_HUB_TEST_SECOND / 2 );
	report.expect ( os::pads_connected ( hub ) == 0 && pad_hub_faked.asks [ 2 ] == 1, "empty slots are asked again only after a second" );
	now += PAD_HUB_TEST_SECOND;
	os::pads_poll ( hub, now );

	os::pad_seat& first = hub.seats [ 0 ];

	report.expect ( os::pads_connected ( hub ) == 1 && first.connected && first.source == 2 && first.info.id == 1 && hub.changes == 1, "a plugged pad takes the first seat" );
	report.expect ( os::pad_held ( first.now, os::pad_button::SOUTH ) && !os::pad_went_down ( first, os::pad_button::SOUTH ), "a button held when the pad arrives is not a press" );
	pad_hub_faked.reports [ 2 ].packet = 2;
	pad_hub_faked.reports [ 2 ].pad.buttons = XINPUT_A | XINPUT_START;
	os::pads_poll ( hub, now + 1 );
	report.expect ( os::pad_went_down ( first, os::pad_button::START ) && !os::pad_went_down ( first, os::pad_button::SOUTH ), "a new button is a press" );
	os::pads_poll ( hub, now + 2 );
	report.expect ( !os::pad_went_down ( first, os::pad_button::START ) && os::pad_held ( first.now, os::pad_button::START ), "for one poll only" );
	report.expect ( pad_hub_faked.asks [ 2 ] == 4, "a connected slot is asked every poll" );

	int64_t lasting = PAD_HUB_TEST_SECOND / 10;

	report.expect ( os::pads_rumble ( hub, 0, 0.5f, 1.0f, lasting, now ), "the pad rumbles" );
	report.expect ( pad_hub_faked.motors [ 2 ].low == 32768 && pad_hub_faked.motors [ 2 ].high == 65535, "with the asked strengths" );
	os::pads_poll ( hub, now + lasting / 2 );
	report.same ( pad_hub_faked.motor_calls, 1, "until its time is up" );
	os::pads_poll ( hub, now + lasting );
	report.expect ( pad_hub_faked.motor_calls == 2 && pad_hub_faked.motors [ 2 ].low == 0 && pad_hub_faked.motors [ 2 ].high == 0 && !first.rumbling, "then it stops" );
	report.expect ( !os::pads_rumble ( hub, 5, 1.0f, 1.0f, lasting, now ) && !os::pads_rumble ( hub, -1, 1.0f, 1.0f, lasting, now ), "empty seats do not rumble" );

	pad_hub_faked.connected [ 0 ] = true;
	pad_hub_faked.reports [ 0 ].packet = 7;
	now += PAD_HUB_TEST_SECOND * 5;
	os::pads_poll ( hub, now );
	report.expect ( os::pads_connected ( hub ) == 2 && hub.seats [ 1 ].source == 0 && hub.seats [ 0 ].source == 2 && hub.seats [ 1 ].info.id == 2, "a second pad takes the next seat and the first keeps its own" );
	report.expect ( stock::abs ( hub.seats [ 0 ].now.battery - 2.0f / 3.0f ) < 0.0001f, "batteries of wireless pads are read" );
	pad_hub_faked.connected [ 2 ] = false;
	os::pads_poll ( hub, now + 1 );
	report.expect ( os::pads_connected ( hub ) == 1 && !hub.seats [ 0 ].connected && hub.seats [ 1 ].connected && hub.changes == 3, "unplugging frees its seat" );
	pad_hub_faked.connected [ 2 ] = true;
	os::pads_poll ( hub, now + PAD_HUB_TEST_SECOND * 2 );
	report.expect ( hub.seats [ 0 ].connected && hub.seats [ 0 ].info.id == 3, "and a pad plugged back in comes back with a new id" );
	os::pads_stop ( hub );
	report.expect ( hub.get_state == nullptr && os::pads_connected ( hub ) == 0, "stopping forgets everything" );

}

void tests::pads_presses_between_frames_keep_their_moments ( check& report ) {

	os::pad_reader reader;
	os::pad_readings read;
	input::device_frame frame;
	os::xinput_report& given = pad_hub_faked.reports [ 1 ];

	pad_hub_fake_attach ( reader.hub );
	pad_hub_faked.connected [ 1 ] = true;
	given.pad.left_x = 16384;

	for ( int64_t at = 0; at < 16; at++ ) {

		given.packet = at < 5 ? 1 : at < 8 ? 2 : 3;
		given.pad.buttons = at >= 5 && at < 8 ? XINPUT_A : 0;
		os::pads_reading_poll ( reader, PAD_HUB_TEST_SECOND + at * 1000000 );

	}

	os::pads_reading_take ( reader, read );
	input::devices_sample ( nullptr, read, PAD_HUB_TEST_SECOND + 16000000, frame );

	const input::device_change* down = nullptr;
	const input::device_change* up = nullptr;

	for ( int32_t i = 0; i < frame.changes.count; i++ ) {

		const input::device_change& one = frame.changes.changes [ i ];

		if ( one.kind == input::change_kind::PAD_BUTTON )
			( one.down ? down : up ) = &one;

	}

	report.expect ( down && up && down->time == PAD_HUB_TEST_SECOND + 5000000 && up->time == PAD_HUB_TEST_SECOND + 8000000, "a button held for 3 ms between two frames goes down after 5 ms and up after 8" );
	report.expect ( frame.changes.count == 3 && frame.connected [ 0 ] && !os::pad_held ( frame.pads [ 0 ], os::pad_button::SOUTH ) && stock::abs ( os::pad_value ( frame.pads [ 0 ], os::pad_axis::LEFT_X ) - 0.5f ) < 0.0001f, "beside the stick there is nothing else, and the frame ends with the button up" );

	input::device_frame later;

	os::pads_reading_take ( reader, read );
	input::devices_sample ( nullptr, read, PAD_HUB_TEST_SECOND + 32000000, later );
	report.expect ( read.reports.empty ( ) && later.connected [ 0 ] && later.changes.count == 1 && later.changes.changes [ 0 ].time == PAD_HUB_TEST_SECOND + 32000000, "a frame that starts later finds the stick where it is held" );

	pad_hub_faked.connected [ 1 ] = false;
	os::pads_reading_poll ( reader, PAD_HUB_TEST_SECOND + 40000000 );
	os::pads_reading_take ( reader, read );
	input::devices_sample ( nullptr, read, PAD_HUB_TEST_SECOND + 48000000, later );
	report.expect ( !later.connected [ 0 ] && os::pad_value ( later.pads [ 0 ], os::pad_axis::LEFT_X ) == 0.0f, "and a pad pulled out lets everything go" );

}

void tests::pads_that_pour_in_keep_every_press ( check& report ) {

	input::change_log log;
	os::pad_state before;
	os::pad_state after;

	for ( int32_t i = 1; i <= 2000; i++ ) {

		after.axes [ 0 ] = static_cast < float > ( i ) / 2000.0f;
		after.axes [ 1 ] = -after.axes [ 0 ];

		if ( i % 200 == 0 )
			after.buttons ^= os::pad_bit ( os::pad_button::SOUTH );

		input::devices_pad ( before, after, 0, i * 1000000ll, log );
		before = after;

	}

	int32_t presses = 0;
	float x = 0.0f;
	bool joined = true;

	for ( int32_t i = 0; i < log.count; i++ ) {

		const input::device_change& one = log.changes [ i ];

		presses += one.kind == input::change_kind::PAD_BUTTON ? 1 : 0;

		if ( one.kind != input::change_kind::PAD_AXIS || one.code != 0 )
			continue;

		joined = joined && one.before == x;
		x = one.after;

	}

	report.expect ( presses == 10 && log.lost == 0, "two seconds of a moving stick in one frame lose none of the 10 presses and releases" );
	report.expect ( joined && x == 1.0f, "and the stick's path has no gap in it" );

}

void tests::pads_hub_opens_the_system_reader ( check& report ) {

	os::pad_hub hub;
	bool opened = os::pads_start ( hub );

	report.expect ( !opened || hub.get_state != nullptr || hub.devices != nullptr, "an opened reader can ask for state" );
	os::pads_poll ( hub, PAD_HUB_TEST_SECOND );
	report.expect ( os::pads_connected ( hub ) >= 0 && os::pads_connected ( hub ) <= PAD_HUB_SEATS, "and finds no more pads than there are seats" );
	os::pads_stop ( hub );
	report.expect ( hub.library == nullptr && hub.devices == nullptr, "stopping lets the library and the devices go" );

}

void tests::pad_hub_tests ( suite& into ) {

	into.add ( "pads_xinput_reads_every_control", pads_xinput_reads_every_control );
	into.add ( "pads_xinput_describes_kinds_and_batteries", pads_xinput_describes_kinds_and_batteries );
	into.add ( "pads_hub_follows_plugs_presses_and_rumble", pads_hub_follows_plugs_presses_and_rumble );
	into.add ( "pads_presses_between_frames_keep_their_moments", pads_presses_between_frames_keep_their_moments );
	into.add ( "pads_that_pour_in_keep_every_press", pads_that_pour_in_keep_every_press );
	into.add ( "pads_hub_opens_the_system_reader", pads_hub_opens_the_system_reader );

}