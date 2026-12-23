#include "os/windows/pads/pads.h"
#include "os/devices/pads/generic/generic.h"
#include "os/time/clock/clock.h"
#include "stock/math/scalar/scalar.h"
#include "stock/memory/allocator/allocator.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/utf/utf.h"
#include "stock/strings/writer/writer.h"

#if defined ( _WIN32 )

void os::win32_pad_paths ( stock::list < stock::text >& out ) {

	uint32_t kind [ 4 ] = { };
	uint32_t letters = 0;
	stock::list < wchar_t > names;

	HidD_GetHidGuid ( kind );

	if ( CM_Get_Device_Interface_List_SizeW ( &letters, kind, nullptr, 0 ) != 0 || letters == 0 || letters > WIN32_PAD_PATHS_MOST )
		return;

	names.fill ( static_cast < int32_t > ( letters ), 0 );

	if ( CM_Get_Device_Interface_ListW ( kind, nullptr, names.data ( ), letters, 0 ) != 0 )
		return;

	for ( int32_t at = 0; at < names.count ( ); ) {

		int32_t size = 0;

		for ( ; at + size < names.count ( ) && names [ at + size ] != 0; size++ )
			if ( names [ at + size ] >= L'A' && names [ at + size ] <= L'Z' )
				names [ at + size ] += L'a' - L'A';

		if ( size == 0 )
			return;

		out.push ( stock::narrow ( names.data ( ) + at, size ) );
		at += size + 1;

	}

}

bool os::win32_pad_skipped ( const stock::text& path ) {

	return path.find ( "&ig_" ) >= 0;

}

void os::win32_pad_search ( pad_hub& hub, int64_t now ) {

	pad_devices& devices = *hub.devices;
	stock::list < stock::text > paths;
	stock::list < stock::text > kept;

	devices.searched = now;
	devices.searched_once = true;
	win32_pad_paths ( paths );

	for ( const stock::text& path : paths ) {

		bool open = false;
		bool refused = false;

		for ( const pad_device* one : devices.open )
			open = open || one->path == path;

		for ( const stock::text& one : devices.refused )
			refused = refused || one == path;

		if ( open || ( !refused && !pads_free_seat ( hub ) ) )
			continue;

		if ( refused || win32_pad_skipped ( path ) || !win32_pad_open ( hub, path ) )
			kept.push ( path );

	}

	devices.refused = stock::move ( kept );

}

bool os::win32_pad_open ( pad_hub& hub, const stock::text& path ) {

	stock::list < wchar_t > wide;
	pad_device* device = stock::create < pad_device > ( stock::memory_tag::INPUT );
	uint32_t shared = WIN32_SHARE_READ | WIN32_SHARE_WRITE;

	stock::widen ( path.get ( ), path.size ( ), wide );
	device->path = path;
	device->file = CreateFileW ( wide.data ( ), 0, shared, nullptr, WIN32_OPEN_EXISTING, 0, nullptr );

	bool fits = win32_pad_look ( *device );

	if ( device->file != WIN32_HANDLE_NONE )
		CloseHandle ( device->file );

	device->file = WIN32_HANDLE_NONE;

	if ( fits )
		device->file = CreateFileW ( wide.data ( ), WIN32_GENERIC_READ | WIN32_GENERIC_WRITE, shared, nullptr, WIN32_OPEN_EXISTING, WIN32_FLAG_OVERLAPPED, nullptr );

	if ( device->file == WIN32_HANDLE_NONE ) {

		win32_pad_drop ( device );

		return false;

	}

	wchar_t name [ WIN32_HID_NAME_ROOM ] = { };
	int32_t letters = 0;
	pad_seat& seat = *pads_free_seat ( hub );

	device->read.event = CreateEventW ( nullptr, 1, 0, nullptr );
	device->write.event = CreateEventW ( nullptr, 1, 0, nullptr );
	device->source = hub.devices->next_source++;
	HidD_SetNumInputBuffers ( device->file, WIN32_HID_WAITING );
	HidD_GetProductString ( device->file, name, sizeof ( name ) - sizeof ( wchar_t ) );

	while ( name [ letters ] != 0 )
		letters++;

	seat = pad_seat ( );
	seat.connected = true;
	seat.source = device->source;
	seat.info.id = hub.next_id++;
	hid_pad_describe ( device->pad, stock::narrow ( name, letters ), seat.info );
	seat.info.key = stock::writer ( ).add ( "hid:" ).hex ( device->pad.vendor, 4 ).letter ( ':' ).hex ( device->pad.product, 4 ).take ( );
	win32_pad_force ( hub, *device, seat.info );
	win32_pad_wake ( *device );
	pads_report ( hub, seat, clock_now ( ) );
	hub.devices->open.push ( device );
	hub.changes++;

	return true;

}

void os::win32_pad_force ( pad_hub& hub, pad_device& device, pad_info& info ) {

	if ( info.kind != pad_kind::WHEEL && info.kind != pad_kind::FLIGHT_STICK )
		return;

	win32_wheels_start ( hub.devices->wheels );

	if ( win32_wheel_open ( hub.devices->wheels, device.pad.vendor, device.pad.product, device.wheel ) )
		info.features |= PAD_FEATURE_FORCE;

}

bool os::win32_pad_look ( pad_device& device ) {

	win32_hid_facts facts = { sizeof ( win32_hid_facts ), 0, 0, 0 };
	win32_hid_totals totals = { };

	if ( device.file == WIN32_HANDLE_NONE || !HidD_GetAttributes ( device.file, &facts ) || !HidD_GetPreparsedData ( device.file, &device.parsed ) )
		return false;

	if ( HidP_GetCaps ( device.parsed, &totals ) != WIN32_HID_FINE )
		return false;

	device.pad.vendor = facts.vendor;
	device.pad.product = facts.product;
	device.pad.application = HID_USAGE( totals.page, totals.usage );
	device.pad.link = device.path.find ( "{00001124-" ) >= 0 || device.path.find ( "{00001812-" ) >= 0 ? pad_link::WIRELESS : pad_link::WIRED;
	device.output_bytes = totals.output_bytes;
	device.feature_bytes = totals.feature_bytes;
	device.arriving.fill ( totals.input_bytes, 0 );

	return generic_is_pad ( device.pad.application ) && totals.input_bytes > 1 && totals.input_bytes <= WIN32_HID_REPORT_MOST && totals.output_bytes <= WIN32_HID_REPORT_MOST && win32_pad_controls ( device, totals );

}

bool os::win32_pad_controls ( pad_device& device, const win32_hid_totals& totals ) {

	stock::list < win32_hid_button > buttons;
	stock::list < win32_hid_value > values;
	uint16_t button_count = totals.input_buttons;
	uint16_t value_count = totals.input_values;

	if ( totals.input_data == 0 || totals.input_data > HID_PAD_CONTROLS_MOST )
		return false;

	device.pad.controls.fill ( totals.input_data, hid_control ( ) );
	device.data.fill ( totals.input_data, hid_datum ( ) );
	buttons.fill ( button_count, win32_hid_button ( ) );
	values.fill ( value_count, win32_hid_value ( ) );

	if ( button_count > 0 && HidP_GetButtonCaps ( WIN32_HID_INPUT, buttons.data ( ), &button_count, device.parsed ) != WIN32_HID_FINE )
		return false;

	if ( value_count > 0 && HidP_GetValueCaps ( WIN32_HID_INPUT, values.data ( ), &value_count, device.parsed ) != WIN32_HID_FINE )
		return false;

	for ( int32_t i = 0; i < button_count && i < buttons.count ( ); i++ ) {

		const win32_hid_button& one = buttons [ i ];

		win32_pad_control ( device, one.span, one.ranged != 0, { HID_USAGE( one.page, 0 ), 0, 1, 1, one.report, true } );

	}

	for ( int32_t i = 0; i < value_count && i < values.count ( ); i++ ) {

		const win32_hid_value& one = values [ i ];
		int32_t most = one.logical_least >= 0 && one.logical_most < one.logical_least && one.bits < 32 ? static_cast < int32_t > ( ( 1u << one.bits ) - 1u ) : one.logical_most;

		win32_pad_control ( device, one.span, one.ranged != 0, { HID_USAGE( one.page, 0 ), one.logical_least, most, one.bits, one.report, false } );

	}

	return true;

}

void os::win32_pad_control ( pad_device& device, const win32_hid_span& span, bool ranged, const hid_control& like ) {

	int32_t count = ranged ? span.data_last - span.data_first + 1 : 1;

	for ( int32_t i = 0; i < count; i++ ) {

		int32_t at = span.data_first + i;

		if ( at >= device.pad.controls.count ( ) )
			return;

		device.pad.controls [ at ] = like;
		device.pad.controls [ at ].usage |= static_cast < uint32_t > ( span.usage_first + i ) & 0xFFFFu;

	}

}

void os::win32_pad_wake ( pad_device& device ) {

	if ( device.pad.family == pad_family::DUALSHOCK || device.pad.family == pad_family::DUALSENSE ) {

		stock::list < uint8_t > facts;

		facts.fill ( stock::max ( device.feature_bytes, 1 ), 0 );
		facts [ 0 ] = device.pad.family == pad_family::DUALSHOCK ? WIN32_PAD_DUALSHOCK_WAKE : WIN32_PAD_DUALSENSE_WAKE;
		HidD_GetFeature ( device.file, facts.data ( ), static_cast < uint32_t > ( facts.count ( ) ) );

		return;

	}

	if ( device.pad.family == pad_family::GENERIC )
		return;

	const uint8_t wired [ 4 ] = { 2, 3, 2, 4 };
	const uint8_t asked [ 2 ] = { SWITCH_ASK_MOTION, SWITCH_ASK_MODE };
	const uint8_t given [ 2 ] = { 1, SWITCH_FULL_REPORT };

	for ( int32_t i = 0; i < 4 && device.pad.link == pad_link::WIRED; i++ ) {

		stock::list < uint8_t > report;

		report.push ( SWITCH_WIRE_REPORT );
		report.push ( wired [ i ] );
		device.asks.push ( stock::move ( report ) );

	}

	for ( int32_t i = 0; i < 2; i++ ) {

		uint8_t made [ SWITCH_ASK_SIZE ];
		stock::list < uint8_t > report;

		switch_ask ( static_cast < uint8_t > ( i ), asked [ i ], given [ i ], made );
		report.add ( made, SWITCH_ASK_SIZE );
		device.asks.push ( stock::move ( report ) );

	}

}

void os::win32_pad_drop ( pad_device* device ) {

	uint32_t moved = 0;

	win32_wheel_close ( device->wheel );

	if ( device->reading || device->writing )
		CancelIoEx ( device->file, nullptr );

	if ( device->reading )
		GetOverlappedResult ( device->file, &device->read, &moved, 1 );

	if ( device->writing )
		GetOverlappedResult ( device->file, &device->write, &moved, 1 );

	if ( device->read.event )
		CloseHandle ( device->read.event );

	if ( device->write.event )
		CloseHandle ( device->write.event );

	if ( device->parsed )
		HidD_FreePreparsedData ( device->parsed );

	if ( device->file != WIN32_HANDLE_NONE )
		CloseHandle ( device->file );

	stock::destroy ( device );

}

void os::win32_pad_rest ( pad_device& device ) {

	bool waited = !device.writing || WaitForSingleObject ( device.write.event, WIN32_PAD_REST_WAIT ) == WIN32_WAIT_TAKEN;

	if ( !device.told || !waited )
		return;

	device.asks.clear ( );
	device.low = 0.0f;
	device.high = 0.0f;
	device.dress.left = pad_trigger ( );
	device.dress.right = pad_trigger ( );
	device.dirty = true;
	win32_pad_send ( device );

	if ( device.writing )
		WaitForSingleObject ( device.write.event, WIN32_PAD_REST_WAIT );

}

void os::win32_pad_close ( pad_hub& hub, int32_t at ) {

	win32_pad_rest ( *hub.devices->open [ at ] );
	win32_pad_drop ( hub.devices->open [ at ] );
	hub.devices->open.remove ( at );

}

bool os::win32_pad_read ( pad_hub& hub, int32_t at ) {

	pad_device& device = *hub.devices->open [ at ];
	pad_seat& seat = *pads_seat_for ( hub, device.source );

	for ( int32_t i = 0; i < WIN32_HID_READS_MOST; i++ ) {

		uint32_t size = 0;

		if ( !device.reading ) {

			device.reading = ReadFile ( device.file, device.arriving.data ( ), static_cast < uint32_t > ( device.arriving.count ( ) ), nullptr, &device.read ) != 0 || GetLastError ( ) == WIN32_ERROR_IO_PENDING;

			if ( !device.reading )
				return false;

		}

		if ( !GetOverlappedResult ( device.file, &device.read, &size, 0 ) ) {

			if ( GetLastError ( ) == WIN32_ERROR_IO_INCOMPLETE )
				return true;

			device.reading = false;

			return false;

		}

		device.reading = false;

		if ( win32_pad_heard ( device, static_cast < int32_t > ( size ), seat.now ) )
			pads_report ( hub, seat, clock_now ( ) );

	}

	return true;

}

bool os::win32_pad_heard ( pad_device& device, int32_t size, pad_state& state ) {

	const uint8_t* report = device.arriving.data ( );

	if ( size < 1 )
		return false;

	if ( device.pad.family != pad_family::GENERIC && report [ 0 ] != SWITCH_SIMPLE_REPORT )
		return hid_pad_read ( device.pad, report, size, state );

	uint32_t count = static_cast < uint32_t > ( device.data.count ( ) );

	if ( HidP_GetData ( WIN32_HID_INPUT, device.data.data ( ), &count, device.parsed, device.arriving.data ( ), static_cast < uint32_t > ( size ) ) != WIN32_HID_FINE )
		return false;

	return hid_pad_take ( device.pad, report [ 0 ], device.data.data ( ), stock::min ( static_cast < int32_t > ( count ), device.data.count ( ) ), state );

}

void os::win32_pad_send ( pad_device& device ) {

	uint32_t size = 0;

	if ( device.writing && !GetOverlappedResult ( device.file, &device.write, &size, 0 ) && GetLastError ( ) == WIN32_ERROR_IO_INCOMPLETE )
		return;

	device.writing = false;

	if ( !device.asks.empty ( ) ) {

		device.leaving = stock::move ( device.asks [ 0 ] );
		device.asks.remove ( 0 );

	} else if ( device.dirty ) {

		uint8_t made [ HID_PAD_OUTPUT ];

		device.leaving.clear ( );
		device.leaving.add ( made, hid_pad_tell ( device.pad, device.low, device.high, device.dress, made ) );
		device.dirty = false;
		device.told = true;

	} else {

		return;

	}

	while ( device.leaving.count ( ) < device.output_bytes )
		device.leaving.push ( 0 );

	device.writing = WriteFile ( device.file, device.leaving.data ( ), static_cast < uint32_t > ( device.leaving.count ( ) ), nullptr, &device.write ) != 0 || GetLastError ( ) == WIN32_ERROR_IO_PENDING;

}

#endif