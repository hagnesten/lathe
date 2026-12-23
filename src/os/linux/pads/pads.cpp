#include "os/linux/pads/pads.h"
#include "os/time/clock/clock.h"
#include "os/linux/files/files.h"
#include "os/files/folders/folders.h"
#include "stock/memory/allocator/allocator.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

#if defined ( __linux__ )

bool os::linux_pad_abilities ( int32_t file, evdev_abilities& out ) {

	char name [ LINUX_INPUT_NAME_ROOM ] = { };

	out = evdev_abilities ( );

	if ( linux_failed ( linux_call ( LINUX_CALL_IOCTL, file, LINUX_INPUT_GET_ID, &out.id ) ) )
		return false;

	if ( linux_failed ( linux_call ( LINUX_CALL_IOCTL, file, linux_input_ask ( LINUX_INPUT_GET_BITS, sizeof ( out.kinds ) ), out.kinds ) ) )
		return false;

	if ( linux_failed ( linux_call ( LINUX_CALL_IOCTL, file, linux_input_ask ( LINUX_INPUT_GET_BITS + EVDEV_KEY, sizeof ( out.keys ) ), out.keys ) ) )
		stock::bytes_zero ( out.keys, sizeof ( out.keys ) );

	if ( linux_failed ( linux_call ( LINUX_CALL_IOCTL, file, linux_input_ask ( LINUX_INPUT_GET_BITS + EVDEV_ABSOLUTE, sizeof ( out.axes ) ), out.axes ) ) )
		stock::bytes_zero ( out.axes, sizeof ( out.axes ) );

	if ( linux_failed ( linux_call ( LINUX_CALL_IOCTL, file, linux_input_ask ( LINUX_INPUT_GET_BITS + EVDEV_FORCE, sizeof ( out.forces ) ), out.forces ) ) )
		stock::bytes_zero ( out.forces, sizeof ( out.forces ) );

	if ( linux_failed ( linux_call ( LINUX_CALL_IOCTL, file, linux_input_ask ( LINUX_INPUT_GET_PROPERTIES, sizeof ( out.properties ) ), out.properties ) ) )
		stock::bytes_zero ( out.properties, sizeof ( out.properties ) );

	if ( !linux_failed ( linux_call ( LINUX_CALL_IOCTL, file, linux_input_ask ( LINUX_INPUT_GET_NAME, LINUX_INPUT_NAME_ROOM - 1 ), name ) ) )
		out.name = stock::text ( name );

	for ( int32_t code = 0; code < EVDEV_AXES; code++ )
		if ( evdev_has_axis ( out, code ) && linux_failed ( linux_call ( LINUX_CALL_IOCTL, file, LINUX_INPUT_GET_RANGE + static_cast < uint32_t > ( code ), &out.ranges [ code ] ) ) )
			out.ranges [ code ] = evdev_range ( );

	return true;

}

bool os::linux_pad_open ( pad_hub& hub, const stock::text& path ) {

	pad_seat* seat = pads_free_seat ( hub );

	if ( !seat )
		return false;

	int64_t opened = linux_call ( LINUX_CALL_OPENAT, LINUX_AT_HERE, path.get ( ), LINUX_O_RDWR | LINUX_O_NONBLOCK | LINUX_O_CLOEXEC, 0 );
	bool writable = !linux_failed ( opened );

	if ( !writable )
		opened = linux_call ( LINUX_CALL_OPENAT, LINUX_AT_HERE, path.get ( ), LINUX_O_RDONLY | LINUX_O_NONBLOCK | LINUX_O_CLOEXEC, 0 );

	if ( linux_failed ( opened ) )
		return false;

	pad_device* device = stock::create < pad_device > ( stock::memory_tag::INPUT );

	device->file = static_cast < int32_t > ( opened );
	device->writable = writable;
	device->path = path;

	if ( !linux_pad_abilities ( device->file, device->abilities ) || !evdev_is_pad ( device->abilities ) ) {

		linux_call ( LINUX_CALL_CLOSE, device->file );
		stock::destroy ( device );

		return false;

	}

	int32_t clock = LINUX_CLOCK_MONOTONIC;

	device->stamped = !linux_failed ( linux_call ( LINUX_CALL_IOCTL, device->file, LINUX_INPUT_SET_CLOCK, &clock ) );
	device->source = hub.devices->next_source++;
	*seat = pad_seat ( );
	seat->connected = true;
	seat->source = device->source;
	seat->info.id = hub.next_id++;
	evdev_describe ( device->abilities, seat->info, device->layout );
	seat->info.key = stock::writer ( ).add ( "evdev:" ).hex ( device->abilities.id.vendor, 4 ).letter ( ':' ).hex ( device->abilities.id.product, 4 ).letter ( ':' ).add ( stock::path_name ( path ) ).take ( );

	if ( !writable )
		seat->info.features &= ~( PAD_FEATURE_RUMBLE | PAD_FEATURE_FORCE );

	linux_pad_resync ( *device );
	seat->now = device->pending;
	seat->before = seat->now;
	pads_report ( hub, *seat, clock_now ( ) );
	hub.devices->open.push ( device );
	hub.changes++;

	return true;

}

void os::linux_pad_close ( pad_hub& hub, int32_t at ) {

	pad_device* device = hub.devices->open [ at ];

	if ( device->effect >= 0 && device->writable )
		linux_call ( LINUX_CALL_IOCTL, device->file, LINUX_INPUT_REMOVE_FORCE, static_cast < int64_t > ( device->effect ) );

	for ( int16_t pull : device->pulls )
		if ( pull >= 0 && device->writable )
			linux_call ( LINUX_CALL_IOCTL, device->file, LINUX_INPUT_REMOVE_FORCE, static_cast < int64_t > ( pull ) );

	linux_call ( LINUX_CALL_CLOSE, device->file );
	stock::destroy ( device );
	hub.devices->open.remove ( at );
	hub.devices->changed = true;

}

bool os::linux_pad_watch ( pad_devices& devices, const stock::text& folder ) {

	linux_pad_unwatch ( devices );
	devices.folder = folder;
	devices.changed = true;
	devices.refused.clear ( );

	int64_t notify = linux_call ( LINUX_CALL_INOTIFY_INIT1, LINUX_IN_NONBLOCK | LINUX_IN_CLOEXEC );

	if ( linux_failed ( notify ) )
		return false;

	uint32_t mask = LINUX_IN_CREATE | LINUX_IN_ATTRIB | LINUX_IN_DELETE | LINUX_IN_MOVED_FROM | LINUX_IN_MOVED_TO | LINUX_IN_ONLYDIR;

	if ( linux_failed ( linux_call ( LINUX_CALL_INOTIFY_ADD_WATCH, notify, folder.get ( ), mask ) ) ) {

		linux_call ( LINUX_CALL_CLOSE, notify );

		return false;

	}

	devices.notify = static_cast < int32_t > ( notify );

	return true;

}

void os::linux_pad_unwatch ( pad_devices& devices ) {

	if ( devices.notify >= 0 )
		linux_call ( LINUX_CALL_CLOSE, devices.notify );

	devices.notify = -1;

}

bool os::linux_pad_notices ( pad_devices& devices ) {

	uint8_t buffer [ LINUX_INPUT_NOTICE_ROOM ];

	while ( devices.notify >= 0 ) {

		int64_t got = linux_call ( LINUX_CALL_READ, devices.notify, buffer, sizeof ( buffer ) );

		if ( got == -LINUX_EINTR )
			continue;

		if ( got == -LINUX_EAGAIN )
			break;

		if ( got <= 0 ) {

			linux_pad_unwatch ( devices );
			devices.changed = true;

			break;

		}

		for ( int64_t at = 0; at + static_cast < int64_t > ( sizeof ( linux_notify ) ) <= got; ) {

			linux_notify record;

			stock::bytes_copy ( &record, buffer + at, sizeof ( record ) );

			int64_t next = at + static_cast < int64_t > ( sizeof ( linux_notify ) ) + record.length;
			const char* name = reinterpret_cast < const char* > ( buffer + at + sizeof ( linux_notify ) );
			int32_t size = 0;

			if ( next > got )
				break;

			while ( size < static_cast < int32_t > ( record.length ) && name [ size ] )
				size++;

			if ( ( record.mask & LINUX_IN_Q_OVERFLOW ) != 0 ) {

				devices.refused.clear ( );
				devices.changed = true;

			} else if ( ( record.mask & LINUX_IN_IGNORED ) != 0 ) {

				linux_pad_unwatch ( devices );
				devices.changed = true;

			} else if ( size > 5 && stock::bytes_equal ( name, "event", 5 ) ) {

				linux_pad_forget ( devices, stock::text ( name, size ) );
				devices.changed = true;

			}

			at = next;

		}

	}

	return devices.changed;

}

void os::linux_pad_forget ( pad_devices& devices, const stock::text& name ) {

	for ( int32_t i = devices.refused.count ( ) - 1; i >= 0; i-- )
		if ( devices.refused [ i ].name == name )
			devices.refused.remove ( i );

}

void os::linux_pad_search ( pad_hub& hub, int64_t now ) {

	pad_devices& devices = *hub.devices;
	stock::list < folder_entry > entries;
	stock::list < pad_refused > kept;
	const stock::text& folder = devices.folder;

	devices.searched = now;
	devices.searched_once = true;
	devices.changed = false;

	if ( !pads_free_seat ( hub ) || folder_list ( folder, entries ) != file_error::NONE )
		return;

	for ( const folder_entry& entry : entries ) {

		if ( entry.folder || !entry.name.starts ( "event" ) )
			continue;

		stock::text path = stock::path_join ( folder, entry.name );
		bool known = false;

		for ( const pad_device* device : devices.open )
			known = known || device->path == path;

		for ( const pad_refused& refused : devices.refused ) {

			if ( refused.name == entry.name && refused.modified == entry.modified ) {

				kept.push ( refused );
				known = true;

			}

		}

		if ( known || !pads_free_seat ( hub ) )
			continue;

		if ( linux_pad_open ( hub, path ) )
			continue;

		int64_t probe = linux_call ( LINUX_CALL_OPENAT, LINUX_AT_HERE, path.get ( ), LINUX_O_RDONLY | LINUX_O_NONBLOCK | LINUX_O_CLOEXEC, 0 );

		if ( linux_failed ( probe ) )
			continue;

		linux_call ( LINUX_CALL_CLOSE, probe );

		pad_refused made;

		made.name = entry.name;
		made.modified = entry.modified;
		kept.push ( made );

	}

	devices.refused = stock::move ( kept );

}

void os::linux_pad_read ( pad_hub& hub, int32_t at ) {

	pad_device& device = *hub.devices->open [ at ];
	pad_seat* seat = pads_seat_for ( hub, device.source );
	uint8_t bytes [ LINUX_INPUT_READ_EVENTS * EVDEV_EVENT_SIZE ];
	evdev_event events [ LINUX_INPUT_READ_EVENTS ];

	for ( ;; ) {

		int64_t got = linux_call ( LINUX_CALL_READ, device.file, bytes, sizeof ( bytes ) );

		if ( got == -LINUX_EINTR )
			continue;

		if ( got == -LINUX_EAGAIN )
			return;

		if ( got <= 0 ) {

			if ( seat ) {

				*seat = pad_seat ( );
				pads_report ( hub, *seat, clock_now ( ) );
				hub.changes++;

			}

			linux_pad_close ( hub, at );

			return;

		}

		int32_t count = evdev_unpack ( bytes, static_cast < int32_t > ( got ), events, LINUX_INPUT_READ_EVENTS );

		for ( int32_t i = 0; i < count; i++ ) {

			const evdev_event& event = events [ i ];

			if ( event.type == EVDEV_SYNC && event.code == EVDEV_SYNC_DROPPED ) {

				device.dropped = true;

				continue;

			}

			if ( event.type == EVDEV_SYNC && event.code == EVDEV_SYNC_REPORT ) {

				if ( device.dropped )
					linux_pad_resync ( device );

				if ( seat ) {

					float battery = seat->now.battery;
					bool charging = seat->now.charging;

					seat->now = device.pending;
					seat->now.battery = battery;
					seat->now.charging = charging;
					pads_report ( hub, *seat, device.stamped ? event.seconds * 1000000000ll + event.microseconds * 1000ll : clock_now ( ) );

				}

				continue;

			}

			if ( !device.dropped )
				evdev_apply ( device.layout, device.abilities, event, device.pending );

		}

		if ( got < static_cast < int64_t > ( sizeof ( bytes ) ) )
			return;

	}

}

void os::linux_pad_resync ( pad_device& device ) {

	uint8_t keys [ EVDEV_KEYS / 8 ] = { };
	bool read = !linux_failed ( linux_call ( LINUX_CALL_IOCTL, device.file, linux_input_ask ( LINUX_INPUT_GET_KEYS, sizeof ( keys ) ), keys ) );

	for ( int32_t code = 0; code < EVDEV_AXES; code++ ) {

		evdev_range range;

		if ( evdev_has_axis ( device.abilities, code ) && !linux_failed ( linux_call ( LINUX_CALL_IOCTL, device.file, LINUX_INPUT_GET_RANGE + static_cast < uint32_t > ( code ), &range ) ) )
			device.abilities.ranges [ code ].value = range.value;

	}

	evdev_resync ( device.layout, device.abilities, read ? keys : nullptr, device.pending );
	device.dropped = false;

}

bool os::linux_pad_rumble ( pad_device& device, float low, float high, int64_t lasting ) {

	if ( !device.writable || !device.layout.rumble )
		return false;

	if ( low <= 0.0f && high <= 0.0f )
		return device.effect < 0 || linux_pad_play ( device, device.effect, false );

	evdev_rumble_effect effect = evdev_rumble ( low, high, lasting, device.effect );

	if ( linux_failed ( linux_call ( LINUX_CALL_IOCTL, device.file, LINUX_INPUT_SET_FORCE, &effect ) ) )
		return false;

	device.effect = effect.id;

	return linux_pad_play ( device, device.effect, true );

}

bool os::linux_pad_play ( const pad_device& device, int16_t effect, bool on ) {

	evdev_event play;

	play.type = EVDEV_FORCE;
	play.code = static_cast < uint16_t > ( effect );
	play.value = on ? 1 : 0;

	return linux_write_all ( device.file, &play, sizeof ( play ) ) == static_cast < int64_t > ( sizeof ( play ) );

}

void os::linux_pad_pull ( pad_device& device, const float ( &wanted ) [ PAD_PULLS ] ) {

	for ( int32_t i = 0; i < PAD_PULLS; i++ ) {

		if ( !device.writable || !device.layout.pulls [ i ] || wanted [ i ] == device.told [ i ] )
			continue;

		if ( wanted [ i ] != 0.0f ) {

			evdev_pull_effect effect = evdev_pull ( static_cast < pad_pull > ( i ), wanted [ i ], device.pulls [ i ] );

			if ( linux_failed ( linux_call ( LINUX_CALL_IOCTL, device.file, LINUX_INPUT_SET_FORCE, &effect ) ) )
				continue;

			device.pulls [ i ] = effect.id;

		}

		if ( ( wanted [ i ] != 0.0f ) == ( device.told [ i ] != 0.0f ) || linux_pad_play ( device, device.pulls [ i ], wanted [ i ] != 0.0f ) )
			device.told [ i ] = wanted [ i ];

	}

}
#endif