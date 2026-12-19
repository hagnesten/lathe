#include "os/window/monitors/monitors.h"
#include "os/windows/window/window.h"
#include "os/linux/window/window.h"
#include "os/linux/wayland_scale/wayland_scale.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/essentials/basics/basics.h"

constinit os::monitor_state os::monitors_now;

#if defined ( _WIN32 )

void os::monitors_begin ( ) {

	if ( monitors_now.aware )
		return;

	monitors_now.aware = true;

	if ( !SetProcessDpiAwarenessContext ( WIN32_DPI_PER_MONITOR_V2 ) )
		SetProcessDpiAwareness ( WIN32_DPI_PROCESS_PER_MONITOR );

}

void os::monitors_list ( stock::list < monitor >& out ) {

	monitors_begin ( );
	out.clear ( );
	EnumDisplayMonitors ( nullptr, nullptr, monitors_visit, reinterpret_cast < intptr_t > ( &out ) );

	for ( int32_t i = 1; i < out.count ( ); i++ ) {

		if ( out [ i ].primary ) {

			stock::swap ( out [ 0 ], out [ i ] );

			break;

		}

	}

}

bool os::monitor_find ( uint64_t id, monitor& out ) {

	monitors_begin ( );

	return monitor_read ( reinterpret_cast < void* > ( static_cast < uintptr_t > ( id ) ), out );

}

os::monitor os::monitor_primary ( ) {

	monitor found;
	win32_point origin = { 0, 0 };

	monitors_begin ( );
	monitor_read ( MonitorFromPoint ( origin, WIN32_MONITOR_PRIMARY ), found );

	return found;

}

bool os::monitor_read ( void* handle, monitor& out ) {

	win32_monitor_info info = { };
	uint32_t dpi_x = 96;
	uint32_t dpi_y = 96;

	info.size = sizeof ( win32_monitor_info );

	if ( !handle || !GetMonitorInfoW ( handle, &info ) )
		return false;

	out = monitor ( );
	out.id = reinterpret_cast < uintptr_t > ( handle );
	out.x = info.area.left;
	out.y = info.area.top;
	out.width = info.area.right - info.area.left;
	out.height = info.area.bottom - info.area.top;
	out.work_x = info.work.left;
	out.work_y = info.work.top;
	out.work_width = info.work.right - info.work.left;
	out.work_height = info.work.bottom - info.work.top;
	out.primary = ( info.flags & WIN32_MONITOR_INFO_PRIMARY ) != 0;

	if ( GetDpiForMonitor ( handle, WIN32_DPI_EFFECTIVE, &dpi_x, &dpi_y ) == 0 && dpi_x > 0 )
		out.scale = static_cast < float > ( dpi_x ) / 96.0f;

	out.refresh = monitor_refresh ( info.device );

	for ( int32_t i = 0; i < 31 && info.device [ i ]; i++ )
		out.name [ i ] = info.device [ i ] < 128 ? static_cast < char > ( info.device [ i ] ) : '?';

	return true;

}

float os::monitor_refresh ( const wchar_t* device ) {

	uint32_t path_count = 0;
	uint32_t mode_count = 0;

	if ( GetDisplayConfigBufferSizes ( WIN32_QDC_ONLY_ACTIVE_PATHS, &path_count, &mode_count ) == 0 && path_count > 0 && mode_count > 0 ) {

		stock::list < win32_display_path > paths;
		stock::list < win32_display_mode > modes;

		paths.resize ( static_cast < int32_t > ( path_count ) );
		modes.resize ( static_cast < int32_t > ( mode_count ) );

		if ( QueryDisplayConfig ( WIN32_QDC_ONLY_ACTIVE_PATHS, &path_count, paths.data ( ), &mode_count, modes.data ( ), nullptr ) == 0 ) {

			for ( int32_t i = 0; i < static_cast < int32_t > ( path_count ) && i < paths.count ( ); i++ ) {

				win32_display_source source = { };
				int32_t same = 0;

				source.type = WIN32_DISPLAY_SOURCE_NAME;
				source.size = sizeof ( win32_display_source );
				source.adapter_low = paths [ i ].source_adapter_low;
				source.adapter_high = paths [ i ].source_adapter_high;
				source.id = paths [ i ].source_id;

				if ( DisplayConfigGetDeviceInfo ( &source ) != 0 )
					continue;

				while ( same < 31 && source.device [ same ] && source.device [ same ] == device [ same ] )
					same++;

				if ( source.device [ same ] != device [ same ] )
					continue;

				if ( paths [ i ].refresh_numerator > 0 && paths [ i ].refresh_denominator > 0 )
					return static_cast < float > ( static_cast < double > ( paths [ i ].refresh_numerator ) / static_cast < double > ( paths [ i ].refresh_denominator ) );

			}

		}

	}

	win32_device_mode mode = { };

	mode.size = sizeof ( win32_device_mode );

	if ( EnumDisplaySettingsW ( device, WIN32_ENUM_CURRENT_SETTINGS, &mode ) && mode.frequency > 1 )
		return static_cast < float > ( mode.frequency );

	return 0.0f;

}

int32_t __stdcall os::monitors_visit ( void* handle, void* context, void* area, intptr_t given ) {

	stock::list < monitor >* out = reinterpret_cast < stock::list < monitor >* > ( given );
	monitor found;

	if ( monitor_read ( handle, found ) )
		out->push ( found );

	return 1;

}

#elif defined ( __linux__ )

void os::monitors_begin ( ) {

	monitors_now.aware = true;

}

void os::monitors_list ( stock::list < monitor >& out ) {

	monitor found;

	out.clear ( );

	if ( monitor_read ( nullptr, found ) )
		out.push ( found );

}

bool os::monitor_find ( uint64_t id, monitor& out ) {

	out = monitor ( );

	return id == LINUX_MONITOR_ID && monitor_read ( nullptr, out );

}

os::monitor os::monitor_primary ( ) {

	monitor found;

	monitor_read ( nullptr, found );

	return found;

}

bool os::monitor_read ( void* handle, monitor& out ) {

	x11_link* link = linux_windows_now.link;
	x11_link own;
	stock::text why;
	int32_t dpi = static_cast < int32_t > ( linux_windows_now.dpi );

	out = monitor ( );

	if ( linux_windows_now.wayland ) {

		wayland_monitor ( *linux_windows_now.wayland, out );

		return true;

	}

	if ( !link && wayland_available ( ) ) {

		wayland_link wayland;
		bool fine = wayland_connect ( wayland, why );

		if ( fine )
			wayland_monitor ( wayland, out );

		wayland_disconnect ( wayland );

		if ( fine )
			return true;

	}

	if ( !link ) {

		if ( !x11_available ( ) || !x11_connect ( own, why ) )
			return false;

		dpi = x11_dpi ( own );
		link = &own;

	}

	out.id = LINUX_MONITOR_ID;
	out.width = link->screen.width;
	out.height = link->screen.height;
	out.work_width = out.width;
	out.work_height = out.height;
	out.scale = static_cast < float > ( dpi ) / 96.0f;
	out.primary = true;
	stock::bytes_copy ( out.name, "X screen", 9 );

	if ( link == &own )
		x11_disconnect ( own );

	return out.width > 0 && out.height > 0;

}

float os::monitor_refresh ( const wchar_t* device ) {

	return 0.0f;

}

#endif