#pragma once

#include "stock/essentials/integers/integers.h"
#include "os/devices/pads/pad_state/pad_state.h"

#define SONY_VENDOR 0x054C
#define SONY_DUALSHOCK_FIRST 0x05C4
#define SONY_DUALSHOCK_SECOND 0x09CC
#define SONY_DUALSHOCK_DONGLE 0x0BA0
#define SONY_DUALSENSE 0x0CE6
#define SONY_DUALSENSE_EDGE 0x0DF2
#define SONY_CRC_INPUT 0xA1
#define SONY_CRC_OUTPUT 0xA2
#define SONY_CRC_FEATURE 0xA3
#define SONY_BASIC_REPORT 0x01
#define SONY_BASIC_SIZE 10
#define DUALSHOCK_USB_REPORT 0x01
#define DUALSHOCK_USB_SIZE 64
#define DUALSHOCK_BLUETOOTH_REPORT 0x11
#define DUALSHOCK_BLUETOOTH_SIZE 78
#define DUALSHOCK_TOUCH_WIDTH 1920
#define DUALSHOCK_TOUCH_HEIGHT 942
#define DUALSENSE_USB_REPORT 0x01
#define DUALSENSE_USB_SIZE 64
#define DUALSENSE_BLUETOOTH_REPORT 0x31
#define DUALSENSE_BLUETOOTH_SIZE 78
#define DUALSENSE_TOUCH_WIDTH 1920
#define DUALSENSE_TOUCH_HEIGHT 1080
#define SONY_DUALSHOCK_OUTPUT 0x05
#define SONY_DUALSHOCK_OUTPUT_SIZE 32
#define SONY_DUALSHOCK_WIRELESS_OUTPUT 0x11
#define SONY_DUALSENSE_OUTPUT 0x02
#define SONY_DUALSENSE_OUTPUT_SIZE 48
#define SONY_DUALSENSE_WIRELESS_OUTPUT 0x31
#define SONY_TRIGGER_SIZE 11
#define SONY_TRIGGER_ZONES 10
#define SONY_TRIGGER_LOOSE 0x05
#define SONY_TRIGGER_STIFF 0x21
#define SONY_TRIGGER_SNAP 0x25
#define SONY_TRIGGER_BUZZ 0x26
#define SONY_GYRO_DEGREES_PER_COUNT 0.06103515625f
#define SONY_COUNTS_PER_G 8192.0f

namespace os {

	bool sony_is_dualshock ( uint16_t vendor, uint16_t product );

	bool sony_is_dualsense ( uint16_t vendor, uint16_t product );

	uint32_t sony_crc ( uint8_t seed, const uint8_t* bytes, int32_t size );

	bool sony_crc_fits ( uint8_t seed, const uint8_t* report, int32_t size );

	void sony_crc_seal ( uint8_t seed, uint8_t* report, int32_t size );

	void sony_read_sticks ( const uint8_t* at, pad_state& state );

	void sony_read_face ( uint8_t face, pad_state& state );

	void sony_read_shoulders ( uint8_t shoulders, pad_state& state );

	void sony_read_motion ( const uint8_t* gyro, const uint8_t* acceleration, pad_state& state );

	void sony_read_touch ( const uint8_t* point, float width, float height, pad_touch& touch );

	bool sony_read_basic ( const uint8_t* report, int32_t size, pad_state& state );

	bool dualshock_read ( const uint8_t* report, int32_t size, pad_state& state );

	void dualsense_trigger ( const pad_trigger& how, uint8_t ( &out ) [ SONY_TRIGGER_SIZE ] );

	bool dualsense_read ( const uint8_t* report, int32_t size, pad_state& state );

}