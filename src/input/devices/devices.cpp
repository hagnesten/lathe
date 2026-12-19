#include "input/devices/devices.h"
#include "os/window/window_input/window_input.h"
#include "stock/strings/text/text.h"

void input::devices_sample ( const os::window* shown, const os::pad_hub* hub, device_frame& out ) {

	change_log kept = out.changes;

	out = device_frame ( );
	out.changes = kept;

	if ( shown ) {

		for ( int32_t i = 1; i < DEVICES_KEYS; i++ )
			out.keys [ i ] = os::key_down ( shown, static_cast < os::key > ( i ) );

		for ( int32_t i = 0; i < DEVICES_MOUSE; i++ )
			out.mouse [ i ] = os::mouse_down ( shown, static_cast < os::mouse_button > ( i ) );

	}

	if ( !hub )
		return;

	for ( int32_t i = 0; i < DEVICES_PADS; i++ ) {

		out.connected [ i ] = hub->seats [ i ].connected;

		if ( out.connected [ i ] )
			out.pads [ i ] = hub->seats [ i ].now;

	}

}

os::key input::devices_key_named ( const char* name ) {

	stock::text wanted ( name ? name : "" );

	for ( int32_t i = 1; i < DEVICES_KEYS; i++ )
		if ( wanted == os::key_name ( static_cast < os::key > ( i ) ) )
			return static_cast < os::key > ( i );

	return os::key::NONE;

}

os::mouse_button input::devices_mouse_named ( const char* name ) {

	stock::text wanted ( name ? name : "" );

	for ( int32_t i = 0; i < DEVICES_MOUSE; i++ )
		if ( wanted == devices_mouse_name ( static_cast < os::mouse_button > ( i ) ) )
			return static_cast < os::mouse_button > ( i );

	return os::mouse_button::COUNT;

}

const char* input::devices_mouse_name ( os::mouse_button which ) {

	const char* names [ DEVICES_MOUSE ] = { "left", "right", "middle", "back", "forward" };
	int32_t at = static_cast < int32_t > ( which );

	return at >= 0 && at < DEVICES_MOUSE ? names [ at ] : "none";

}