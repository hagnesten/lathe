#include "os/devices/pads/generic/generic.h"

bool os::generic_is_pad ( uint32_t application ) {

	return application == GENERIC_USAGE_JOYSTICK || application == GENERIC_USAGE_GAMEPAD || application == GENERIC_USAGE_MULTI_AXIS;

}

os::pad_source os::generic_source ( uint32_t usage ) {

	uint32_t page = usage >> 16;
	uint32_t id = usage & 0xFFFFu;

	if ( page == HID_PAGE_DESKTOP && id >= 0x30 && id <= 0x38 )
		return static_cast < pad_source > ( static_cast < int32_t > ( pad_source::X ) + static_cast < int32_t > ( id - 0x30 ) );

	if ( page == HID_PAGE_SIMULATION ) {

		if ( id == 0xBA )
			return pad_source::RUDDER;

		if ( id == 0xBB )
			return pad_source::THROTTLE;

		if ( id == 0xC4 )
			return pad_source::ACCELERATOR;

		if ( id == 0xC5 )
			return pad_source::BRAKE;

		if ( id == 0xC6 )
			return pad_source::CLUTCH;

		if ( id == 0xC8 )
			return pad_source::STEER;

	}

	return pad_source::NONE;

}

void os::generic_clear ( pad_raw& raw, uint32_t usage ) {

	uint32_t page = usage >> 16;
	uint32_t id = usage & 0xFFFFu;

	if ( page == HID_PAGE_BUTTON && id >= 1 && id <= PAD_RAW_BUTTONS )
		raw.buttons &= ~( 1ull << ( id - 1 ) );
	else if ( page == HID_PAGE_DESKTOP && id >= 0x90 && id <= 0x93 )
		raw.dpad &= ~( 1u << ( id - 0x90 ) );
	else if ( page == HID_PAGE_CONSUMER && id == 0x223 )
		raw.home = false;
	else if ( page == HID_PAGE_CONSUMER && id == 0x224 )
		raw.back = false;

}

void os::generic_note ( pad_raw& raw, uint32_t usage, int32_t value, int32_t least, int32_t most ) {

	uint32_t page = usage >> 16;
	uint32_t id = usage & 0xFFFFu;

	if ( page == HID_PAGE_BUTTON ) {

		if ( id >= 1 && id <= PAD_RAW_BUTTONS ) {

			if ( value != 0 )
				raw.buttons |= 1ull << ( id - 1 );
			else
				raw.buttons &= ~( 1ull << ( id - 1 ) );

		}

		return;

	}

	if ( usage == GENERIC_USAGE_HAT ) {

		int64_t range = static_cast < int64_t > ( most ) - least;
		int64_t step = static_cast < int64_t > ( value ) - least;

		raw.has_hat = true;
		raw.hat = PAD_HAT_CENTER;

		if ( value >= least && value <= most ) {

			if ( range == 3 )
				raw.hat = static_cast < int32_t > ( step * 2 );
			else if ( range >= 7 && step <= 7 )
				raw.hat = static_cast < int32_t > ( step );

		}

		return;

	}

	if ( page == HID_PAGE_DESKTOP && id >= 0x90 && id <= 0x93 ) {

		if ( value != 0 )
			raw.dpad |= 1u << ( id - 0x90 );
		else
			raw.dpad &= ~( 1u << ( id - 0x90 ) );

		return;

	}

	if ( page == HID_PAGE_CONSUMER && ( id == 0x223 || id == 0x224 ) ) {

		if ( id == 0x223 )
			raw.home = value != 0;
		else
			raw.back = value != 0;

		return;

	}

	pad_source source = generic_source ( usage );

	if ( source != pad_source::NONE )
		pad_raw_set ( raw, source, value, least, most );

}

bool os::generic_read ( const hid_layout& layout, const uint8_t* report, int32_t size, pad_raw& raw ) {

	if ( !report || size < 1 )
		return false;

	uint8_t id = layout.numbered ? report [ 0 ] : 0;

	if ( !hid_find_report ( layout, hid_kind::INPUT, id ) )
		return false;

	for ( const hid_field& field : layout.fields ) {

		if ( field.kind != hid_kind::INPUT || field.report_id != id || ( field.flags & HID_FLAG_CONSTANT ) != 0 )
			continue;

		if ( ( field.flags & HID_FLAG_VARIABLE ) != 0 ) {

			for ( int32_t slot = 0; slot < field.count; slot++ ) {

				int32_t value = 0;

				if ( hid_read_value ( layout, field, report, size, slot, value ) )
					generic_note ( raw, hid_usage_at ( layout, field, slot ), value, field.logical_least, field.logical_most );

			}

			continue;

		}

		int32_t usages = hid_usage_count ( layout, field );

		for ( int32_t k = 0; k < usages && k < 256; k++ )
			generic_clear ( raw, hid_usage_at ( layout, field, k ) );

		for ( int32_t slot = 0; slot < field.count; slot++ ) {

			int32_t value = 0;

			if ( !hid_read_value ( layout, field, report, size, slot, value ) || value < field.logical_least || value > field.logical_most )
				continue;

			int64_t index = static_cast < int64_t > ( value ) - field.logical_least;

			if ( index < usages )
				generic_note ( raw, hid_usage_at ( layout, field, static_cast < int32_t > ( index ) ), 1, 0, 1 );

		}

	}

	return true;

}