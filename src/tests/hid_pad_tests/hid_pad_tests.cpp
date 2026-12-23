#include "tests/hid_pad_tests/hid_pad_tests.h"
#include "os/devices/pads/generic/generic.h"
#include "os/devices/pads/sony/sony.h"
#include "stock/math/scalar/scalar.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/numbers/random/random.h"

void tests::hid_pad_bench::axis ( uint32_t usage, int32_t least, int32_t most, int32_t bits ) {

	pad.controls.push ( { usage, least, most, bits, 1, false } );

}

void tests::hid_pad_bench::buttons ( int32_t count ) {

	for ( int32_t i = 1; i <= count; i++ )
		pad.controls.push ( { HID_USAGE( HID_PAGE_BUTTON, i ), 0, 1, 1, 1, true } );

}

void tests::hid_pad_bench::describe ( uint32_t application, uint16_t vendor, uint16_t product ) {

	pad.application = application;
	pad.vendor = vendor;
	pad.product = product;
	os::hid_pad_describe ( pad, stock::text ( "bench" ), info );

}

bool tests::hid_pad_bench::take ( ) {

	bool taken = os::hid_pad_take ( pad, 1, data.data ( ), data.count ( ), state );

	data.clear ( );

	return taken;

}

void tests::hid_pad_bench::set ( int32_t control, uint32_t value ) {

	data.push ( { static_cast < uint16_t > ( control ), 0, value } );

}

float tests::hid_pad_bench::at ( os::pad_axis which ) {

	return os::pad_value ( state, which );

}

void tests::a_flight_stick_flies ( check& report ) {

	hid_pad_bench bench;

	bench.axis ( HID_USAGE( HID_PAGE_DESKTOP, 0x30 ), 0, 1023, 10 );
	bench.axis ( HID_USAGE( HID_PAGE_DESKTOP, 0x31 ), 0, 1023, 10 );
	bench.axis ( HID_USAGE( HID_PAGE_DESKTOP, 0x35 ), 0, 255, 8 );
	bench.axis ( HID_USAGE( HID_PAGE_DESKTOP, 0x36 ), 0, 255, 8 );
	bench.axis ( GENERIC_USAGE_HAT, 0, 7, 4 );
	bench.buttons ( 12 );
	bench.describe ( GENERIC_USAGE_JOYSTICK, 0x046D, 0xC215 );
	report.expect ( bench.info.kind == os::pad_kind::FLIGHT_STICK, "a joystick that twists is a flight stick" );

	bench.set ( 0, 1023 );
	bench.set ( 1, 0 );
	bench.set ( 2, 255 );
	bench.set ( 3, 0 );
	bench.set ( 4, 2 );
	bench.set ( 5, 1 );
	report.expect ( bench.take ( ) && bench.at ( os::pad_axis::LEFT_X ) == 1.0f && bench.at ( os::pad_axis::LEFT_Y ) == 1.0f && bench.at ( os::pad_axis::TWIST ) == 1.0f, "pushed right, forward and twisted right, each reads 1" );
	report.expect ( bench.at ( os::pad_axis::THROTTLE ) == 1.0f, "a lever pushed away from the player is full throttle, though it reports 0 there" );
	report.expect ( os::pad_held ( bench.state, os::pad_button::DPAD_RIGHT ) && !os::pad_held ( bench.state, os::pad_button::DPAD_UP ) && os::pad_held ( bench.state, os::pad_button::SOUTH ), "the hat points right and the trigger is down" );

	bench.set ( 4, 8 );
	bench.take ( );
	report.expect ( !os::pad_held ( bench.state, os::pad_button::DPAD_RIGHT ), "a hat past its last direction points nowhere" );

	bench.set ( 4, 4 );
	bench.take ( );
	bench.set ( 3, 255 );
	bench.take ( );
	report.expect ( bench.at ( os::pad_axis::THROTTLE ) == 0.0f && !os::pad_held ( bench.state, os::pad_button::DPAD_DOWN ) && !os::pad_held ( bench.state, os::pad_button::SOUTH ), "pulled back it is 0, and a hat or a button the report leaves out is let go" );
	report.expect ( bench.at ( os::pad_axis::LEFT_X ) == 1.0f, "an axis the report leaves out stays where it was" );
	report.expect ( !os::hid_pad_take ( bench.pad, 9, nullptr, 0, bench.state ), "a report the stick never described is left alone" );

}

void tests::a_wheel_steers_and_its_pedals_press ( check& report ) {

	hid_pad_bench bench;

	bench.axis ( HID_USAGE( HID_PAGE_DESKTOP, 0x30 ), 0, 65535, 16 );
	bench.axis ( HID_USAGE( HID_PAGE_DESKTOP, 0x31 ), 0, 255, 8 );
	bench.axis ( HID_USAGE( HID_PAGE_DESKTOP, 0x32 ), 0, 255, 8 );
	bench.axis ( HID_USAGE( HID_PAGE_DESKTOP, 0x35 ), 0, 255, 8 );
	bench.describe ( GENERIC_USAGE_JOYSTICK, 0x046D, 0xC24F );
	report.expect ( bench.info.kind == os::pad_kind::WHEEL, "a wheel is known by its maker and model" );

	bench.set ( 0, 0 );
	bench.set ( 1, 255 );
	bench.set ( 2, 0 );
	bench.set ( 3, 204 );
	bench.take ( );
	report.expect ( bench.at ( os::pad_axis::STEER ) == -1.0f && bench.at ( os::pad_axis::THROTTLE ) == 1.0f && bench.at ( os::pad_axis::CLUTCH ) == 0.0f, "turned fully left with the gas down and the clutch up, whose pedals report 255 when they are up" );
	report.close ( bench.at ( os::pad_axis::BRAKE ), 0.2, 0.0001, "and the brake a fifth of the way down" );

	hid_pad_bench other;

	other.axis ( HID_USAGE( HID_PAGE_SIMULATION, 0xC8 ), -32767, 32767, 16 );
	other.axis ( HID_USAGE( HID_PAGE_SIMULATION, 0xC4 ), 0, 255, 8 );
	other.describe ( GENERIC_USAGE_JOYSTICK, 0x1234, 0x0001 );
	other.set ( 0, 0x8001 );
	other.set ( 1, 255 );
	other.take ( );
	report.expect ( other.info.kind == os::pad_kind::WHEEL && other.at ( os::pad_axis::STEER ) == -1.0f && other.at ( os::pad_axis::THROTTLE ) == 1.0f, "an unknown wheel that names its steering and its gas needs no table, and a negative reading keeps its sign" );

}

void tests::a_plain_pad_reads_by_its_own_description ( check& report ) {

	hid_pad_bench two;

	const int32_t first [ 4 ] = { 0x30, 0x31, 0x32, 0x35 };
	const int32_t second [ 5 ] = { 0x30, 0x31, 0x33, 0x34, 0x32 };

	for ( int32_t usage : first )
		two.axis ( HID_USAGE( HID_PAGE_DESKTOP, usage ), 0, 255, 8 );

	two.describe ( GENERIC_USAGE_JOYSTICK, 0x0079, 0x0006 );
	two.set ( 2, 255 );
	two.set ( 3, 255 );
	two.take ( );
	report.expect ( two.info.kind == os::pad_kind::GAMEPAD && two.at ( os::pad_axis::RIGHT_X ) == 1.0f && two.at ( os::pad_axis::RIGHT_Y ) == -1.0f, "a pad that calls itself a joystick has its right stick on Z and its turn" );

	hid_pad_bench turned;

	for ( int32_t usage : second )
		turned.axis ( HID_USAGE( HID_PAGE_DESKTOP, usage ), 0, 255, 8 );

	turned.describe ( GENERIC_USAGE_GAMEPAD, 0x0079, 0x0011 );
	turned.set ( 2, 0 );
	turned.set ( 3, 0 );
	turned.set ( 4, 255 );
	turned.take ( );
	report.expect ( turned.at ( os::pad_axis::RIGHT_X ) == -1.0f && turned.at ( os::pad_axis::RIGHT_Y ) == 1.0f && turned.at ( os::pad_axis::LEFT_TRIGGER ) == 0.0f, "one without that turn has its right stick on the two others" );

}

void tests::odd_descriptions_and_reports_stay_in_range ( check& report ) {

	stock::random_state dice = stock::random_seeded ( 1911 );
	int32_t outside = 0;

	for ( int32_t i = 0; i < 4000; i++ ) {

		hid_pad_bench bench;
		int32_t count = static_cast < int32_t > ( stock::random_below ( dice, 12 ) );

		for ( int32_t c = 0; c < count; c++ ) {

			os::hid_control made;

			made.usage = HID_USAGE( stock::random_below ( dice, 13 ), 0x30 + stock::random_below ( dice, 160 ) );
			made.least = static_cast < int32_t > ( stock::random_next ( dice ) );
			made.most = static_cast < int32_t > ( stock::random_next ( dice ) );
			made.bits = static_cast < int32_t > ( stock::random_below ( dice, 40 ) );
			made.report = 1;
			made.button = stock::random_below ( dice, 2 ) == 0;
			bench.pad.controls.push ( made );

		}

		bench.describe ( stock::random_below ( dice, 2 ) == 0 ? GENERIC_USAGE_JOYSTICK : GENERIC_USAGE_GAMEPAD, 0x046D, 0xC24F );

		for ( int32_t d = 0; d < 20; d++ )
			bench.set ( static_cast < int32_t > ( stock::random_below ( dice, 16 ) ), static_cast < uint32_t > ( stock::random_next ( dice ) ) );

		bench.take ( );

		for ( float one : bench.state.axes )
			outside += one >= -1.0f && one <= 1.0f ? 0 : 1;

	}

	report.same ( outside, 0, "no description, and no reading outside its own range, moves an axis past its end" );

}

void tests::rumble_is_written_for_each_pad_and_link ( check& report ) {

	uint8_t out [ HID_PAD_OUTPUT ];
	os::hid_pad pad;
	os::pad_dress plain;

	pad.family = os::pad_family::DUALSHOCK;
	pad.link = os::pad_link::WIRED;
	report.same ( os::hid_pad_tell ( pad, 1.0f, 0.2f, plain, out ), 32, "a DualShock 4 on a cable takes 32 bytes" );
	report.expect ( out [ 0 ] == 0x05 && out [ 1 ] == 1 && out [ 4 ] == 51 && out [ 5 ] == 255 && out [ 6 ] == 0, "with the weak motor before the strong one, and leaves the light alone" );

	pad.link = os::pad_link::WIRELESS;
	report.same ( os::hid_pad_tell ( pad, 1.0f, 0.2f, plain, out ), 78, "and 78 over Bluetooth" );
	report.expect ( out [ 0 ] == 0x11 && out [ 1 ] == 0xC0 && out [ 3 ] == 1 && out [ 6 ] == 51 && out [ 7 ] == 255 && os::sony_crc_fits ( SONY_CRC_OUTPUT, out, 78 ), "which end in a checksum" );

	pad.family = os::pad_family::DUALSENSE;
	report.same ( os::hid_pad_tell ( pad, 0.0f, 1.0f, plain, out ), 78, "a DualSense takes 78 over Bluetooth" );
	report.expect ( out [ 0 ] == 0x31 && out [ 1 ] == 0x00 && out [ 2 ] == 0x10 && out [ 3 ] == 15 && out [ 5 ] == 255 && out [ 6 ] == 0 && os::sony_crc_fits ( SONY_CRC_OUTPUT, out, 78 ), "numbered from 0" );
	os::hid_pad_tell ( pad, 0.0f, 0.0f, plain, out );
	report.same ( out [ 1 ], 0x10, "and up by one each time" );

	pad.link = os::pad_link::WIRED;
	report.expect ( os::hid_pad_tell ( pad, 0.5f, 0.0f, plain, out ) == 48 && out [ 0 ] == 0x02 && out [ 1 ] == 15 && out [ 11 ] == 0x05 && out [ 22 ] == 0x05 && out [ 3 ] == 0 && out [ 4 ] == 128, "and 48 on a cable, with both triggers loose" );

	pad.family = os::pad_family::GENERIC;
	report.same ( os::hid_pad_tell ( pad, 1.0f, 1.0f, plain, out ), 0, "a pad with no known motors is sent nothing" );

}

void tests::lights_and_trigger_feel_are_written ( check& report ) {

	const uint8_t stiff [ 7 ] = { 0x21, 0xF0, 0x03, 0x00, 0xB0, 0x6D, 0x1B };
	const uint8_t snap [ 4 ] = { 0x25, 0x44, 0x00, 0x07 };
	uint8_t out [ HID_PAD_OUTPUT ];
	uint8_t feel [ SONY_TRIGGER_SIZE ];
	os::hid_pad pad;
	os::pad_dress dress;

	os::dualsense_trigger ( { os::trigger_feel::STIFF, 0.4f, 1.0f, 0.5f }, feel );
	report.expect ( stock::bytes_equal ( feel, stiff, sizeof ( stiff ) ), "stiff from 40% on is the zones 4 to 9, each with 3 for a strength of 4 in 8" );
	os::dualsense_trigger ( { os::trigger_feel::SNAP, 0.2f, 0.6f, 1.0f }, feel );
	report.expect ( stock::bytes_equal ( feel, snap, sizeof ( snap ) ), "a snap marks the zones it starts and gives way in" );
	os::dualsense_trigger ( { os::trigger_feel::BUZZ, 0.9f, 1.0f, 0.125f, 40.0f }, feel );
	report.expect ( feel [ 0 ] == 0x26 && feel [ 1 ] == 0 && feel [ 2 ] == 2 && feel [ 9 ] == 40, "a buzz carries its rate" );
	os::dualsense_trigger ( { os::trigger_feel::STIFF, 0.0f, 1.0f, 0.0f }, feel );
	report.same ( feel [ 0 ], 0x05, "and no strength is loose" );

	dress.lit = true;
	dress.light [ 0 ] = 1.0f;
	dress.light [ 2 ] = 0.2f;
	dress.left = { os::trigger_feel::SNAP, 0.2f, 0.6f, 1.0f };
	pad.family = os::pad_family::DUALSENSE;
	pad.link = os::pad_link::WIRED;
	os::hid_pad_tell ( pad, 0.0f, 0.0f, dress, out );
	report.expect ( out [ 2 ] == 4 && out [ 39 ] == 2 && out [ 42 ] == 2 && out [ 45 ] == 255 && out [ 46 ] == 0 && out [ 47 ] == 51, "the first color takes the light over from the pad" );
	report.expect ( out [ 11 ] == 0x05 && stock::bytes_equal ( out + 22, snap, sizeof ( snap ) ), "and only the left trigger snaps" );
	os::hid_pad_tell ( pad, 0.0f, 0.0f, dress, out );
	report.expect ( out [ 39 ] == 0 && out [ 45 ] == 255, "which is done once" );

	pad.family = os::pad_family::DUALSHOCK;
	os::hid_pad_tell ( pad, 0.0f, 0.0f, dress, out );
	report.expect ( out [ 1 ] == 3 && out [ 6 ] == 255 && out [ 7 ] == 0 && out [ 8 ] == 51, "a DualShock 4 takes the color beside its motors" );

}

void tests::a_switch_pad_is_asked_for_full_reports ( check& report ) {

	const uint8_t still [ 8 ] = { 0x00, 0x01, 0x40, 0x40, 0x00, 0x01, 0x40, 0x40 };
	uint8_t out [ SWITCH_ASK_SIZE ];
	bool quiet = true;

	os::switch_ask ( 17, SWITCH_ASK_MODE, SWITCH_FULL_REPORT, out );

	for ( int32_t i = 0; i < 8; i++ )
		quiet = quiet && out [ 2 + i ] == still [ i ];

	report.expect ( out [ 0 ] == 0x01 && out [ 1 ] == 1 && out [ 10 ] == 0x03 && out [ 11 ] == 0x30, "the pad is asked for its full reports, under a number of four bits" );
	report.expect ( quiet, "and the same report keeps both motors still" );

}

void tests::hid_pad_tests ( suite& into ) {

	into.add ( "a_flight_stick_flies", a_flight_stick_flies );
	into.add ( "a_wheel_steers_and_its_pedals_press", a_wheel_steers_and_its_pedals_press );
	into.add ( "a_plain_pad_reads_by_its_own_description", a_plain_pad_reads_by_its_own_description );
	into.add ( "odd_descriptions_and_reports_stay_in_range", odd_descriptions_and_reports_stay_in_range );
	into.add ( "rumble_is_written_for_each_pad_and_link", rumble_is_written_for_each_pad_and_link );
	into.add ( "lights_and_trigger_feel_are_written", lights_and_trigger_feel_are_written );
	into.add ( "a_switch_pad_is_asked_for_full_reports", a_switch_pad_is_asked_for_full_reports );

}