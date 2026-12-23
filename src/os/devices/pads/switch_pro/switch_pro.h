#pragma once

#include "stock/essentials/integers/integers.h"
#include "os/devices/pads/pad_state/pad_state.h"

#define SWITCH_VENDOR 0x057E
#define SWITCH_JOYCON_LEFT 0x2006
#define SWITCH_JOYCON_RIGHT 0x2007
#define SWITCH_PRO_CONTROLLER 0x2009
#define SWITCH_FULL_REPORT 0x30
#define SWITCH_FULL_SIZE 49
#define SWITCH_REPLY_REPORT 0x21
#define SWITCH_SIMPLE_REPORT 0x3F
#define SWITCH_ASK_REPORT 0x01
#define SWITCH_ASK_SIZE 49
#define SWITCH_ASK_MODE 0x03
#define SWITCH_ASK_MOTION 0x40
#define SWITCH_WIRE_REPORT 0x80
#define SWITCH_STICK_CENTER 2048
#define SWITCH_STICK_REACH 1600
#define SWITCH_GYRO_DEGREES_PER_COUNT 0.06103515625f
#define SWITCH_COUNTS_PER_G 4096.0f

namespace os {

	struct switch_stick_calibration {

		int32_t center_x = SWITCH_STICK_CENTER;
		int32_t center_y = SWITCH_STICK_CENTER;
		int32_t below_x = SWITCH_STICK_REACH;
		int32_t below_y = SWITCH_STICK_REACH;
		int32_t above_x = SWITCH_STICK_REACH;
		int32_t above_y = SWITCH_STICK_REACH;

	};

	struct switch_calibration {

		switch_stick_calibration left;
		switch_stick_calibration right;

	};

	bool switch_is_pad ( uint16_t vendor, uint16_t product );

	void switch_unpack_twelve ( const uint8_t* three, int32_t& first, int32_t& second );

	bool switch_read_stick_calibration ( const uint8_t* nine, bool left, switch_stick_calibration& out );

	float switch_stick_axis ( int32_t value, int32_t center, int32_t below, int32_t above );

	void switch_ask ( uint8_t number, uint8_t what, uint8_t argument, uint8_t ( &out ) [ SWITCH_ASK_SIZE ] );

	bool switch_read ( const uint8_t* report, int32_t size, const switch_calibration& calibration, pad_state& state );

}