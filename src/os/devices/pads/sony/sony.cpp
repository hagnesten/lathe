#include "os/devices/pads/sony/sony.h"
#include "stock/codecs/crc/crc.h"
#include "stock/essentials/basics/basics.h"
#include "stock/essentials/endian/endian.h"
#include "stock/math/scalar/scalar.h"
#include "stock/memory/bytes/bytes.h"

bool os::sony_is_dualshock ( uint16_t vendor, uint16_t product ) {

	return vendor == SONY_VENDOR && ( product == SONY_DUALSHOCK_FIRST || product == SONY_DUALSHOCK_SECOND || product == SONY_DUALSHOCK_DONGLE );

}

bool os::sony_is_dualsense ( uint16_t vendor, uint16_t product ) {

	return vendor == SONY_VENDOR && ( product == SONY_DUALSENSE || product == SONY_DUALSENSE_EDGE );

}

uint32_t os::sony_crc ( uint8_t seed, const uint8_t* bytes, int32_t size ) {

	return stock::crc32 ( bytes, size, stock::crc32 ( &seed, 1 ) );

}

bool os::sony_crc_fits ( uint8_t seed, const uint8_t* report, int32_t size ) {

	if ( !report || size < 5 )
		return false;

	return sony_crc ( seed, report, size - 4 ) == stock::read_le32 ( report + size - 4 );

}

void os::sony_crc_seal ( uint8_t seed, uint8_t* report, int32_t size ) {

	if ( report && size >= 5 )
		stock::write_le32 ( report + size - 4, sony_crc ( seed, report, size - 4 ) );

}

void os::sony_read_sticks ( const uint8_t* at, pad_state& state ) {

	pad_move ( state, pad_axis::LEFT_X, pad_stick ( at [ 0 ], 0, 255 ) );
	pad_move ( state, pad_axis::LEFT_Y, -pad_stick ( at [ 1 ], 0, 255 ) );
	pad_move ( state, pad_axis::RIGHT_X, pad_stick ( at [ 2 ], 0, 255 ) );
	pad_move ( state, pad_axis::RIGHT_Y, -pad_stick ( at [ 3 ], 0, 255 ) );

}

void os::sony_read_face ( uint8_t face, pad_state& state ) {

	int32_t hat = face & 0x0F;

	pad_hat_press ( state, hat <= 7 ? hat : PAD_HAT_CENTER );
	pad_press ( state, pad_button::WEST, ( face & 0x10 ) != 0 );
	pad_press ( state, pad_button::SOUTH, ( face & 0x20 ) != 0 );
	pad_press ( state, pad_button::EAST, ( face & 0x40 ) != 0 );
	pad_press ( state, pad_button::NORTH, ( face & 0x80 ) != 0 );

}

void os::sony_read_shoulders ( uint8_t shoulders, pad_state& state ) {

	pad_press ( state, pad_button::LEFT_SHOULDER, ( shoulders & 0x01 ) != 0 );
	pad_press ( state, pad_button::RIGHT_SHOULDER, ( shoulders & 0x02 ) != 0 );
	pad_press ( state, pad_button::LEFT_TRIGGER, ( shoulders & 0x04 ) != 0 );
	pad_press ( state, pad_button::RIGHT_TRIGGER, ( shoulders & 0x08 ) != 0 );
	pad_press ( state, pad_button::SELECT, ( shoulders & 0x10 ) != 0 );
	pad_press ( state, pad_button::START, ( shoulders & 0x20 ) != 0 );
	pad_press ( state, pad_button::LEFT_STICK, ( shoulders & 0x40 ) != 0 );
	pad_press ( state, pad_button::RIGHT_STICK, ( shoulders & 0x80 ) != 0 );

}

void os::sony_read_motion ( const uint8_t* gyro, const uint8_t* acceleration, pad_state& state ) {

	for ( int32_t i = 0; i < 3; i++ ) {

		float turn = static_cast < float > ( static_cast < int16_t > ( stock::read_le16 ( gyro + i * 2 ) ) );
		float push = static_cast < float > ( static_cast < int16_t > ( stock::read_le16 ( acceleration + i * 2 ) ) );

		state.gyro [ i ] = turn * SONY_GYRO_DEGREES_PER_COUNT * PAD_RADIANS_PER_DEGREE;
		state.acceleration [ i ] = push / SONY_COUNTS_PER_G * PAD_GRAVITY;

	}

}

void os::sony_read_touch ( const uint8_t* point, float width, float height, pad_touch& touch ) {

	int32_t x = point [ 1 ] | ( ( point [ 2 ] & 0x0F ) << 8 );
	int32_t y = ( point [ 2 ] >> 4 ) | ( point [ 3 ] << 4 );

	touch.down = ( point [ 0 ] & 0x80 ) == 0;
	touch.id = point [ 0 ] & 0x7F;
	touch.x = static_cast < float > ( x ) / ( width - 1.0f );
	touch.y = static_cast < float > ( y ) / ( height - 1.0f );

	if ( touch.x > 1.0f )
		touch.x = 1.0f;

	if ( touch.y > 1.0f )
		touch.y = 1.0f;

}

bool os::sony_read_basic ( const uint8_t* report, int32_t size, pad_state& state ) {

	if ( !report || size < SONY_BASIC_SIZE || report [ 0 ] != SONY_BASIC_REPORT )
		return false;

	sony_read_sticks ( report + 1, state );
	sony_read_face ( report [ 5 ], state );
	sony_read_shoulders ( report [ 6 ], state );
	pad_press ( state, pad_button::HOME, ( report [ 7 ] & 0x01 ) != 0 );
	pad_press ( state, pad_button::TOUCHPAD, ( report [ 7 ] & 0x02 ) != 0 );
	pad_move ( state, pad_axis::LEFT_TRIGGER, pad_fraction ( report [ 8 ], 0, 255 ) );
	pad_move ( state, pad_axis::RIGHT_TRIGGER, pad_fraction ( report [ 9 ], 0, 255 ) );

	return true;

}

bool os::dualshock_read ( const uint8_t* report, int32_t size, pad_state& state ) {

	if ( !report || size < 1 )
		return false;

	const uint8_t* common = nullptr;

	if ( report [ 0 ] == DUALSHOCK_BLUETOOTH_REPORT ) {

		if ( size < DUALSHOCK_BLUETOOTH_SIZE || !sony_crc_fits ( SONY_CRC_INPUT, report, DUALSHOCK_BLUETOOTH_SIZE ) )
			return false;

		common = report + 3;

	} else if ( report [ 0 ] == DUALSHOCK_USB_REPORT ) {

		if ( size < DUALSHOCK_USB_SIZE )
			return sony_read_basic ( report, size, state );

		common = report + 1;

	} else {

		return false;

	}

	sony_read_sticks ( common, state );
	sony_read_face ( common [ 4 ], state );
	sony_read_shoulders ( common [ 5 ], state );
	pad_press ( state, pad_button::HOME, ( common [ 6 ] & 0x01 ) != 0 );
	pad_press ( state, pad_button::TOUCHPAD, ( common [ 6 ] & 0x02 ) != 0 );
	pad_move ( state, pad_axis::LEFT_TRIGGER, pad_fraction ( common [ 7 ], 0, 255 ) );
	pad_move ( state, pad_axis::RIGHT_TRIGGER, pad_fraction ( common [ 8 ], 0, 255 ) );
	sony_read_motion ( common + 12, common + 18, state );

	int32_t level = common [ 29 ] & 0x0F;
	bool cable = ( common [ 29 ] & 0x10 ) != 0;

	state.battery = level >= 10 ? 1.0f : static_cast < float > ( level * 10 + 5 ) / 100.0f;
	state.charging = cable && level < 10;

	for ( int32_t i = 0; i < PAD_TOUCH_COUNT; i++ )
		sony_read_touch ( common + 34 + i * 4, DUALSHOCK_TOUCH_WIDTH, DUALSHOCK_TOUCH_HEIGHT, state.touches [ i ] );

	if ( common [ 32 ] == 0 )
		for ( int32_t i = 0; i < PAD_TOUCH_COUNT; i++ )
			state.touches [ i ].down = false;

	return true;

}

void os::dualsense_trigger ( const pad_trigger& how, uint8_t ( &out ) [ SONY_TRIGGER_SIZE ] ) {

	int32_t from = static_cast < int32_t > ( stock::clamp ( how.from, 0.0f, 0.99f ) * SONY_TRIGGER_ZONES );
	int32_t to = stock::max ( static_cast < int32_t > ( stock::clamp ( how.to, 0.0f, 1.0f ) * SONY_TRIGGER_ZONES + 0.5f ), from + 1 );
	int32_t strength = static_cast < int32_t > ( stock::clamp ( how.strength, 0.0f, 1.0f ) * 8.0f + 0.5f );
	uint32_t strengths = 0;
	uint16_t zones = 0;

	stock::bytes_zero ( out, SONY_TRIGGER_SIZE );
	out [ 0 ] = SONY_TRIGGER_LOOSE;

	if ( how.feel == trigger_feel::LOOSE || strength == 0 )
		return;

	if ( how.feel == trigger_feel::SNAP ) {

		from = stock::clamp ( from, 2, 7 );
		to = stock::clamp ( to, from + 1, 8 );
		out [ 0 ] = SONY_TRIGGER_SNAP;
		stock::write_le16 ( out + 1, static_cast < uint16_t > ( 1 << from | 1 << to ) );
		out [ 3 ] = static_cast < uint8_t > ( strength - 1 );

		return;

	}

	for ( int32_t zone = from; zone < to; zone++ ) {

		zones |= static_cast < uint16_t > ( 1 << zone );
		strengths |= static_cast < uint32_t > ( strength - 1 ) << ( zone * 3 );

	}

	out [ 0 ] = how.feel == trigger_feel::STIFF ? SONY_TRIGGER_STIFF : SONY_TRIGGER_BUZZ;
	stock::write_le16 ( out + 1, zones );
	stock::write_le32 ( out + 3, strengths );

	if ( how.feel == trigger_feel::BUZZ )
		out [ 9 ] = static_cast < uint8_t > ( stock::clamp ( how.rate, 1.0f, 255.0f ) );

}

bool os::dualsense_read ( const uint8_t* report, int32_t size, pad_state& state ) {

	if ( !report || size < 1 )
		return false;

	const uint8_t* common = nullptr;

	if ( report [ 0 ] == DUALSENSE_BLUETOOTH_REPORT ) {

		if ( size < DUALSENSE_BLUETOOTH_SIZE || !sony_crc_fits ( SONY_CRC_INPUT, report, DUALSENSE_BLUETOOTH_SIZE ) )
			return false;

		common = report + 2;

	} else if ( report [ 0 ] == DUALSENSE_USB_REPORT ) {

		if ( size < DUALSENSE_USB_SIZE )
			return sony_read_basic ( report, size, state );

		common = report + 1;

	} else {

		return false;

	}

	sony_read_sticks ( common, state );
	pad_move ( state, pad_axis::LEFT_TRIGGER, pad_fraction ( common [ 4 ], 0, 255 ) );
	pad_move ( state, pad_axis::RIGHT_TRIGGER, pad_fraction ( common [ 5 ], 0, 255 ) );
	sony_read_face ( common [ 7 ], state );
	sony_read_shoulders ( common [ 8 ], state );
	pad_press ( state, pad_button::HOME, ( common [ 9 ] & 0x01 ) != 0 );
	pad_press ( state, pad_button::TOUCHPAD, ( common [ 9 ] & 0x02 ) != 0 );
	pad_press ( state, pad_button::MUTE, ( common [ 9 ] & 0x04 ) != 0 );
	pad_press ( state, pad_extra ( 0 ), ( common [ 9 ] & 0x10 ) != 0 );
	pad_press ( state, pad_extra ( 1 ), ( common [ 9 ] & 0x20 ) != 0 );
	pad_press ( state, pad_button::PADDLE_1, ( common [ 9 ] & 0x40 ) != 0 );
	pad_press ( state, pad_button::PADDLE_2, ( common [ 9 ] & 0x80 ) != 0 );
	sony_read_motion ( common + 15, common + 21, state );

	for ( int32_t i = 0; i < PAD_TOUCH_COUNT; i++ )
		sony_read_touch ( common + 32 + i * 4, DUALSENSE_TOUCH_WIDTH, DUALSENSE_TOUCH_HEIGHT, state.touches [ i ] );

	int32_t level = common [ 52 ] & 0x0F;
	int32_t power = common [ 52 ] >> 4;

	if ( power <= 2 ) {

		state.battery = power == 2 || level >= 10 ? 1.0f : static_cast < float > ( level * 10 + 5 ) / 100.0f;
		state.charging = power == 1;

	} else {

		state.battery = -1.0f;
		state.charging = false;

	}

	return true;

}