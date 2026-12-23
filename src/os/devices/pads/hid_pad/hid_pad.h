#pragma once

#include "stock/containers/list/list.h"
#include "stock/essentials/integers/integers.h"
#include "os/devices/pads/pad_layout/pad_layout.h"
#include "os/devices/pads/pad_state/pad_state.h"
#include "os/devices/pads/switch_pro/switch_pro.h"

#define HID_PAD_OUTPUT 78
#define HID_PAD_CONTROLS_MOST 4096
#define HID_PAD_LOGITECH 0x046D
#define HID_PAD_WHEELS 6

namespace os {

	struct hid_control {

		uint32_t usage = 0;
		int32_t least = 0;
		int32_t most = 0;
		int32_t bits = 0;
		uint8_t report = 0;
		bool button = false;

	};

	struct hid_datum {

		uint16_t control = 0;
		uint16_t spare = 0;
		uint32_t value = 0;

	};

	struct hid_pad {

		uint16_t vendor = 0;
		uint16_t product = 0;
		uint32_t application = 0;
		pad_link link = pad_link::UNKNOWN;
		pad_family family = pad_family::GENERIC;
		stock::list < hid_control > controls;
		pad_layout layout;
		pad_raw raw;
		switch_calibration calibration;
		uint8_t sent = 0;
		bool lit = false;

	};

	extern const uint16_t hid_pad_wheels [ HID_PAD_WHEELS ];

	bool hid_pad_has ( const hid_pad& of, pad_source which );

	pad_family hid_pad_family ( uint16_t vendor, uint16_t product );

	pad_kind hid_pad_kind ( const hid_pad& of );

	void hid_pad_describe ( hid_pad& of, const stock::text& name, pad_info& info );

	void hid_pad_lay_out ( hid_pad& of, pad_kind kind );

	bool hid_pad_read ( const hid_pad& of, const uint8_t* report, int32_t size, pad_state& state );

	bool hid_pad_take ( hid_pad& of, uint8_t report, const hid_datum* data, int32_t count, pad_state& state );

	int32_t hid_pad_value ( const hid_control& control, uint32_t value );

	int32_t hid_pad_tell ( hid_pad& of, float low, float high, const pad_dress& dress, uint8_t ( &out ) [ HID_PAD_OUTPUT ] );

}