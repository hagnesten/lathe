#include "os/devices/pads/pad_hub/pad_hub.h"
#include "os/process/library/library.h"
#include "os/linux/pads/pads.h"
#include "os/windows/pads/pads.h"
#include "os/time/clock/clock.h"
#include "stock/memory/allocator/allocator.h"

bool os::pads_start ( pad_hub& hub ) {

	pads_stop ( hub );

	bool devices = pads_devices_start ( hub );
	const char* names [ 3 ] = { "xinput1_4.dll", "xinput1_3.dll", "xinput9_1_0.dll" };

	for ( const char* name : names ) {

		hub.library = library_open ( name );

		if ( hub.library )
			break;

	}

	if ( !hub.library )
		return devices;

	hub.get_state = reinterpret_cast < xinput_get_state > ( library_find ( hub.library, "XInputGetState" ) );
	hub.set_state = reinterpret_cast < xinput_set_state > ( library_find ( hub.library, "XInputSetState" ) );
	hub.get_abilities = reinterpret_cast < xinput_get_abilities > ( library_find ( hub.library, "XInputGetCapabilities" ) );
	hub.get_battery = reinterpret_cast < xinput_get_battery > ( library_find ( hub.library, "XInputGetBatteryInformation" ) );

	if ( !hub.get_state ) {

		library_close ( hub.library );
		hub.library = nullptr;
		hub.set_state = nullptr;
		hub.get_abilities = nullptr;
		hub.get_battery = nullptr;

		return devices;

	}

	return true;

}

void os::pads_stop ( pad_hub& hub ) {

	for ( pad_seat& seat : hub.seats ) {

		if ( seat.connected && seat.rumbling && hub.set_state && seat.source < PAD_HUB_DEVICE_SOURCE ) {

			xinput_motors still;

			hub.set_state ( static_cast < uint32_t > ( seat.source ), &still );

		}

	}

	pads_devices_stop ( hub );

	if ( hub.library )
		library_close ( hub.library );

	hub = pad_hub ( );

}

void os::pads_poll ( pad_hub& hub, int64_t now ) {

	hub.reports.clear ( );

	for ( pad_seat& seat : hub.seats )
		seat.before = seat.now;

	pads_devices_poll ( hub, now );

	if ( !hub.get_state )
		return;

	for ( int32_t slot = 0; slot < XINPUT_SLOTS; slot++ )
		pads_poll_xinput ( hub, slot, now );

	if ( hub.get_battery && now - hub.battery_read >= PAD_HUB_BATTERY_EVERY ) {

		hub.battery_read = now;

		for ( pad_seat& seat : hub.seats ) {

			xinput_battery battery;

			if ( seat.connected && seat.source < PAD_HUB_DEVICE_SOURCE && ( seat.info.features & PAD_FEATURE_BATTERY ) != 0 && hub.get_battery ( static_cast < uint32_t > ( seat.source ), XINPUT_GAMEPAD_BATTERY, &battery ) == 0 )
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
			pads_report ( hub, *seat, now );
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
		pads_report ( hub, *seat, now );

	}

	if ( fresh )
		seat->before = seat->now;

	if ( seat->rumbling && now >= seat->rumble_until && hub.set_state ) {

		xinput_motors still;

		hub.set_state ( static_cast < uint32_t > ( slot ), &still );
		seat->rumbling = false;

	}

}

void os::pads_report ( pad_hub& hub, pad_seat& seat, int64_t time ) {

	pad_report made;

	made.time = time;
	made.seat = static_cast < int32_t > ( &seat - hub.seats );
	made.connected = seat.connected;
	made.family = seat.info.family;
	made.state = seat.now;

	if ( ( seat.info.features & PAD_FEATURE_MOTION ) != 0 )
		pad_rest_correct ( seat.rest, time, made.state );

	hub.reports.push ( made );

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

	if ( seat < 0 || seat >= PAD_HUB_SEATS )
		return false;

	pad_seat& one = hub.seats [ seat ];

	if ( !one.connected || ( one.info.features & PAD_FEATURE_RUMBLE ) == 0 )
		return false;

	if ( one.source >= PAD_HUB_DEVICE_SOURCE ) {

		if ( !pads_devices_rumble ( hub, one, low, high, lasting ) )
			return false;

		one.rumbling = low > 0.0f || high > 0.0f;
		one.rumble_until = now + lasting;

		return true;

	}

	if ( !hub.set_state )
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

void os::pads_dress ( pad_hub& hub, int32_t seat, const pad_dress& dress ) {

	pad_seat& one = hub.seats [ seat ];

	if ( !one.connected || ( one.info.features & ( PAD_FEATURE_LIGHT | PAD_FEATURE_TRIGGER_EFFECTS | PAD_FEATURE_FORCE ) ) == 0 || dress == one.dress )
		return;

	one.dress = dress;
	pads_devices_dress ( hub, one );

}

void os::pads_let_go ( pad_hub& hub, int32_t seat ) {

	pad_dress dress = hub.seats [ seat ].dress;

	for ( float& one : dress.pulls )
		one = 0.0f;

	pads_dress ( hub, seat, dress );

}

bool os::pad_went_down ( const pad_seat& seat, pad_button which ) {

	return seat.connected && pad_held ( seat.now, which ) && !pad_held ( seat.before, which );

}

#if defined ( _WIN32 )

bool os::pads_devices_start ( pad_hub& hub ) {

	hub.devices = stock::create < pad_devices > ( stock::memory_tag::INPUT );

	return hub.devices != nullptr;

}

void os::pads_devices_stop ( pad_hub& hub ) {

	if ( !hub.devices )
		return;

	while ( !hub.devices->open.empty ( ) )
		win32_pad_close ( hub, hub.devices->open.count ( ) - 1 );

	win32_wheels_stop ( hub.devices->wheels );
	stock::destroy ( hub.devices );
	hub.devices = nullptr;

}

void os::pads_devices_poll ( pad_hub& hub, int64_t now ) {

	if ( !hub.devices )
		return;

	pad_devices& devices = *hub.devices;

	if ( !devices.searched_once || now - devices.searched >= PAD_HUB_SEARCH_EVERY )
		win32_pad_search ( hub, now );

	win32_wheels_pump ( devices.wheels );

	for ( int32_t i = devices.open.count ( ) - 1; i >= 0; i-- ) {

		pad_device& device = *devices.open [ i ];
		pad_seat& seat = *pads_seat_for ( hub, device.source );

		if ( seat.rumbling && now >= seat.rumble_until )
			seat.rumbling = !pads_devices_rumble ( hub, seat, 0.0f, 0.0f, 0 );

		win32_pad_send ( device );

		if ( win32_pad_read ( hub, i ) )
			continue;

		seat = pad_seat ( );
		pads_report ( hub, seat, clock_now ( ) );
		hub.changes++;
		win32_pad_close ( hub, i );

	}

}

bool os::pads_devices_rumble ( pad_hub& hub, pad_seat& seat, float low, float high, int64_t lasting ) {

	if ( !hub.devices )
		return false;

	for ( pad_device* device : hub.devices->open ) {

		if ( device->source != seat.source )
			continue;

		device->low = low;
		device->high = high;
		device->dirty = true;

		return true;

	}

	return false;

}

void os::pads_devices_dress ( pad_hub& hub, const pad_seat& seat ) {

	if ( !hub.devices )
		return;

	for ( pad_device* device : hub.devices->open ) {

		if ( device->source != seat.source )
			continue;

		if ( device->wheel.device ) {

			win32_wheel_tell ( device->wheel, seat.dress.pulls );

			continue;

		}

		device->dress = seat.dress;
		device->dirty = true;

	}

}

#elif defined ( __linux__ )

bool os::pads_devices_start ( pad_hub& hub ) {

	hub.devices = stock::create < pad_devices > ( stock::memory_tag::INPUT );

	if ( !hub.devices )
		return false;

	linux_pad_watch ( *hub.devices, stock::text ( LINUX_INPUT_FOLDER ) );

	return true;

}

void os::pads_devices_stop ( pad_hub& hub ) {

	if ( !hub.devices )
		return;

	while ( !hub.devices->open.empty ( ) )
		linux_pad_close ( hub, hub.devices->open.count ( ) - 1 );

	linux_pad_unwatch ( *hub.devices );
	stock::destroy ( hub.devices );
	hub.devices = nullptr;

}

void os::pads_devices_poll ( pad_hub& hub, int64_t now ) {

	if ( !hub.devices )
		return;

	pad_devices& devices = *hub.devices;

	if ( devices.notify >= 0 )
		linux_pad_notices ( devices );
	else if ( !devices.searched_once || now - devices.searched >= PAD_HUB_SEARCH_EVERY )
		devices.changed = true;

	if ( devices.changed )
		linux_pad_search ( hub, now );

	for ( int32_t i = hub.devices->open.count ( ) - 1; i >= 0; i-- )
		linux_pad_read ( hub, i );

	for ( pad_device* device : hub.devices->open ) {

		pad_seat* seat = pads_seat_for ( hub, device->source );

		if ( seat && seat->rumbling && now >= seat->rumble_until ) {

			linux_pad_rumble ( *device, 0.0f, 0.0f, 0 );
			seat->rumbling = false;

		}

	}

}

bool os::pads_devices_rumble ( pad_hub& hub, pad_seat& seat, float low, float high, int64_t lasting ) {

	if ( !hub.devices )
		return false;

	for ( pad_device* device : hub.devices->open )
		if ( device->source == seat.source )
			return linux_pad_rumble ( *device, low, high, lasting );

	return false;

}

void os::pads_devices_dress ( pad_hub& hub, const pad_seat& seat ) {

	if ( !hub.devices )
		return;

	for ( pad_device* device : hub.devices->open )
		if ( device->source == seat.source )
			linux_pad_pull ( *device, seat.dress.pulls );

}

#endif