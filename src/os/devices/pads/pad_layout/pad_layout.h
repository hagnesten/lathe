#pragma once

#include "stock/essentials/integers/integers.h"
#include "os/devices/pads/pad_state/pad_state.h"

#define PAD_RAW_BUTTONS 64
#define PAD_RAW_DPAD_UP 0x1u
#define PAD_RAW_DPAD_DOWN 0x2u
#define PAD_RAW_DPAD_RIGHT 0x4u
#define PAD_RAW_DPAD_LEFT 0x8u

namespace os {

	enum class pad_source : int32_t {

		X,
		Y,
		Z,
		RX,
		RY,
		RZ,
		SLIDER,
		DIAL,
		WHEEL,
		STEER,
		ACCELERATOR,
		BRAKE,
		CLUTCH,
		THROTTLE,
		RUDDER,
		COUNT,
		NONE = -1

	};

	struct pad_raw {

		uint64_t buttons = 0;
		float fractions [ static_cast < int32_t > ( pad_source::COUNT ) ] = { };
		float centered [ static_cast < int32_t > ( pad_source::COUNT ) ] = { };
		uint32_t present = 0;
		int32_t hat = PAD_HAT_CENTER;
		bool has_hat = false;
		uint32_t dpad = 0;
		bool home = false;
		bool back = false;

	};

	struct pad_layout_axis {

		pad_axis axis = pad_axis::NONE;
		bool invert = false;

	};

	struct pad_layout {

		pad_button buttons [ PAD_RAW_BUTTONS ] = { };
		pad_layout_axis axes [ static_cast < int32_t > ( pad_source::COUNT ) ];

	};

	const char* pad_source_name ( pad_source which );

	pad_source pad_source_named ( const char* name );

	bool pad_axis_centered ( pad_axis which );

	void pad_raw_set ( pad_raw& raw, pad_source which, int32_t value, int32_t least, int32_t most );

	void pad_layout_clear ( pad_layout& layout );

	void pad_layout_default ( pad_layout& layout );

	void pad_layout_apply ( const pad_layout& layout, const pad_raw& raw, pad_state& state );

}