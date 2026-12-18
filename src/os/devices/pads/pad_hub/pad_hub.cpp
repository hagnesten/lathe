#include "os/devices/pads/pad_hub/pad_hub.h"
#include "os/process/library/library.h"

bool os::pads_start ( pad_hub& hub ) {

	pads_stop ( hub );

	const char* names [ 3 ] = { "xinput1_4.dll", "xinput1_3.dll", "xinput9_1_0.dll" };

	for ( const char* name : names ) {

		hub.library = library_open ( name );

		if ( hub.library )
			break;

	}

	if ( !hub.library )
		return false;

	hub.get_state = reinterpret_cast < xinput_get_state > ( library_find ( hub.library, "XInputGetState" ) );
	hub.set_state = reinterpret_cast < xinput_set_state > ( library_find ( hub.library, "XInputSetState" ) );
	hub.get_abilities = reinterpret_cast < xinput_get_abilities > ( library_find ( hub.library, "XInputGetCapabilities" ) );
	hub.get_battery = reinterpret_cast < xinput_get_battery > ( library_find ( hub.library, "XInputGetBatteryInformation" ) );

	if ( !hub.get_state ) {

		pads_stop ( hub );

		return false;

	}

	return true;

}

void os::pads_stop ( pad_hub& hub ) {

	for ( pad_seat& seat : hub.seats ) {

		if ( seat.connected && seat.rumbling && hub.set_state ) {

			xinput_motors still;

			hub.set_state ( static_cast < uint32_t > ( seat.source ), &still );

		}

	}

	if ( hub.library )
		library_close ( hub.library );

	hub = pad_hub ( );

}

void os::pads_poll ( pad_hub& hub, int64_t now ) {

	for ( pad_seat& seat : hub.seats )
		seat.before = seat.now;

	if ( !hub.get_state )
		return;

	for ( int32_t slot = 0; slot < XINPUT_SLOTS; slot++ )
		pads_poll_xinput ( hub, slot, now );

	if ( hub.get_battery && now - hub.battery_read >= PAD_HUB_BATTERY_EVERY ) {

		hub.battery_read = now;

		for ( pad_seat& seat : hub.seats ) {

			xinput_battery battery;

			if ( seat.connected && ( seat.info.features & PAD_FEATURE_BATTERY ) != 0 && hub.get_battery ( static_cast < uint32_t > ( seat.source ), XINPUT_GAMEPAD_BATTERY, &battery ) == 0 )
				xinput_read_battery ( battery, seat.now );

		}

	}

}

void os::pads_poll_xinput ( pad_hub& hub, int32_t slot, int64_t now ) {

	pad_seat* seat = pads_seat_for ( hub, slot );

	if ( !seat && hub.searched_once [ slot ] && now - hub.searched [ slot ] < PAD_HUB_SEARCH_EVERY )
		return;

	xinput_report report;

	if ( hub.get_state ( static_cast < uint32_t > ( slot ), &report ) != 0 ) {

		hub.searched [ slot ] = now;
		hub.searched_once [ slot ] = true;

		if ( seat ) {

			*seat = pad_seat ( );
			hub.changes++;

		}

		return;

	}

	bool fresh = !seat;

	if ( fresh ) {

		seat = pads_free_seat ( hub );

		if ( !seat )
			return;

		xinput_abilities abilities;

		*seat = pad_seat ( );
		seat->connected = true;
		seat->source = slot;
		seat->info.id = hub.next_id++;
		seat->info.name = stock::text ( "XInput gamepad" );
		seat->info.family = pad_family::XINPUT;

		if ( hub.get_abilities && hub.get_abilities ( static_cast < uint32_t > ( slot ), XINPUT_FLAG_GAMEPAD, &abilities ) == 0 )
			xinput_describe ( abilities, seat->info );

		hub.changes++;

	}

	if ( fresh || report.packet != seat->packet ) {

		xinput_read ( report.pad, seat->info.kind, seat->now );
		seat->packet = report.packet;

	}

	if ( fresh )
		seat->before = seat->now;

	if ( seat->rumbling && now >= seat->rumble_until && hub.set_state ) {

		xinput_motors still;

		hub.set_state ( static_cast < uint32_t > ( slot ), &still );
		seat->rumbling = false;

	}

}

os::pad_seat* os::pads_seat_for ( pad_hub& hub, int32_t source ) {

	for ( pad_seat& seat : hub.seats )
		if ( seat.connected && seat.source == source )
			return &seat;

	return nullptr;

}

os::pad_seat* os::pads_free_seat ( pad_hub& hub ) {

	for ( pad_seat& seat : hub.seats )
		if ( !seat.connected )
			return &seat;

	return nullptr;

}

int32_t os::pads_connected ( const pad_hub& hub ) {

	int32_t count = 0;

	for ( const pad_seat& seat : hub.seats )
		count += seat.connected ? 1 : 0;

	return count;

}

bool os::pads_rumble ( pad_hub& hub, int32_t seat, float low, float high, int64_t lasting, int64_t now ) {

	if ( seat < 0 || seat >= PAD_HUB_SEATS || !hub.set_state )
		return false;

	pad_seat& one = hub.seats [ seat ];

	if ( !one.connected || ( one.info.features & PAD_FEATURE_RUMBLE ) == 0 )
		return false;

	xinput_motors motors = xinput_motors_for ( low, high );

	if ( hub.set_state ( static_cast < uint32_t > ( one.source ), &motors ) != 0 )
		return false;

	one.rumbling = motors.low != 0 || motors.high != 0;
	one.rumble_until = now + lasting;

	return true;

}

void os::pads_rumble_all ( pad_hub& hub, float low, float high, int64_t lasting, int64_t now ) {

	for ( int32_t i = 0; i < PAD_HUB_SEATS; i++ )
		if ( hub.seats [ i ].connected )
			pads_rumble ( hub, i, low, high, lasting, now );

}

bool os::pad_went_down ( const pad_seat& seat, pad_button which ) {

	return seat.connected && pad_held ( seat.now, which ) && !pad_held ( seat.before, which );

}