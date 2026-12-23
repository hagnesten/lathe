#include "tests/pads_tests/pads_tests.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/essentials/endian/endian.h"
#include "stock/codecs/crc/crc.h"
#include "stock/strings/writer/writer.h"
#include "os/process/console/console.h"
#include "os/devices/pads/pad_state/pad_state.h"
#include "os/devices/pads/pad_rest/pad_rest.h"
#include "os/devices/pads/pad_layout/pad_layout.h"
#include "os/devices/pads/sony/sony.h"
#include "os/devices/pads/switch_pro/switch_pro.h"
#include "os/devices/pads/generic/generic.h"
#include "os/devices/hid/report_descriptor/report_descriptor.h"

void tests::pads_dualshock_blank ( uint8_t* report, bool bluetooth ) {

	int32_t size = bluetooth ? DUALSHOCK_BLUETOOTH_SIZE : DUALSHOCK_USB_SIZE;
	uint8_t* common = report + ( bluetooth ? 3 : 1 );

	stock::bytes_zero ( report, size );
	report [ 0 ] = bluetooth ? DUALSHOCK_BLUETOOTH_REPORT : DUALSHOCK_USB_REPORT;

	if ( bluetooth )
		report [ 1 ] = 0xC0;

	for ( int32_t i = 0; i < 4; i++ )
		common [ i ] = 128;

	common [ 4 ] = 0x08;
	common [ 34 ] = 0x80;
	common [ 38 ] = 0x80;

}

void tests::pads_dualsense_blank ( uint8_t* report, bool bluetooth ) {

	int32_t size = bluetooth ? DUALSENSE_BLUETOOTH_SIZE : DUALSENSE_USB_SIZE;
	uint8_t* common = report + ( bluetooth ? 2 : 1 );

	stock::bytes_zero ( report, size );
	report [ 0 ] = bluetooth ? DUALSENSE_BLUETOOTH_REPORT : DUALSENSE_USB_REPORT;

	for ( int32_t i = 0; i < 4; i++ )
		common [ i ] = 128;

	common [ 7 ] = 0x08;
	common [ 32 ] = 0x80;
	common [ 36 ] = 0x80;

}

void tests::pads_switch_blank ( uint8_t* report ) {

	stock::bytes_zero ( report, SWITCH_FULL_SIZE );
	report [ 0 ] = SWITCH_FULL_REPORT;

	for ( int32_t stick = 0; stick < 2; stick++ ) {

		report [ 6 + stick * 3 ] = 0x00;
		report [ 7 + stick * 3 ] = 0x08;
		report [ 8 + stick * 3 ] = 0x80;

	}

}

int32_t tests::pads_gamepad_descriptor ( uint8_t* out ) {

	const uint8_t bytes [ ] = {

		0x05, 0x01, 0x09, 0x05, 0xA1, 0x01,
		0x85, 0x01,
		0x05, 0x09, 0x19, 0x01, 0x29, 0x10, 0x15, 0x00, 0x25, 0x01, 0x75, 0x01, 0x95, 0x10, 0x81, 0x02,
		0x05, 0x01, 0x09, 0x39, 0x15, 0x00, 0x25, 0x07, 0x35, 0x00, 0x46, 0x3B, 0x01, 0x65, 0x14, 0x75, 0x04, 0x95, 0x01, 0x81, 0x42,
		0x75, 0x04, 0x95, 0x01, 0x81, 0x03,
		0x65, 0x00, 0x09, 0x30, 0x09, 0x31, 0x09, 0x32, 0x09, 0x35, 0x15, 0x00, 0x26, 0xFF, 0x00, 0x75, 0x08, 0x95, 0x04, 0x81, 0x02,
		0x09, 0x33, 0x09, 0x34, 0x75, 0x08, 0x95, 0x02, 0x81, 0x02,
		0x85, 0x02, 0x06, 0x00, 0xFF, 0x09, 0x01, 0x15, 0x00, 0x26, 0xFF, 0x00, 0x75, 0x08, 0x95, 0x04, 0x91, 0x02,
		0xC0

	};

	stock::bytes_copy ( out, bytes, sizeof ( bytes ) );

	return static_cast < int32_t > ( sizeof ( bytes ) );

}

uint32_t tests::pads_next_random ( uint32_t& seed ) {

	seed = seed * 1664525u + 1013904223u;

	return seed >> 8;

}

void tests::pads_skipped ( const char* test, const char* why ) {

	skip_now ( why );

}

void tests::pads_helpers_map_ranges_hats_and_names ( check& report ) {

	report.close ( os::pad_stick ( 0, 0, 255 ), -1.0, 0.0, "an 8-bit stick at 0 is fully left" );
	report.close ( os::pad_stick ( 255, 0, 255 ), 1.0, 0.0, "an 8-bit stick at 255 is fully right" );
	report.close ( os::pad_stick ( 128, 0, 255 ), 0.0, 0.0, "an 8-bit stick at 128 is exactly centered" );
	report.close ( os::pad_stick ( -32768, -32768, 32767 ), -1.0, 0.0, "a signed 16-bit stick reaches -1" );
	report.close ( os::pad_stick ( 32767, -32768, 32767 ), 1.0, 0.0, "and 1" );
	report.close ( os::pad_stick ( 0, -32768, 32767 ), 0.0, 0.0, "and centers on 0" );
	report.close ( os::pad_stick ( 2048, 0, 4095 ), 0.0, 0.0, "a 12-bit stick centers on 2048" );
	report.close ( os::pad_stick ( 300, 0, 255 ), 1.0, 0.0, "values past the range are clamped" );
	report.close ( os::pad_stick ( 5, 7, 7 ), 0.0, 0.0, "an empty range reads as centered" );
	report.close ( os::pad_fraction ( 51, 0, 255 ), 0.2, 0.000001, "a trigger reads as a fraction of its range" );
	report.close ( os::pad_fraction ( -5, 0, 255 ), 0.0, 0.0, "a trigger below its range reads 0" );

	bool hats = true;

	for ( int32_t way = 0; way < 8; way++ ) {

		os::pad_state state;

		os::pad_hat_press ( state, way );
		hats = hats && os::pad_hat_direction ( state ) == way;

	}

	report.expect ( hats, "every hat direction presses the d-pad and reads back" );

	os::pad_state state;

	os::pad_hat_press ( state, 3 );
	os::pad_hat_press ( state, PAD_HAT_CENTER );
	report.same ( static_cast < int64_t > ( state.buttons ), 0, "a centered hat releases the d-pad" );
	os::pad_hat_press ( state, 9 );
	report.same ( os::pad_hat_direction ( state ), PAD_HAT_CENTER, "a hat value past 7 is centered" );

	bool named = true;

	for ( int32_t at = 0; at < static_cast < int32_t > ( os::pad_button::COUNT ); at++ )
		named = named && os::pad_button_named ( os::pad_button_name ( static_cast < os::pad_button > ( at ) ) ) == static_cast < os::pad_button > ( at );

	for ( int32_t at = 0; at < static_cast < int32_t > ( os::pad_axis::COUNT ); at++ )
		named = named && os::pad_axis_named ( os::pad_axis_name ( static_cast < os::pad_axis > ( at ) ) ) == static_cast < os::pad_axis > ( at );

	report.expect ( named, "every button and axis name reads back to itself" );
	report.expect ( os::pad_button_named ( "nothing" ) == os::pad_button::NONE && os::pad_axis_named ( nullptr ) == os::pad_axis::NONE, "unknown names are none" );
	report.expect ( os::pad_extra ( PAD_EXTRA_COUNT ) == os::pad_button::NONE && os::pad_bit ( os::pad_button::NONE ) == 0, "extra buttons stop at the count and none has no bit" );

}

void tests::pads_dualshock_usb_reads_every_control ( check& report ) {

	uint8_t bytes [ DUALSHOCK_USB_SIZE ];
	os::pad_button faces [ 4 ] = { os::pad_button::WEST, os::pad_button::SOUTH, os::pad_button::EAST, os::pad_button::NORTH };
	os::pad_button shoulders [ 8 ] = { os::pad_button::LEFT_SHOULDER, os::pad_button::RIGHT_SHOULDER, os::pad_button::LEFT_TRIGGER, os::pad_button::RIGHT_TRIGGER, os::pad_button::SELECT, os::pad_button::START, os::pad_button::LEFT_STICK, os::pad_button::RIGHT_STICK };
	bool each = true;

	for ( int32_t bit = 0; bit < 4; bit++ ) {

		os::pad_state state;

		pads_dualshock_blank ( bytes, false );
		bytes [ 5 ] = static_cast < uint8_t > ( 0x08 | ( 0x10 << bit ) );
		each = each && os::dualshock_read ( bytes, sizeof ( bytes ), state ) && state.buttons == os::pad_bit ( faces [ bit ] );

	}

	for ( int32_t bit = 0; bit < 8; bit++ ) {

		os::pad_state state;

		pads_dualshock_blank ( bytes, false );
		bytes [ 6 ] = static_cast < uint8_t > ( 1 << bit );
		each = each && os::dualshock_read ( bytes, sizeof ( bytes ), state ) && state.buttons == os::pad_bit ( shoulders [ bit ] );

	}

	report.expect ( each, "every face and shoulder bit presses exactly its own button" );

	os::pad_state state;

	pads_dualshock_blank ( bytes, false );
	bytes [ 7 ] = 0x01;
	os::dualshock_read ( bytes, sizeof ( bytes ), state );
	report.expect ( state.buttons == os::pad_bit ( os::pad_button::HOME ), "the PS bit is home" );
	bytes [ 7 ] = 0x02;
	os::dualshock_read ( bytes, sizeof ( bytes ), state );
	report.expect ( state.buttons == os::pad_bit ( os::pad_button::TOUCHPAD ), "the pad click is the touchpad button" );
	bytes [ 7 ] = 0xFC;
	os::dualshock_read ( bytes, sizeof ( bytes ), state );
	report.same ( static_cast < int64_t > ( state.buttons ), 0, "the report counter presses nothing" );

	bool hats = true;

	for ( int32_t hat = 0; hat < 16; hat++ ) {

		pads_dualshock_blank ( bytes, false );
		bytes [ 5 ] = static_cast < uint8_t > ( hat );
		os::dualshock_read ( bytes, sizeof ( bytes ), state );
		hats = hats && os::pad_hat_direction ( state ) == ( hat <= 7 ? hat : PAD_HAT_CENTER );

	}

	report.expect ( hats, "hat values 0 to 7 are the eight directions and 8 to 15 are centered" );

	pads_dualshock_blank ( bytes, false );
	bytes [ 1 ] = 0;
	bytes [ 2 ] = 0;
	bytes [ 3 ] = 255;
	bytes [ 4 ] = 255;
	bytes [ 8 ] = 255;
	bytes [ 9 ] = 0;
	os::dualshock_read ( bytes, sizeof ( bytes ), state );
	report.close ( os::pad_value ( state, os::pad_axis::LEFT_X ), -1.0, 0.0, "left stick fully left" );
	report.close ( os::pad_value ( state, os::pad_axis::LEFT_Y ), 1.0, 0.0, "left stick fully up reads +1" );
	report.close ( os::pad_value ( state, os::pad_axis::RIGHT_X ), 1.0, 0.0, "right stick fully right" );
	report.close ( os::pad_value ( state, os::pad_axis::RIGHT_Y ), -1.0, 0.0, "right stick fully down reads -1" );
	report.close ( os::pad_value ( state, os::pad_axis::LEFT_TRIGGER ), 1.0, 0.0, "left trigger fully in" );
	report.close ( os::pad_value ( state, os::pad_axis::RIGHT_TRIGGER ), 0.0, 0.0, "right trigger out" );
	pads_dualshock_blank ( bytes, false );
	os::dualshock_read ( bytes, sizeof ( bytes ), state );
	report.expect ( os::pad_value ( state, os::pad_axis::LEFT_X ) == 0.0f && os::pad_value ( state, os::pad_axis::RIGHT_Y ) == 0.0f, "sticks at 128 are centered" );

	stock::write_le16 ( bytes + 13, 16384 );
	stock::write_le16 ( bytes + 17, static_cast < uint16_t > ( -16384 ) );
	stock::write_le16 ( bytes + 19, 8192 );
	stock::write_le16 ( bytes + 23, static_cast < uint16_t > ( -8192 ) );
	bytes [ 30 ] = 0x05;
	bytes [ 33 ] = 1;
	bytes [ 35 ] = 0x05;
	bytes [ 36 ] = 0x7F;
	bytes [ 37 ] = 0xD7;
	bytes [ 38 ] = 58;
	os::dualshock_read ( bytes, sizeof ( bytes ), state );
	report.close ( state.gyro [ 0 ], 1000.0 * 0.017453292519943295, 0.0001, "gyro counts become radians per second" );
	report.close ( state.gyro [ 2 ], -1000.0 * 0.017453292519943295, 0.0001, "negative gyro counts keep their sign" );
	report.close ( state.acceleration [ 0 ], 9.80665, 0.00001, "8192 acceleration counts are one g" );
	report.close ( state.acceleration [ 2 ], -9.80665, 0.00001, "and -8192 are minus one g" );
	report.close ( state.battery, 0.55, 0.00001, "battery level 5 is 55 percent" );
	report.expect ( !state.charging, "without the cable it is not charging" );
	report.expect ( state.touches [ 0 ].down && state.touches [ 0 ].id == 5, "the first touch is down with its id" );
	report.expect ( state.touches [ 0 ].x == 1.0f && state.touches [ 0 ].y == 1.0f, "the far corner of the touchpad is 1, 1" );
	report.expect ( !state.touches [ 1 ].down, "the second touch is up" );
	bytes [ 30 ] = 0x15;
	os::dualshock_read ( bytes, sizeof ( bytes ), state );
	report.expect ( state.charging && state.battery > 0.5f, "with the cable it charges" );
	bytes [ 30 ] = 0x1B;
	os::dualshock_read ( bytes, sizeof ( bytes ), state );
	report.expect ( !state.charging && state.battery == 1.0f, "level 11 on the cable is full" );
	bytes [ 33 ] = 0;
	os::dualshock_read ( bytes, sizeof ( bytes ), state );
	report.expect ( !state.touches [ 0 ].down, "no touch packets means no touches" );
	report.expect ( os::dualshock_read ( bytes, SONY_BASIC_SIZE, state ), "a short report 1 reads as the basic layout" );
	report.expect ( !os::dualshock_read ( bytes, SONY_BASIC_SIZE - 1, state ), "a report shorter than the basic layout is refused" );
	bytes [ 0 ] = 0x02;
	report.expect ( !os::dualshock_read ( bytes, sizeof ( bytes ), state ), "another report id is refused" );
	report.expect ( !os::dualshock_read ( nullptr, 64, state ), "no bytes are refused" );

}

void tests::pads_dualshock_bluetooth_checks_the_crc ( check& report ) {

	uint8_t bytes [ DUALSHOCK_BLUETOOTH_SIZE ];
	os::pad_state state;

	pads_dualshock_blank ( bytes, true );
	bytes [ 3 + 4 ] = 0x28;
	bytes [ 3 + 7 ] = 255;
	os::sony_crc_seal ( SONY_CRC_INPUT, bytes, sizeof ( bytes ) );
	report.expect ( os::dualshock_read ( bytes, sizeof ( bytes ), state ), "a sealed Bluetooth report reads" );
	report.expect ( state.buttons == os::pad_bit ( os::pad_button::SOUTH ), "cross is south and the d-pad is centered" );
	report.close ( os::pad_value ( state, os::pad_axis::LEFT_TRIGGER ), 1.0, 0.0, "the trigger sits two bytes later than on USB" );
	bytes [ 20 ] ^= 0x01;
	report.expect ( !os::dualshock_read ( bytes, sizeof ( bytes ), state ), "one flipped bit fails the check" );
	bytes [ 20 ] ^= 0x01;
	os::sony_crc_seal ( SONY_CRC_OUTPUT, bytes, sizeof ( bytes ) );
	report.expect ( !os::dualshock_read ( bytes, sizeof ( bytes ), state ), "a report sealed with the output seed fails" );
	report.expect ( !os::dualshock_read ( bytes, sizeof ( bytes ) - 1, state ), "a short Bluetooth report is refused" );

	uint8_t check_value [ 9 ] = { '1', '2', '3', '4', '5', '6', '7', '8', '9' };

	report.same ( stock::crc32 ( check_value, 9 ), 0xCBF43926, "the checksum underneath is CRC-32" );
	report.same ( os::sony_crc ( SONY_CRC_INPUT, check_value, 0 ), stock::crc32 ( bytes, 0, stock::crc32 ( "\xA1", 1 ) ), "the seed byte comes first" );

}

void tests::pads_dualsense_reads_every_control_on_both_links ( check& report ) {

	uint8_t bytes [ DUALSENSE_BLUETOOTH_SIZE ];
	os::pad_state state;
	os::pad_button third [ 8 ] = { os::pad_button::HOME, os::pad_button::TOUCHPAD, os::pad_button::MUTE, os::pad_button::NONE, os::pad_extra ( 0 ), os::pad_extra ( 1 ), os::pad_button::PADDLE_1, os::pad_button::PADDLE_2 };
	bool each = true;

	for ( int32_t bit = 0; bit < 8; bit++ ) {

		pads_dualsense_blank ( bytes, false );
		bytes [ 10 ] = static_cast < uint8_t > ( 1 << bit );
		each = each && os::dualsense_read ( bytes, DUALSENSE_USB_SIZE, state ) && state.buttons == os::pad_bit ( third [ bit ] );

	}

	for ( int32_t bit = 0; bit < 4; bit++ ) {

		pads_dualsense_blank ( bytes, false );
		bytes [ 8 ] = static_cast < uint8_t > ( 0x08 | ( 0x10 << bit ) );
		bytes [ 9 ] = static_cast < uint8_t > ( 0x10 << bit );
		os::pad_button faces [ 4 ] = { os::pad_button::WEST, os::pad_button::SOUTH, os::pad_button::EAST, os::pad_button::NORTH };
		os::pad_button upper [ 4 ] = { os::pad_button::SELECT, os::pad_button::START, os::pad_button::LEFT_STICK, os::pad_button::RIGHT_STICK };
		each = each && os::dualsense_read ( bytes, DUALSENSE_USB_SIZE, state ) && state.buttons == ( os::pad_bit ( faces [ bit ] ) | os::pad_bit ( upper [ bit ] ) );

	}

	report.expect ( each, "every button bit of the third byte, the faces and the menu buttons land on their own buttons" );

	pads_dualsense_blank ( bytes, false );
	bytes [ 5 ] = 255;
	bytes [ 6 ] = 51;
	bytes [ 1 ] = 255;
	bytes [ 4 ] = 0;
	bytes [ 8 ] = 6;
	stock::write_le16 ( bytes + 1 + 15 + 2, 16384 );
	stock::write_le16 ( bytes + 1 + 21 + 2, 8192 );
	bytes [ 1 + 32 ] = 0x01;
	bytes [ 1 + 33 ] = 0x7F;
	bytes [ 1 + 34 ] = 0x77;
	bytes [ 1 + 35 ] = 0x43;
	bytes [ 1 + 52 ] = 0x05;
	report.expect ( os::dualsense_read ( bytes, DUALSENSE_USB_SIZE, state ), "a USB report reads" );
	report.close ( os::pad_value ( state, os::pad_axis::LEFT_TRIGGER ), 1.0, 0.0, "the left trigger sits before the buttons" );
	report.close ( os::pad_value ( state, os::pad_axis::RIGHT_TRIGGER ), 0.2, 0.000001, "the right trigger reads its fraction" );
	report.close ( os::pad_value ( state, os::pad_axis::LEFT_X ), 1.0, 0.0, "left stick fully right" );
	report.close ( os::pad_value ( state, os::pad_axis::RIGHT_Y ), 1.0, 0.0, "right stick fully up" );
	report.same ( os::pad_hat_direction ( state ), 6, "hat 6 is left" );
	report.close ( state.gyro [ 1 ], 1000.0 * 0.017453292519943295, 0.0001, "the yaw rate is the second gyro value" );
	report.close ( state.acceleration [ 1 ], 9.80665, 0.00001, "gravity on the second axis is one g" );
	report.expect ( state.touches [ 0 ].down && state.touches [ 0 ].id == 1 && state.touches [ 0 ].x == 1.0f && state.touches [ 0 ].y == 1.0f, "a touch in the far corner of the 1920 by 1080 pad" );
	report.close ( state.battery, 0.55, 0.00001, "battery level 5 is 55 percent" );
	report.expect ( !state.charging, "power state 0 is discharging" );
	bytes [ 1 + 52 ] = 0x15;
	os::dualsense_read ( bytes, DUALSENSE_USB_SIZE, state );
	report.expect ( state.charging, "power state 1 is charging" );
	bytes [ 1 + 52 ] = 0x23;
	os::dualsense_read ( bytes, DUALSENSE_USB_SIZE, state );
	report.expect ( !state.charging && state.battery == 1.0f, "power state 2 is full" );
	bytes [ 1 + 52 ] = 0xF0;
	os::dualsense_read ( bytes, DUALSENSE_USB_SIZE, state );
	report.expect ( state.battery == -1.0f, "an error power state leaves the level unknown" );

	pads_dualsense_blank ( bytes, true );
	bytes [ 2 + 7 ] = 0x22;
	bytes [ 2 + 4 ] = 255;
	os::sony_crc_seal ( SONY_CRC_INPUT, bytes, sizeof ( bytes ) );
	report.expect ( os::dualsense_read ( bytes, sizeof ( bytes ), state ), "a sealed Bluetooth report reads" );
	report.expect ( state.buttons == ( os::pad_bit ( os::pad_button::SOUTH ) | os::pad_bit ( os::pad_button::DPAD_RIGHT ) ), "cross and the right d-pad, one byte later than on USB" );
	report.close ( os::pad_value ( state, os::pad_axis::LEFT_TRIGGER ), 1.0, 0.0, "the trigger moves with it" );
	bytes [ 40 ] ^= 0x80;
	report.expect ( !os::dualsense_read ( bytes, sizeof ( bytes ), state ), "a damaged Bluetooth report is refused" );
	pads_dualsense_blank ( bytes, false );
	bytes [ 5 ] = 0x28;
	report.expect ( os::dualsense_read ( bytes, SONY_BASIC_SIZE, state ) && state.buttons == os::pad_bit ( os::pad_button::SOUTH ), "the short Bluetooth report 1 uses the basic layout" );

}

void tests::pads_switch_reads_buttons_sticks_motion_and_battery ( check& report ) {

	uint8_t bytes [ SWITCH_FULL_SIZE ];
	os::switch_calibration calibration;
	os::pad_state state;
	os::pad_button right [ 8 ] = { os::pad_button::WEST, os::pad_button::NORTH, os::pad_button::SOUTH, os::pad_button::EAST, os::pad_button::PADDLE_3, os::pad_button::PADDLE_4, os::pad_button::RIGHT_SHOULDER, os::pad_button::RIGHT_TRIGGER };
	os::pad_button shared [ 8 ] = { os::pad_button::SELECT, os::pad_button::START, os::pad_button::RIGHT_STICK, os::pad_button::LEFT_STICK, os::pad_button::HOME, os::pad_button::SHARE, os::pad_button::NONE, os::pad_button::NONE };
	os::pad_button left [ 8 ] = { os::pad_button::DPAD_DOWN, os::pad_button::DPAD_UP, os::pad_button::DPAD_RIGHT, os::pad_button::DPAD_LEFT, os::pad_button::PADDLE_2, os::pad_button::PADDLE_1, os::pad_button::LEFT_SHOULDER, os::pad_button::LEFT_TRIGGER };
	bool each = true;

	for ( int32_t bit = 0; bit < 8; bit++ ) {

		pads_switch_blank ( bytes );
		bytes [ 3 ] = static_cast < uint8_t > ( 1 << bit );
		each = each && os::switch_read ( bytes, sizeof ( bytes ), calibration, state ) && state.buttons == os::pad_bit ( right [ bit ] );
		pads_switch_blank ( bytes );
		bytes [ 4 ] = static_cast < uint8_t > ( 1 << bit );
		each = each && os::switch_read ( bytes, sizeof ( bytes ), calibration, state ) && state.buttons == os::pad_bit ( shared [ bit ] );
		pads_switch_blank ( bytes );
		bytes [ 5 ] = static_cast < uint8_t > ( 1 << bit );
		each = each && os::switch_read ( bytes, sizeof ( bytes ), calibration, state ) && state.buttons == os::pad_bit ( left [ bit ] );

	}

	report.expect ( each, "every bit of the three button bytes presses exactly its button, by position" );

	pads_switch_blank ( bytes );
	bytes [ 5 ] = 0x80;
	os::switch_read ( bytes, sizeof ( bytes ), calibration, state );
	report.close ( os::pad_value ( state, os::pad_axis::LEFT_TRIGGER ), 1.0, 0.0, "ZL is a full trigger" );
	report.expect ( os::pad_value ( state, os::pad_axis::LEFT_X ) == 0.0f && os::pad_value ( state, os::pad_axis::RIGHT_Y ) == 0.0f, "sticks at 2048 are centered" );

	int32_t far = SWITCH_STICK_CENTER + SWITCH_STICK_REACH;
	int32_t near = SWITCH_STICK_CENTER - SWITCH_STICK_REACH;

	bytes [ 6 ] = static_cast < uint8_t > ( far & 0xFF );
	bytes [ 7 ] = static_cast < uint8_t > ( ( far >> 8 ) | ( ( far & 0x0F ) << 4 ) );
	bytes [ 8 ] = static_cast < uint8_t > ( far >> 4 );
	bytes [ 9 ] = static_cast < uint8_t > ( near & 0xFF );
	bytes [ 10 ] = static_cast < uint8_t > ( ( near >> 8 ) | ( ( 4095 & 0x0F ) << 4 ) );
	bytes [ 11 ] = static_cast < uint8_t > ( 4095 >> 4 );
	bytes [ 2 ] = 0x40;
	stock::write_le16 ( bytes + 13, 4096 );
	stock::write_le16 ( bytes + 17, 4096 );
	stock::write_le16 ( bytes + 19, 16384 );
	os::switch_read ( bytes, sizeof ( bytes ), calibration, state );
	report.close ( os::pad_value ( state, os::pad_axis::LEFT_X ), 1.0, 0.0, "left stick at center plus reach is fully right" );
	report.close ( os::pad_value ( state, os::pad_axis::LEFT_Y ), 1.0, 0.0, "a high Y is up" );
	report.close ( os::pad_value ( state, os::pad_axis::RIGHT_X ), -1.0, 0.0, "right stick at center minus reach is fully left" );
	report.close ( os::pad_value ( state, os::pad_axis::RIGHT_Y ), 1.0, 0.0, "a stick past its reach is clamped" );
	report.close ( state.battery, 0.5, 0.0, "battery nibble 4 of 8 is half" );
	report.expect ( !state.charging, "and not charging" );
	report.close ( state.acceleration [ 1 ], 9.80665, 0.00001, "the controller's up axis becomes +Y" );
	report.close ( state.acceleration [ 2 ], -9.80665, 0.00001, "its forward axis becomes -Z" );
	report.close ( state.gyro [ 2 ], -1000.0 * 0.017453292519943295, 0.0001, "and its roll rate turns about -Z" );
	bytes [ 2 ] = 0x90;
	os::switch_read ( bytes, sizeof ( bytes ), calibration, state );
	report.expect ( state.charging && state.battery == 1.0f, "full and charging" );
	bytes [ 0 ] = SWITCH_REPLY_REPORT;
	report.expect ( os::switch_read ( bytes, 13, calibration, state ), "a subcommand reply carries the buttons and sticks" );
	bytes [ 0 ] = 0x3F;
	report.expect ( !os::switch_read ( bytes, sizeof ( bytes ), calibration, state ), "the simple report is not read" );
	report.expect ( !os::switch_read ( bytes, 12, calibration, state ), "a report too short for the sticks is refused" );

	uint8_t nine [ 9 ];
	int32_t values [ 6 ] = { 1500, 1400, 2000, 2100, 1300, 1200 };

	for ( int32_t i = 0; i < 3; i++ ) {

		nine [ i * 3 ] = static_cast < uint8_t > ( values [ i * 2 ] & 0xFF );
		nine [ i * 3 + 1 ] = static_cast < uint8_t > ( ( values [ i * 2 ] >> 8 ) | ( ( values [ i * 2 + 1 ] & 0x0F ) << 4 ) );
		nine [ i * 3 + 2 ] = static_cast < uint8_t > ( values [ i * 2 + 1 ] >> 4 );

	}

	os::switch_stick_calibration stick;

	report.expect ( os::switch_read_stick_calibration ( nine, true, stick ), "the left stick calibration unpacks" );
	report.expect ( stick.above_x == 1500 && stick.above_y == 1400 && stick.center_x == 2000 && stick.center_y == 2100 && stick.below_x == 1300 && stick.below_y == 1200, "left order is above, center, below" );
	report.expect ( os::switch_read_stick_calibration ( nine, false, stick ), "the right stick calibration unpacks" );
	report.expect ( stick.center_x == 1500 && stick.center_y == 1400 && stick.below_x == 2000 && stick.below_y == 2100 && stick.above_x == 1300 && stick.above_y == 1200, "right order is center, below, above" );
	stock::bytes_fill ( nine, 0xFF, 9 );
	report.expect ( !os::switch_read_stick_calibration ( nine, true, stick ) && stick.center_x == 1500, "blank flash is refused and changes nothing" );

}

void tests::a_pad_at_rest_learns_its_drift ( check& report ) {

	os::pad_rest rest;
	os::pad_state shown;
	int64_t at = 0;
	float seen = 0.0f;

	auto hold = [ & ] ( float turn, float shiver, int32_t reports ) {

		for ( int32_t i = 0; i < reports; i++ ) {

			shown.gyro [ 0 ] = 0.0f;
			shown.gyro [ 1 ] = turn + ( i % 2 == 0 ? shiver : -shiver );
			shown.gyro [ 2 ] = 0.0f;
			shown.acceleration [ 1 ] = PAD_GRAVITY;
			at += 4000000;
			os::pad_rest_correct ( rest, at, shown );
			seen = shown.gyro [ 1 ];

		}

	};

	hold ( 0.03f, 0.005f, 200 );
	report.close ( seen, 0.025, 1.0e-6, "a pad on the table for 0.8 seconds still reads its sensor's drift" );
	hold ( 0.03f, 0.005f, 60 );
	report.close ( seen, -0.005, 1.0e-4, "after a second the drift is taken off and only the noise is left" );
	hold ( 0.03f, 0.2f, 500 );
	hold ( 1.0f, 0.0f, 500 );
	report.close ( seen, 0.97, 1.0e-4, "neither a hand that shakes it nor an even turn of a radian a second is taken for rest" );
	hold ( -0.02f, 0.0f, 600 );
	report.close ( seen, 0.0, 1.0e-6, "and a drift that changed as the pad warmed up is learned again" );

}

void tests::hid_descriptor_reads_a_gamepad_layout ( check& report ) {

	uint8_t bytes [ 256 ];
	int32_t size = pads_gamepad_descriptor ( bytes );
	os::hid_layout layout;

	if ( !report.expect ( os::hid_parse ( bytes, size, layout ), "the gamepad descriptor parses" ) )
		return;

	report.expect ( layout.numbered, "it uses report ids" );
	report.same ( layout.application, GENERIC_USAGE_GAMEPAD, "its application collection is a gamepad" );
	report.same ( layout.fields.count ( ), 6, "five input fields and one output field" );
	report.same ( layout.reports.count ( ), 2, "one input report and one output report" );
	report.same ( os::hid_report_bytes ( layout, os::hid_kind::INPUT, 1 ), 10, "the input report is 72 bits plus its id" );
	report.same ( os::hid_report_bytes ( layout, os::hid_kind::OUTPUT, 2 ), 5, "the output report is 32 bits plus its id" );
	report.same ( os::hid_report_bytes ( layout, os::hid_kind::FEATURE, 1 ), -1, "there is no feature report" );

	const os::hid_field& buttons = layout.fields [ 0 ];
	const os::hid_field& hat = layout.fields [ 1 ];
	const os::hid_field& sticks = layout.fields [ 3 ];
	const os::hid_field& output = layout.fields [ 5 ];

	report.expect ( buttons.bit_offset == 0 && buttons.bit_size == 1 && buttons.count == 16, "buttons are sixteen single bits at the start" );
	report.same ( os::hid_usage_count ( layout, buttons ), 16, "the button range holds sixteen usages" );
	report.same ( os::hid_usage_at ( layout, buttons, 3 ), HID_USAGE ( HID_PAGE_BUTTON, 4 ), "the fourth button slot is button 4" );
	report.expect ( hat.bit_offset == 16 && hat.bit_size == 4 && hat.logical_most == 7, "the hat is a nibble after the buttons" );
	report.expect ( hat.physical_most == 315 && hat.unit == 0x14 && ( hat.flags & HID_FLAG_NULL_STATE ) != 0, "with its physical range, unit and null state" );
	report.expect ( ( layout.fields [ 2 ].flags & HID_FLAG_CONSTANT ) != 0, "the padding nibble is constant" );
	report.expect ( sticks.bit_offset == 24 && sticks.logical_most == 255 && sticks.count == 4, "four sticks from bit 24 with a two-byte maximum of 255" );
	report.same ( os::hid_usage_at ( layout, sticks, 3 ), HID_USAGE ( HID_PAGE_DESKTOP, 0x35 ), "the fourth stick usage is Rz" );
	report.same ( os::hid_usage_at ( layout, sticks, 9 ), HID_USAGE ( HID_PAGE_DESKTOP, 0x35 ), "slots past the list repeat the last usage" );
	report.expect ( output.kind == os::hid_kind::OUTPUT && output.report_id == 2 && output.bit_offset == 0, "the output field starts its own report" );
	report.same ( os::hid_usage_at ( layout, output, 0 ), 0xFF000001u, "a vendor page usage" );
	report.same ( buttons.application, GENERIC_USAGE_GAMEPAD, "fields know their application" );

	uint8_t out [ 5 ] = { };

	report.expect ( os::hid_write_value ( layout, output, out, 5, 2, 0xAB ) && out [ 0 ] == 2 && out [ 3 ] == 0xAB, "writing an output value places its id and byte" );
	report.expect ( !os::hid_write_value ( layout, output, out, 4, 3, 1 ), "a write past the end is refused" );

}

void tests::hid_descriptor_handles_signs_ranges_pushes_and_long_items ( check& report ) {

	const uint8_t bytes [ ] = {

		0x05, 0x01, 0x09, 0x04, 0xA1, 0x01,
		0x09, 0x30, 0x15, 0x81, 0x25, 0x7F, 0x75, 0x08, 0x95, 0x01, 0x81, 0x02,
		0xA4,
		0x09, 0x31, 0x15, 0x00, 0x25, 0xFF, 0x75, 0x08, 0x95, 0x01, 0x81, 0x02,
		0xB4,
		0x0B, 0x32, 0x00, 0x01, 0x00, 0x81, 0x02,
		0xFE, 0x02, 0x10, 0xAA, 0xBB,
		0x05, 0x09, 0x19, 0x01, 0x29, 0x08, 0x15, 0x01, 0x25, 0x08, 0x75, 0x04, 0x95, 0x02, 0x81, 0x00,
		0x55, 0x0E, 0x65, 0x11,
		0x05, 0x01, 0x09, 0x36, 0x16, 0x00, 0x80, 0x26, 0xFF, 0x7F, 0x75, 0x10, 0x95, 0x01, 0x81, 0x02,
		0xC0

	};
	os::hid_layout layout;

	if ( !report.expect ( os::hid_parse ( bytes, sizeof ( bytes ), layout ), "the descriptor parses" ) )
		return;

	report.expect ( !layout.numbered, "it has no report ids" );
	report.same ( os::hid_report_bytes ( layout, os::hid_kind::INPUT, 0 ), 6, "48 bits make six bytes" );
	report.same ( layout.fields.count ( ), 5, "five fields" );
	report.expect ( layout.fields [ 0 ].logical_least == -127 && layout.fields [ 0 ].logical_most == 127, "one-byte logical limits are signed" );
	report.expect ( layout.fields [ 1 ].logical_least == 0 && layout.fields [ 1 ].logical_most == 255, "a maximum below the minimum is read unsigned" );
	report.expect ( layout.fields [ 2 ].logical_least == -127 && layout.fields [ 2 ].bit_offset == 16, "pop brings back the pushed globals" );
	report.same ( os::hid_usage_at ( layout, layout.fields [ 2 ], 0 ), HID_USAGE ( HID_PAGE_DESKTOP, 0x32 ), "a four-byte usage carries its own page" );
	report.expect ( ( layout.fields [ 3 ].flags & HID_FLAG_VARIABLE ) == 0 && os::hid_usage_count ( layout, layout.fields [ 3 ] ) == 8, "the long item is skipped and the button array has eight usages" );
	report.expect ( layout.fields [ 4 ].unit_exponent == -2 && layout.fields [ 4 ].unit == 0x11, "unit exponent is a signed nibble" );
	report.expect ( layout.fields [ 4 ].logical_least == -32768 && layout.fields [ 4 ].logical_most == 32767, "two-byte limits are signed" );

	uint8_t sample [ 6 ] = { 0x81, 0xFF, 0x7F, 0x31, 0x00, 0x80 };
	int32_t value = 0;

	report.expect ( os::hid_read_value ( layout, layout.fields [ 0 ], sample, 6, 0, value ) && value == -127, "a signed field is sign-extended" );
	report.expect ( os::hid_read_value ( layout, layout.fields [ 1 ], sample, 6, 0, value ) && value == 255, "an unsigned field is not" );
	report.expect ( os::hid_read_value ( layout, layout.fields [ 4 ], sample, 6, 0, value ) && value == -32768, "a 16-bit field crossing bytes" );
	report.expect ( !os::hid_read_value ( layout, layout.fields [ 4 ], sample, 5, 0, value ), "a field past the end of a short report is not read" );
	report.expect ( !os::hid_read_value ( layout, layout.fields [ 0 ], sample, 6, 1, value ), "a slot past the count is not read" );

	os::pad_raw raw;

	report.expect ( os::generic_read ( layout, sample, 6, raw ), "the generic reader takes the report" );
	report.same ( static_cast < int64_t > ( raw.buttons ), 0x5, "the array slots hold buttons 1 and 3" );
	report.close ( raw.centered [ static_cast < int32_t > ( os::pad_source::X ) ], -1.0, 0.0, "X at its signed minimum is -1" );
	report.close ( raw.fractions [ static_cast < int32_t > ( os::pad_source::Y ) ], 1.0, 0.0, "Y at 255 of 255 is a full fraction" );
	report.close ( raw.centered [ static_cast < int32_t > ( os::pad_source::SLIDER ) ], -1.0, 0.0, "the 16-bit slider at its minimum" );
	sample [ 3 ] = 0x20;
	os::generic_read ( layout, sample, 6, raw );
	report.same ( static_cast < int64_t > ( raw.buttons ), 0x2, "an empty array slot releases what it held" );

	uint8_t wide [ ] = { 0x05, 0x01, 0x09, 0x30, 0x75, 0x28, 0x95, 0x01, 0x81, 0x02 };

	report.expect ( os::hid_parse ( wide, sizeof ( wide ), layout ), "a 40-bit field parses" );
	report.expect ( !os::hid_read_value ( layout, layout.fields [ 0 ], sample, 6, 0, value ), "but is never read as a value" );

}

void tests::hid_descriptor_refuses_hostile_descriptors ( check& report ) {

	os::hid_layout layout;
	uint8_t bytes [ 8192 ];
	int32_t size = 0;
	const uint8_t cut_one [ ] = { 0x05 };
	const uint8_t cut_four [ ] = { 0x27, 0x01, 0x02 };
	const uint8_t cut_long [ ] = { 0xFE, 0x05, 0x00, 0x01 };
	const uint8_t lone_end [ ] = { 0xC0 };
	const uint8_t open_end [ ] = { 0xA1, 0x01 };
	const uint8_t lone_pop [ ] = { 0xB4 };
	const uint8_t huge_count [ ] = { 0x75, 0xFF, 0x96, 0xFF, 0xFF, 0x81, 0x02 };
	const uint8_t long_report [ ] = { 0x75, 0x20, 0x96, 0x00, 0x04, 0x81, 0x02, 0x75, 0x01, 0x95, 0x01, 0x81, 0x02 };
	const uint8_t zero_id [ ] = { 0x85, 0x00 };
	const uint8_t big_id [ ] = { 0x86, 0x00, 0x01 };
	const uint8_t mixed_ids [ ] = { 0x75, 0x08, 0x95, 0x01, 0x81, 0x02, 0x85, 0x01, 0x81, 0x02 };
	const uint8_t backward [ ] = { 0x19, 0x05, 0x29, 0x01 };

	report.expect ( !os::hid_parse ( cut_one, sizeof ( cut_one ), layout ) && layout.problem == os::hid_problem::CUT_SHORT, "an item missing its data byte" );
	report.expect ( !os::hid_parse ( cut_four, sizeof ( cut_four ), layout ) && layout.problem == os::hid_problem::CUT_SHORT && layout.problem_at == 0, "a four-byte item with two bytes left" );
	report.expect ( !os::hid_parse ( cut_long, sizeof ( cut_long ), layout ) && layout.problem == os::hid_problem::CUT_SHORT, "a long item longer than what is left" );
	report.expect ( !os::hid_parse ( lone_end, sizeof ( lone_end ), layout ) && layout.problem == os::hid_problem::UNBALANCED, "an end without a collection" );
	report.expect ( !os::hid_parse ( open_end, sizeof ( open_end ), layout ) && layout.problem == os::hid_problem::UNBALANCED, "a collection never closed" );
	report.expect ( !os::hid_parse ( lone_pop, sizeof ( lone_pop ), layout ) && layout.problem == os::hid_problem::POP_EMPTY, "a pop with nothing pushed" );
	report.expect ( !os::hid_parse ( huge_count, sizeof ( huge_count ), layout ) && layout.problem == os::hid_problem::REPORT_TOO_LONG, "a count that cannot fit" );
	report.expect ( !os::hid_parse ( long_report, sizeof ( long_report ), layout ) && layout.problem == os::hid_problem::REPORT_TOO_LONG && layout.problem_at == 11, "one bit past the longest report, at the item that adds it" );
	report.expect ( !os::hid_parse ( zero_id, sizeof ( zero_id ), layout ) && layout.problem == os::hid_problem::BAD_REPORT_ID, "report id 0" );
	report.expect ( !os::hid_parse ( big_id, sizeof ( big_id ), layout ) && layout.problem == os::hid_problem::BAD_REPORT_ID, "report id 256" );
	report.expect ( !os::hid_parse ( mixed_ids, sizeof ( mixed_ids ), layout ) && layout.problem == os::hid_problem::BAD_REPORT_ID, "fields with and without report ids" );
	report.expect ( !os::hid_parse ( backward, sizeof ( backward ), layout ) && layout.problem == os::hid_problem::BAD_RANGE, "a usage range that runs backward" );
	report.expect ( !os::hid_parse ( nullptr, 4, layout ) && os::hid_parse ( nullptr, 0, layout ), "no bytes with a size is refused and nothing at all is empty" );

	size = 0;

	for ( int32_t i = 0; i <= HID_MOST_DEPTH; i++ ) {

		bytes [ size++ ] = 0xA1;
		bytes [ size++ ] = 0x00;

	}

	report.expect ( !os::hid_parse ( bytes, size, layout ) && layout.problem == os::hid_problem::TOO_DEEP, "collections nested past the limit" );

	for ( size = 0; size <= HID_MOST_PUSHES; size++ )
		bytes [ size ] = 0xA4;

	report.expect ( !os::hid_parse ( bytes, size, layout ) && layout.problem == os::hid_problem::TOO_MANY_PUSHES, "pushes past the limit" );

	size = 0;

	for ( int32_t i = 0; i <= HID_MOST_SPANS_PER_ITEM; i++ ) {

		bytes [ size++ ] = 0x09;
		bytes [ size++ ] = 0x01;

	}

	report.expect ( !os::hid_parse ( bytes, size, layout ) && layout.problem == os::hid_problem::TOO_MANY_USAGES, "usages past the limit for one item" );

	size = 0;
	bytes [ size++ ] = 0x75;
	bytes [ size++ ] = 0x01;
	bytes [ size++ ] = 0x95;
	bytes [ size++ ] = 0x01;

	for ( int32_t i = 0; i <= HID_MOST_FIELDS; i++ ) {

		bytes [ size++ ] = 0x81;
		bytes [ size++ ] = 0x02;

	}

	report.expect ( !os::hid_parse ( bytes, size, layout ) && layout.problem == os::hid_problem::TOO_MANY_FIELDS, "fields past the limit" );
	report.expect ( layout.fields.empty ( ) && layout.reports.empty ( ) && layout.spans.empty ( ), "a refused descriptor leaves nothing half read" );

	size = 0;
	bytes [ size++ ] = 0x75;
	bytes [ size++ ] = 0x08;
	bytes [ size++ ] = 0x95;
	bytes [ size++ ] = 0x01;

	for ( int32_t id = 1; id <= 130; id++ ) {

		bytes [ size++ ] = 0x85;
		bytes [ size++ ] = static_cast < uint8_t > ( id );
		bytes [ size++ ] = 0x81;
		bytes [ size++ ] = 0x02;
		bytes [ size++ ] = 0x91;
		bytes [ size++ ] = 0x02;

	}

	report.expect ( !os::hid_parse ( bytes, size, layout ) && layout.problem == os::hid_problem::TOO_MANY_REPORTS, "reports past the limit" );

	size = pads_gamepad_descriptor ( bytes );

	bool cut_fails = true;
	bool cut_empty = true;

	for ( int32_t cut = 0; cut < size; cut++ ) {

		bool parsed = os::hid_parse ( bytes, cut, layout );

		cut_empty = cut_empty && layout.fields.empty ( ) && layout.reports.empty ( );

		if ( cut >= 6 )
			cut_fails = cut_fails && !parsed;

	}

	report.expect ( cut_fails, "every copy cut off after the collection opens is refused" );
	report.expect ( cut_empty, "and no cut-off copy gives a half layout" );
	report.expect ( os::hid_parse ( bytes, size, layout ), "and the whole one still parses" );
	report.same ( static_cast < int64_t > ( os::hid_problem_name ( os::hid_problem::BAD_RANGE ) [ 0 ] ), 'u', "problems have names" );

}

void tests::hid_descriptor_survives_random_bytes ( check& report ) {

	uint32_t seed = 0x1A7E5EEDu;
	uint8_t bytes [ 128 ];
	uint8_t sample [ 48 ];
	int32_t parsed = 0;
	int32_t read = 0;
	os::hid_layout layout;
	uint8_t good [ 256 ];
	int32_t good_size = pads_gamepad_descriptor ( good );

	for ( int32_t round = 0; round < 4000; round++ ) {

		int32_t size = static_cast < int32_t > ( pads_next_random ( seed ) % sizeof ( bytes ) );

		if ( round % 2 == 0 ) {

			for ( int32_t i = 0; i < size; i++ )
				bytes [ i ] = static_cast < uint8_t > ( pads_next_random ( seed ) );

		} else {

			size = good_size;
			stock::bytes_copy ( bytes, good, good_size );

			for ( int32_t flips = 0; flips < 3; flips++ )
				bytes [ pads_next_random ( seed ) % good_size ] = static_cast < uint8_t > ( pads_next_random ( seed ) );

		}

		if ( !os::hid_parse ( bytes, size, layout ) )
			continue;

		parsed++;

		for ( int32_t tries = 0; tries < 4; tries++ ) {

			int32_t length = static_cast < int32_t > ( pads_next_random ( seed ) % sizeof ( sample ) );
			os::pad_raw raw;

			for ( int32_t i = 0; i < length; i++ )
				sample [ i ] = static_cast < uint8_t > ( pads_next_random ( seed ) );

			if ( os::generic_read ( layout, sample, length, raw ) )
				read++;

		}

	}

	report.expect ( parsed > 100, "many of the damaged descriptors still parse" );
	report.expect ( read > 0, "and their reports were read without a crash" );

}

void tests::pads_generic_reads_every_button_hat_and_axis ( check& report ) {

	uint8_t bytes [ 256 ];
	int32_t size = pads_gamepad_descriptor ( bytes );
	os::hid_layout layout;
	os::pad_layout map;
	uint8_t sample [ 10 ] = { };
	os::pad_button order [ 14 ] = { os::pad_button::SOUTH, os::pad_button::EAST, os::pad_button::WEST, os::pad_button::NORTH, os::pad_button::LEFT_SHOULDER, os::pad_button::RIGHT_SHOULDER, os::pad_button::LEFT_TRIGGER, os::pad_button::RIGHT_TRIGGER, os::pad_button::SELECT, os::pad_button::START, os::pad_button::LEFT_STICK, os::pad_button::RIGHT_STICK, os::pad_button::HOME, os::pad_button::TOUCHPAD };

	os::hid_parse ( bytes, size, layout );
	os::pad_layout_default ( map );
	report.expect ( os::generic_is_pad ( layout.application ), "a gamepad application is a pad" );

	bool each = true;

	for ( int32_t button = 0; button < 16; button++ ) {

		os::pad_raw raw;
		os::pad_state state;

		stock::bytes_zero ( sample, sizeof ( sample ) );
		sample [ 0 ] = 1;
		sample [ 3 ] = 0x08;
		sample [ 4 ] = sample [ 5 ] = sample [ 6 ] = sample [ 7 ] = 128;
		sample [ 1 + button / 8 ] = static_cast < uint8_t > ( 1 << ( button % 8 ) );
		each = each && os::generic_read ( layout, sample, sizeof ( sample ), raw ) && raw.buttons == 1ull << button;
		os::pad_layout_apply ( map, raw, state );
		each = each && state.buttons == os::pad_bit ( button < 14 ? order [ button ] : os::pad_extra ( button - 14 ) );

	}

	report.expect ( each, "every button usage reaches its pad button through the default layout" );

	bool hats = true;

	for ( int32_t hat = 0; hat < 16; hat++ ) {

		os::pad_raw raw;
		os::pad_state state;

		sample [ 1 ] = sample [ 2 ] = 0;
		sample [ 3 ] = static_cast < uint8_t > ( hat );
		os::generic_read ( layout, sample, sizeof ( sample ), raw );
		os::pad_layout_apply ( map, raw, state );
		hats = hats && raw.has_hat && os::pad_hat_direction ( state ) == ( hat <= 7 ? hat : PAD_HAT_CENTER );

	}

	report.expect ( hats, "hat values in range are directions and the null values are centered" );

	os::pad_raw raw;
	os::pad_state state;

	sample [ 3 ] = 0x08;
	sample [ 4 ] = 0;
	sample [ 5 ] = 0;
	sample [ 6 ] = 255;
	sample [ 7 ] = 255;
	sample [ 8 ] = 255;
	sample [ 9 ] = 0;
	os::generic_read ( layout, sample, sizeof ( sample ), raw );
	os::pad_layout_apply ( map, raw, state );
	report.close ( os::pad_value ( state, os::pad_axis::LEFT_X ), -1.0, 0.0, "X at 0 is left" );
	report.close ( os::pad_value ( state, os::pad_axis::LEFT_Y ), 1.0, 0.0, "Y at 0 is up after the default flip" );
	report.close ( os::pad_value ( state, os::pad_axis::RIGHT_X ), 1.0, 0.0, "Z is the right stick's X" );
	report.close ( os::pad_value ( state, os::pad_axis::RIGHT_Y ), -1.0, 0.0, "Rz at 255 is down" );
	report.close ( os::pad_value ( state, os::pad_axis::LEFT_TRIGGER ), 1.0, 0.0, "Rx is the left trigger" );
	report.close ( os::pad_value ( state, os::pad_axis::RIGHT_TRIGGER ), 0.0, 0.0, "Ry is the right trigger" );
	sample [ 4 ] = 128;
	os::generic_read ( layout, sample, sizeof ( sample ), raw );
	os::pad_layout_apply ( map, raw, state );
	report.close ( os::pad_value ( state, os::pad_axis::LEFT_X ), 0.0, 0.0, "128 of 0 to 255 is centered" );
	sample [ 0 ] = 2;
	report.expect ( !os::generic_read ( layout, sample, sizeof ( sample ), raw ), "an output report id is not an input report" );
	sample [ 0 ] = 1;
	report.expect ( os::generic_read ( layout, sample, 4, raw ), "a short report reads what it has" );

}

void tests::pads_tests ( suite& into ) {

	into.add ( "pads_helpers_map_ranges_hats_and_names", pads_helpers_map_ranges_hats_and_names );
	into.add ( "pads_dualshock_usb_reads_every_control", pads_dualshock_usb_reads_every_control );
	into.add ( "pads_dualshock_bluetooth_checks_the_crc", pads_dualshock_bluetooth_checks_the_crc );
	into.add ( "pads_dualsense_reads_every_control_on_both_links", pads_dualsense_reads_every_control_on_both_links );
	into.add ( "pads_switch_reads_buttons_sticks_motion_and_battery", pads_switch_reads_buttons_sticks_motion_and_battery );
	into.add ( "a_pad_at_rest_learns_its_drift", a_pad_at_rest_learns_its_drift );
	into.add ( "hid_descriptor_reads_a_gamepad_layout", hid_descriptor_reads_a_gamepad_layout );
	into.add ( "hid_descriptor_handles_signs_ranges_pushes_and_long_items", hid_descriptor_handles_signs_ranges_pushes_and_long_items );
	into.add ( "hid_descriptor_refuses_hostile_descriptors", hid_descriptor_refuses_hostile_descriptors );
	into.add ( "hid_descriptor_survives_random_bytes", hid_descriptor_survives_random_bytes );
	into.add ( "pads_generic_reads_every_button_hat_and_axis", pads_generic_reads_every_button_hat_and_axis );

}