#include "os/devices/pads/switch_pro/switch_pro.h"
#include "stock/essentials/endian/endian.h"
#include "stock/memory/bytes/bytes.h"

bool os::switch_is_pad ( uint16_t vendor, uint16_t product ) {

	return vendor == SWITCH_VENDOR && ( product == SWITCH_PRO_CONTROLLER || product == SWITCH_JOYCON_LEFT || product == SWITCH_JOYCON_RIGHT );

}

void os::switch_unpack_twelve ( const uint8_t* three, int32_t& first, int32_t& second ) {

	first = three [ 0 ] | ( ( three [ 1 ] & 0x0F ) << 8 );
	second = ( three [ 1 ] >> 4 ) | ( three [ 2 ] << 4 );

}

bool os::switch_read_stick_calibration ( const uint8_t* nine, bool left, switch_stick_calibration& out ) {

	if ( !nine )
		return false;

	bool blank = true;
	int32_t values [ 6 ] = { };

	for ( int32_t i = 0; i < 9; i++ )
		blank = blank && nine [ i ] == 0xFF;

	if ( blank )
		return false;

	for ( int32_t i = 0; i < 3; i++ )
		switch_unpack_twelve ( nine + i * 3, values [ i * 2 ], values [ i * 2 + 1 ] );

	switch_stick_calibration made;

	if ( left ) {

		made.above_x = values [ 0 ];
		made.above_y = values [ 1 ];
		made.center_x = values [ 2 ];
		made.center_y = values [ 3 ];
		made.below_x = values [ 4 ];
		made.below_y = values [ 5 ];

	} else {

		made.center_x = values [ 0 ];
		made.center_y = values [ 1 ];
		made.below_x = values [ 2 ];
		made.below_y = values [ 3 ];
		made.above_x = values [ 4 ];
		made.above_y = values [ 5 ];

	}

	if ( made.above_x <= 0 || made.above_y <= 0 || made.below_x <= 0 || made.below_y <= 0 )
		return false;

	out = made;

	return true;

}

float os::switch_stick_axis ( int32_t value, int32_t center, int32_t below, int32_t above ) {

	float moved = 0.0f;

	if ( value < center && below > 0 )
		moved = static_cast < float > ( value - center ) / static_cast < float > ( below );
	else if ( value > center && above > 0 )
		moved = static_cast < float > ( value - center ) / static_cast < float > ( above );

	return moved < -1.0f ? -1.0f : moved > 1.0f ? 1.0f : moved;

}

void os::switch_ask ( uint8_t number, uint8_t what, uint8_t argument, uint8_t ( &out ) [ SWITCH_ASK_SIZE ] ) {

	const uint8_t still [ 4 ] = { 0x00, 0x01, 0x40, 0x40 };

	stock::bytes_zero ( out, SWITCH_ASK_SIZE );
	out [ 0 ] = SWITCH_ASK_REPORT;
	out [ 1 ] = number & 15;
	stock::bytes_copy ( out + 2, still, 4 );
	stock::bytes_copy ( out + 6, still, 4 );
	out [ 10 ] = what;
	out [ 11 ] = argument;

}

bool os::switch_read ( const uint8_t* report, int32_t size, const switch_calibration& calibration, pad_state& state ) {

	if ( !report || size < 13 )
		return false;

	if ( report [ 0 ] != SWITCH_FULL_REPORT && report [ 0 ] != SWITCH_REPLY_REPORT && report [ 0 ] != 0x31 && report [ 0 ] != 0x32 && report [ 0 ] != 0x33 )
		return false;

	uint8_t right = report [ 3 ];
	uint8_t shared = report [ 4 ];
	uint8_t left = report [ 5 ];
	int32_t x = 0;
	int32_t y = 0;

	pad_press ( state, pad_button::WEST, ( right & 0x01 ) != 0 );
	pad_press ( state, pad_button::NORTH, ( right & 0x02 ) != 0 );
	pad_press ( state, pad_button::SOUTH, ( right & 0x04 ) != 0 );
	pad_press ( state, pad_button::EAST, ( right & 0x08 ) != 0 );
	pad_press ( state, pad_button::RIGHT_SHOULDER, ( right & 0x40 ) != 0 );
	pad_press ( state, pad_button::RIGHT_TRIGGER, ( right & 0x80 ) != 0 );
	pad_press ( state, pad_button::SELECT, ( shared & 0x01 ) != 0 );
	pad_press ( state, pad_button::START, ( shared & 0x02 ) != 0 );
	pad_press ( state, pad_button::RIGHT_STICK, ( shared & 0x04 ) != 0 );
	pad_press ( state, pad_button::LEFT_STICK, ( shared & 0x08 ) != 0 );
	pad_press ( state, pad_button::HOME, ( shared & 0x10 ) != 0 );
	pad_press ( state, pad_button::SHARE, ( shared & 0x20 ) != 0 );
	pad_press ( state, pad_button::DPAD_DOWN, ( left & 0x01 ) != 0 );
	pad_press ( state, pad_button::DPAD_UP, ( left & 0x02 ) != 0 );
	pad_press ( state, pad_button::DPAD_RIGHT, ( left & 0x04 ) != 0 );
	pad_press ( state, pad_button::DPAD_LEFT, ( left & 0x08 ) != 0 );
	pad_press ( state, pad_button::LEFT_SHOULDER, ( left & 0x40 ) != 0 );
	pad_press ( state, pad_button::LEFT_TRIGGER, ( left & 0x80 ) != 0 );
	pad_press ( state, pad_button::PADDLE_1, ( left & 0x20 ) != 0 );
	pad_press ( state, pad_button::PADDLE_2, ( left & 0x10 ) != 0 );
	pad_press ( state, pad_button::PADDLE_3, ( right & 0x10 ) != 0 );
	pad_press ( state, pad_button::PADDLE_4, ( right & 0x20 ) != 0 );
	pad_move ( state, pad_axis::LEFT_TRIGGER, ( left & 0x80 ) != 0 ? 1.0f : 0.0f );
	pad_move ( state, pad_axis::RIGHT_TRIGGER, ( right & 0x80 ) != 0 ? 1.0f : 0.0f );
	switch_unpack_twelve ( report + 6, x, y );
	pad_move ( state, pad_axis::LEFT_X, switch_stick_axis ( x, calibration.left.center_x, calibration.left.below_x, calibration.left.above_x ) );
	pad_move ( state, pad_axis::LEFT_Y, switch_stick_axis ( y, calibration.left.center_y, calibration.left.below_y, calibration.left.above_y ) );
	switch_unpack_twelve ( report + 9, x, y );
	pad_move ( state, pad_axis::RIGHT_X, switch_stick_axis ( x, calibration.right.center_x, calibration.right.below_x, calibration.right.above_x ) );
	pad_move ( state, pad_axis::RIGHT_Y, switch_stick_axis ( y, calibration.right.center_y, calibration.right.below_y, calibration.right.above_y ) );

	int32_t level = ( report [ 2 ] >> 4 ) & 0x0E;

	state.battery = static_cast < float > ( level > 8 ? 8 : level ) / 8.0f;
	state.charging = ( report [ 2 ] & 0x10 ) != 0;

	if ( report [ 0 ] == SWITCH_FULL_REPORT && size >= SWITCH_FULL_SIZE ) {

		const uint8_t* sample = report + 13;
		float push [ 3 ] = { };
		float turn [ 3 ] = { };

		for ( int32_t i = 0; i < 3; i++ ) {

			push [ i ] = static_cast < float > ( static_cast < int16_t > ( stock::read_le16 ( sample + i * 2 ) ) ) / SWITCH_COUNTS_PER_G * PAD_GRAVITY;
			turn [ i ] = static_cast < float > ( static_cast < int16_t > ( stock::read_le16 ( sample + 6 + i * 2 ) ) ) * SWITCH_GYRO_DEGREES_PER_COUNT * PAD_RADIANS_PER_DEGREE;

		}

		state.acceleration [ 0 ] = -push [ 1 ];
		state.acceleration [ 1 ] = push [ 2 ];
		state.acceleration [ 2 ] = -push [ 0 ];
		state.gyro [ 0 ] = -turn [ 1 ];
		state.gyro [ 1 ] = turn [ 2 ];
		state.gyro [ 2 ] = -turn [ 0 ];

	}

	return true;

}