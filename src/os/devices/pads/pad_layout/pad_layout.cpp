#include "os/devices/pads/pad_layout/pad_layout.h"

const char* os::pad_source_name ( pad_source which ) {

	const char* names [ static_cast < int32_t > ( pad_source::COUNT ) ] = { "x", "y", "z", "rx", "ry", "rz", "slider", "dial", "wheel", "steer", "accelerator", "brake", "clutch", "throttle", "rudder" };
	int32_t at = static_cast < int32_t > ( which );

	return at >= 0 && at < static_cast < int32_t > ( pad_source::COUNT ) ? names [ at ] : "none";

}

os::pad_source os::pad_source_named ( const char* name ) {

	if ( !name )
		return pad_source::NONE;

	for ( int32_t at = 0; at < static_cast < int32_t > ( pad_source::COUNT ); at++ )
		if ( stock::equal ( name, pad_source_name ( static_cast < pad_source > ( at ) ) ) )
			return static_cast < pad_source > ( at );

	return pad_source::NONE;

}

bool os::pad_axis_centered ( pad_axis which ) {

	return which == pad_axis::LEFT_X || which == pad_axis::LEFT_Y || which == pad_axis::RIGHT_X || which == pad_axis::RIGHT_Y || which == pad_axis::STEER || which == pad_axis::TWIST;

}

void os::pad_raw_set ( pad_raw& raw, pad_source which, int32_t value, int32_t least, int32_t most ) {

	int32_t at = static_cast < int32_t > ( which );

	if ( at < 0 || at >= static_cast < int32_t > ( pad_source::COUNT ) )
		return;

	raw.fractions [ at ] = pad_fraction ( value, least, most );
	raw.centered [ at ] = pad_stick ( value, least, most );
	raw.present |= 1u << at;

}

void os::pad_layout_clear ( pad_layout& layout ) {

	for ( int32_t i = 0; i < PAD_RAW_BUTTONS; i++ )
		layout.buttons [ i ] = pad_button::NONE;

	for ( int32_t i = 0; i < static_cast < int32_t > ( pad_source::COUNT ); i++ )
		layout.axes [ i ] = pad_layout_axis ( );

}

void os::pad_layout_default ( pad_layout& layout ) {

	pad_button order [ 14 ] = { pad_button::SOUTH, pad_button::EAST, pad_button::WEST, pad_button::NORTH, pad_button::LEFT_SHOULDER, pad_button::RIGHT_SHOULDER, pad_button::LEFT_TRIGGER, pad_button::RIGHT_TRIGGER, pad_button::SELECT, pad_button::START, pad_button::LEFT_STICK, pad_button::RIGHT_STICK, pad_button::HOME, pad_button::TOUCHPAD };

	pad_layout_clear ( layout );

	for ( int32_t i = 0; i < PAD_RAW_BUTTONS; i++ )
		layout.buttons [ i ] = i < 14 ? order [ i ] : pad_extra ( i - 14 );

	layout.axes [ static_cast < int32_t > ( pad_source::X ) ] = { pad_axis::LEFT_X, false };
	layout.axes [ static_cast < int32_t > ( pad_source::Y ) ] = { pad_axis::LEFT_Y, true };
	layout.axes [ static_cast < int32_t > ( pad_source::Z ) ] = { pad_axis::RIGHT_X, false };
	layout.axes [ static_cast < int32_t > ( pad_source::RZ ) ] = { pad_axis::RIGHT_Y, true };
	layout.axes [ static_cast < int32_t > ( pad_source::RX ) ] = { pad_axis::LEFT_TRIGGER, false };
	layout.axes [ static_cast < int32_t > ( pad_source::RY ) ] = { pad_axis::RIGHT_TRIGGER, false };
	layout.axes [ static_cast < int32_t > ( pad_source::SLIDER ) ] = { pad_axis::SLIDER, false };
	layout.axes [ static_cast < int32_t > ( pad_source::DIAL ) ] = { pad_axis::TWIST, false };
	layout.axes [ static_cast < int32_t > ( pad_source::STEER ) ] = { pad_axis::STEER, false };
	layout.axes [ static_cast < int32_t > ( pad_source::ACCELERATOR ) ] = { pad_axis::THROTTLE, false };
	layout.axes [ static_cast < int32_t > ( pad_source::BRAKE ) ] = { pad_axis::BRAKE, false };
	layout.axes [ static_cast < int32_t > ( pad_source::CLUTCH ) ] = { pad_axis::CLUTCH, false };
	layout.axes [ static_cast < int32_t > ( pad_source::THROTTLE ) ] = { pad_axis::THROTTLE, false };
	layout.axes [ static_cast < int32_t > ( pad_source::RUDDER ) ] = { pad_axis::TWIST, false };

}

void os::pad_layout_apply ( const pad_layout& layout, const pad_raw& raw, pad_state& state ) {

	for ( int32_t i = 0; i < PAD_RAW_BUTTONS; i++ )
		if ( layout.buttons [ i ] != pad_button::NONE )
			pad_press ( state, layout.buttons [ i ], ( raw.buttons & ( 1ull << i ) ) != 0 );

	for ( int32_t i = 0; i < static_cast < int32_t > ( pad_source::COUNT ); i++ ) {

		const pad_layout_axis& way = layout.axes [ i ];

		if ( way.axis == pad_axis::NONE || ( raw.present & ( 1u << i ) ) == 0 )
			continue;

		float value = 0.0f;

		if ( pad_axis_centered ( way.axis ) )
			value = way.invert ? -raw.centered [ i ] : raw.centered [ i ];
		else
			value = way.invert ? 1.0f - raw.fractions [ i ] : raw.fractions [ i ];

		pad_move ( state, way.axis, value );

	}

	if ( raw.has_hat ) {

		pad_hat_press ( state, raw.hat );

	} else {

		pad_press ( state, pad_button::DPAD_UP, ( raw.dpad & PAD_RAW_DPAD_UP ) != 0 );
		pad_press ( state, pad_button::DPAD_DOWN, ( raw.dpad & PAD_RAW_DPAD_DOWN ) != 0 );
		pad_press ( state, pad_button::DPAD_RIGHT, ( raw.dpad & PAD_RAW_DPAD_RIGHT ) != 0 );
		pad_press ( state, pad_button::DPAD_LEFT, ( raw.dpad & PAD_RAW_DPAD_LEFT ) != 0 );

	}

	if ( raw.home )
		pad_press ( state, pad_button::HOME, true );

	if ( raw.back )
		pad_press ( state, pad_button::SELECT, true );

}