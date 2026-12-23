#include "os/devices/pads/hid_pad/hid_pad.h"
#include "os/devices/hid/report_descriptor/report_descriptor.h"
#include "os/devices/pads/generic/generic.h"
#include "os/devices/pads/sony/sony.h"
#include "stock/math/scalar/scalar.h"
#include "stock/memory/bytes/bytes.h"

constinit const uint16_t os::hid_pad_wheels [ HID_PAD_WHEELS ] = { 0xC299, 0xC29B, 0xC24F, 0xC262, 0xC266, 0xC26E };

bool os::hid_pad_has ( const hid_pad& of, pad_source which ) {

	for ( const hid_control& one : of.controls )
		if ( !one.button && generic_source ( one.usage ) == which )
			return true;

	return false;

}

os::pad_family os::hid_pad_family ( uint16_t vendor, uint16_t product ) {

	if ( sony_is_dualshock ( vendor, product ) )
		return pad_family::DUALSHOCK;

	if ( sony_is_dualsense ( vendor, product ) )
		return pad_family::DUALSENSE;

	if ( vendor != SWITCH_VENDOR )
		return pad_family::GENERIC;

	return product == SWITCH_PRO_CONTROLLER ? pad_family::SWITCH_PRO : product == SWITCH_JOYCON_LEFT ? pad_family::JOYCON_LEFT : product == SWITCH_JOYCON_RIGHT ? pad_family::JOYCON_RIGHT : pad_family::GENERIC;

}

os::pad_kind os::hid_pad_kind ( const hid_pad& of ) {

	bool wheel = hid_pad_has ( of, pad_source::STEER );

	for ( uint16_t product : hid_pad_wheels )
		wheel = wheel || ( of.vendor == HID_PAD_LOGITECH && of.product == product );

	if ( wheel )
		return pad_kind::WHEEL;

	if ( of.family != pad_family::GENERIC || of.application == GENERIC_USAGE_GAMEPAD )
		return pad_kind::GAMEPAD;

	bool two_sticks = hid_pad_has ( of, pad_source::Z ) && hid_pad_has ( of, pad_source::RZ ) && !hid_pad_has ( of, pad_source::SLIDER );
	bool flown = hid_pad_has ( of, pad_source::RZ ) || hid_pad_has ( of, pad_source::THROTTLE ) || hid_pad_has ( of, pad_source::RUDDER );

	return flown && !two_sticks ? pad_kind::FLIGHT_STICK : pad_kind::GAMEPAD;

}

void os::hid_pad_describe ( hid_pad& of, const stock::text& name, pad_info& info ) {

	of.family = hid_pad_family ( of.vendor, of.product );
	info.name = name.empty ( ) ? stock::text ( "Gamepad" ) : name;
	info.vendor = of.vendor;
	info.product = of.product;
	info.kind = hid_pad_kind ( of );
	info.family = of.family;
	info.link = of.link;
	info.features = of.family == pad_family::GENERIC ? 0u : PAD_FEATURE_MOTION | PAD_FEATURE_BATTERY;

	if ( of.family == pad_family::DUALSHOCK || of.family == pad_family::DUALSENSE )
		info.features |= PAD_FEATURE_RUMBLE | PAD_FEATURE_TOUCHPAD | PAD_FEATURE_LIGHT;

	if ( of.family == pad_family::DUALSENSE )
		info.features |= PAD_FEATURE_TRIGGER_EFFECTS;

	hid_pad_lay_out ( of, info.kind );

}

void os::hid_pad_lay_out ( hid_pad& of, pad_kind kind ) {

	auto give = [ & ] ( pad_source from, pad_axis to, bool invert ) {

		of.layout.axes [ static_cast < int32_t > ( from ) ] = { to, invert };

	};

	pad_layout_default ( of.layout );

	if ( kind == pad_kind::WHEEL ) {

		give ( pad_source::X, pad_axis::STEER, false );

		if ( of.vendor != HID_PAD_LOGITECH )
			return;

		give ( pad_source::Y, pad_axis::CLUTCH, true );
		give ( pad_source::Z, pad_axis::THROTTLE, true );
		give ( pad_source::RZ, pad_axis::BRAKE, true );

		return;

	}

	if ( kind == pad_kind::FLIGHT_STICK ) {

		bool lever = hid_pad_has ( of, pad_source::THROTTLE );
		bool slider = hid_pad_has ( of, pad_source::SLIDER );

		give ( pad_source::RZ, pad_axis::TWIST, false );
		give ( pad_source::Z, lever || slider ? pad_axis::RIGHT_X : pad_axis::THROTTLE, !lever && !slider );
		give ( pad_source::SLIDER, lever ? pad_axis::SLIDER : pad_axis::THROTTLE, !lever );
		give ( pad_source::RX, pad_axis::RIGHT_X, false );
		give ( pad_source::RY, pad_axis::RIGHT_Y, true );

		return;

	}

	if ( hid_pad_has ( of, pad_source::RX ) && hid_pad_has ( of, pad_source::RY ) && !hid_pad_has ( of, pad_source::RZ ) ) {

		give ( pad_source::RX, pad_axis::RIGHT_X, false );
		give ( pad_source::RY, pad_axis::RIGHT_Y, true );
		give ( pad_source::Z, pad_axis::NONE, false );

	}

}

bool os::hid_pad_read ( const hid_pad& of, const uint8_t* report, int32_t size, pad_state& state ) {

	if ( of.family == pad_family::DUALSHOCK )
		return dualshock_read ( report, size, state );

	if ( of.family == pad_family::DUALSENSE )
		return dualsense_read ( report, size, state );

	return of.family != pad_family::GENERIC && switch_read ( report, size, of.calibration, state );

}

bool os::hid_pad_take ( hid_pad& of, uint8_t report, const hid_datum* data, int32_t count, pad_state& state ) {

	bool ours = false;

	for ( const hid_control& one : of.controls ) {

		if ( one.report != report )
			continue;

		ours = true;

		if ( one.button )
			generic_clear ( of.raw, one.usage );
		else if ( one.usage == GENERIC_USAGE_HAT )
			of.raw.hat = PAD_HAT_CENTER;

	}

	if ( !ours )
		return false;

	for ( int32_t i = 0; i < count; i++ ) {

		if ( data [ i ].control >= of.controls.count ( ) )
			continue;

		const hid_control& one = of.controls [ data [ i ].control ];

		if ( one.report != report )
			continue;

		if ( one.button )
			generic_note ( of.raw, one.usage, ( data [ i ].value & 0xFFu ) != 0 ? 1 : 0, 0, 1 );
		else
			generic_note ( of.raw, one.usage, hid_pad_value ( one, data [ i ].value ), one.least, one.most );

	}

	pad_layout_apply ( of.layout, of.raw, state );

	return true;

}

int32_t os::hid_pad_value ( const hid_control& control, uint32_t value ) {

	if ( control.least >= 0 || control.bits <= 0 || control.bits >= 32 )
		return static_cast < int32_t > ( value );

	uint32_t sign = 1u << ( control.bits - 1 );

	return static_cast < int32_t > ( ( value & ( ( sign << 1 ) - 1u ) ) ^ sign ) - static_cast < int32_t > ( sign );

}

int32_t os::hid_pad_tell ( hid_pad& of, float low, float high, const pad_dress& dress, uint8_t ( &out ) [ HID_PAD_OUTPUT ] ) {

	bool wireless = of.link == pad_link::WIRELESS;
	uint8_t strong = static_cast < uint8_t > ( stock::clamp ( low, 0.0f, 1.0f ) * 255.0f + 0.5f );
	uint8_t weak = static_cast < uint8_t > ( stock::clamp ( high, 0.0f, 1.0f ) * 255.0f + 0.5f );

	uint8_t light [ 3 ];

	for ( int32_t i = 0; i < 3; i++ )
		light [ i ] = static_cast < uint8_t > ( stock::clamp ( dress.light [ i ], 0.0f, 1.0f ) * 255.0f + 0.5f );

	stock::bytes_zero ( out, HID_PAD_OUTPUT );

	if ( of.family == pad_family::DUALSHOCK ) {

		uint8_t* at = out + ( wireless ? 3 : 1 );

		out [ 0 ] = wireless ? SONY_DUALSHOCK_WIRELESS_OUTPUT : SONY_DUALSHOCK_OUTPUT;
		at [ 0 ] = dress.lit ? 3 : 1;
		at [ 3 ] = weak;
		at [ 4 ] = strong;

		for ( int32_t i = 0; i < 3 && dress.lit; i++ )
			at [ 5 + i ] = light [ i ];

		if ( !wireless )
			return SONY_DUALSHOCK_OUTPUT_SIZE;

		out [ 1 ] = 0xC0;

	} else if ( of.family == pad_family::DUALSENSE ) {

		uint8_t* at = out + ( wireless ? 3 : 1 );

		out [ 0 ] = wireless ? SONY_DUALSENSE_WIRELESS_OUTPUT : SONY_DUALSENSE_OUTPUT;
		uint8_t feels [ 2 ] [ SONY_TRIGGER_SIZE ];

		dualsense_trigger ( dress.right, feels [ 0 ] );
		dualsense_trigger ( dress.left, feels [ 1 ] );
		at [ 0 ] = 0x0F;
		at [ 2 ] = weak;
		at [ 3 ] = strong;
		stock::bytes_copy ( at + 10, feels, sizeof ( feels ) );

		if ( dress.lit ) {

			at [ 1 ] = 0x04;
			at [ 38 ] = of.lit ? 0 : 0x02;
			at [ 41 ] = of.lit ? 0 : 0x02;
			stock::bytes_copy ( at + 44, light, sizeof ( light ) );
			of.lit = true;

		}

		if ( !wireless )
			return SONY_DUALSENSE_OUTPUT_SIZE;

		out [ 1 ] = static_cast < uint8_t > ( of.sent << 4 );
		out [ 2 ] = 0x10;
		of.sent = ( of.sent + 1 ) & 15;

	} else {

		return 0;

	}

	sony_crc_seal ( SONY_CRC_OUTPUT, out, HID_PAD_OUTPUT );

	return HID_PAD_OUTPUT;

}