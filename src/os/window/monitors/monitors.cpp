#include "os/window/monitors/monitors.h"
#include "os/windows/window/window.h"
#include "os/linux/window/window.h"
#include "os/linux/wayland_scale/wayland_scale.h"
#include "os/linux/wayland_outputs/wayland_outputs.h"
#include "os/linux/x11_randr/x11_randr.h"
#include "os/window/window_events/window_events.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/memory/allocator/allocator.h"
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

	linux_monitors ( out );

}

bool os::monitor_find ( uint64_t id, monitor& out ) {

	stock::list < monitor > all;

	out = monitor ( );

	if ( id == 0 )
		return false;

	linux_monitors ( all );

	for ( const monitor& one : all ) {

		if ( one.id == id ) {

			out = one;

			return true;

		}

	}

	return false;

}

os::monitor os::monitor_primary ( ) {

	stock::list < monitor > all;

	linux_monitors ( all );

	return all.empty ( ) ? monitor ( ) : all [ 0 ];

}

bool os::monitor_read ( void* handle, monitor& out ) {

	out = monitor_primary ( );

	return out.width > 0 && out.height > 0;

}

float os::monitor_refresh ( const wchar_t* device ) {

	return 0.0f;

}

void os::linux_monitors ( stock::list < monitor >& out ) {

	stock::text why;

	out.clear ( );

	if ( linux_windows_now.wayland ) {

		wayland_monitors ( *linux_windows_now.wayland, out );

		return;

	}

	if ( linux_windows_now.link ) {

		if ( !linux_windows_now.monitors )
			linux_windows_now.monitors = stock::construct < stock::list < monitor > > ( stock::allocate ( sizeof ( stock::list < monitor > ), stock::memory_tag::WINDOW ) );

		if ( !linux_windows_now.monitors_known ) {

			x11_monitors ( *linux_windows_now.link, static_cast < int32_t > ( linux_windows_now.dpi ), *linux_windows_now.monitors );
			linux_windows_now.monitors_known = true;

		}

		out = *linux_windows_now.monitors;

		return;

	}

	if ( wayland_available ( ) ) {

		wayland_link wayland;
		bool fine = wayland_connect ( wayland, why );

		if ( fine )
			wayland_monitors ( wayland, out );

		wayland_disconnect ( wayland );

		if ( fine )
			return;

	}

	x11_link own;

	if ( !x11_available ( ) || !x11_connect ( own, why ) )
		return;

	x11_monitors ( own, x11_dpi ( own ), out );
	x11_disconnect ( own );

}

void os::linux_monitors_settle ( ) {

	wayland_link* wayland = linux_windows_now.wayland;
	bool changed = linux_windows_now.monitors_changed || ( wayland && wayland->monitors_changed );

	if ( !changed || !windows_now.system )
		return;

	linux_windows_now.monitors_changed = false;
	linux_windows_now.monitors_known = false;

	if ( wayland )
		wayland->monitors_changed = false;

	for ( window* each : windows_now.system->open ) {

		event_push ( event_make ( each, event_kind::MONITORS_CHANGED ) );
		linux_window_monitor ( each );

	}

}

void os::linux_window_monitor ( window* on ) {

	stock::list < monitor > all;

	if ( !on || on->minimized )
		return;

	if ( linux_windows_now.wayland ) {

		wayland_view* view = static_cast < wayland_view* > ( on->presenter );

		if ( view )
			wayland_view_monitor ( *linux_windows_now.wayland, *view );

		return;

	}

	linux_monitors ( all );

	if ( all.empty ( ) )
		return;

	const monitor& found = all [ monitors_nearest ( all, on->x, on->y, on->width, on->height ) ];
	uint32_t dpi = static_cast < uint32_t > ( found.scale * 96.0f + 0.5f );

	if ( found.id == on->monitor_id )
		return;

	on->monitor_id = found.id;
	window_note_dpi ( on, dpi );

	if ( !on->ready )
		return;

	event made = event_make ( on, event_kind::MONITOR_CHANGED );

	made.code = on->dpi;
	made.scale = on->scale;
	event_push ( made );

}

#endif

void os::monitor_name ( monitor& into, const char* name, int32_t size ) {

	int32_t kept = size < 31 ? size : 31;

	stock::bytes_zero ( into.name, sizeof ( into.name ) );

	if ( name && kept > 0 )
		stock::bytes_copy ( into.name, name, kept );

}

void os::monitors_order ( stock::list < monitor >& out ) {

	int32_t primary = -1;

	for ( int32_t i = 0; i < out.count ( ); i++ ) {

		if ( out [ i ].primary && primary < 0 )
			primary = i;
		else
			out [ i ].primary = false;

	}

	if ( out.empty ( ) )
		return;

	if ( primary < 0 ) {

		primary = 0;
		out [ 0 ].primary = true;

	}

	monitor first = out [ primary ];

	for ( int32_t i = primary; i > 0; i-- )
		out [ i ] = out [ i - 1 ];

	out [ 0 ] = first;

}

int64_t os::monitors_overlap ( const monitor& one, int32_t x, int32_t y, int32_t width, int32_t height ) {

	int64_t left = stock::max < int64_t > ( one.x, x );
	int64_t top = stock::max < int64_t > ( one.y, y );
	int64_t right = stock::min < int64_t > ( static_cast < int64_t > ( one.x ) + one.width, static_cast < int64_t > ( x ) + width );
	int64_t bottom = stock::min < int64_t > ( static_cast < int64_t > ( one.y ) + one.height, static_cast < int64_t > ( y ) + height );

	return right > left && bottom > top ? ( right - left ) * ( bottom - top ) : 0;

}

int32_t os::monitors_nearest ( const stock::list < monitor >& all, int32_t x, int32_t y, int32_t width, int32_t height ) {

	int32_t best = 0;
	int64_t most = 0;
	int64_t closest = -1;

	for ( int32_t i = 0; i < all.count ( ); i++ ) {

		int64_t shared = monitors_overlap ( all [ i ], x, y, stock::max ( width, 1 ), stock::max ( height, 1 ) );

		if ( shared > most ) {

			most = shared;
			best = i;

		}

	}

	if ( most > 0 )
		return best;

	for ( int32_t i = 0; i < all.count ( ); i++ ) {

		const monitor& one = all [ i ];
		int64_t middle_x = static_cast < int64_t > ( x ) + width / 2;
		int64_t middle_y = static_cast < int64_t > ( y ) + height / 2;
		int64_t away_x = middle_x < one.x ? one.x - middle_x : middle_x >= static_cast < int64_t > ( one.x ) + one.width ? middle_x - one.x - one.width + 1 : 0;
		int64_t away_y = middle_y < one.y ? one.y - middle_y : middle_y >= static_cast < int64_t > ( one.y ) + one.height ? middle_y - one.y - one.height + 1 : 0;
		int64_t distance = away_x * away_x + away_y * away_y;

		if ( closest < 0 || distance < closest ) {

			closest = distance;
			best = i;

		}

	}

	return best;

}

void os::monitors_clip_work ( monitor& into, const int32_t* area ) {

	int64_t left = stock::max < int64_t > ( into.x, area [ 0 ] );
	int64_t top = stock::max < int64_t > ( into.y, area [ 1 ] );
	int64_t right = stock::min < int64_t > ( static_cast < int64_t > ( into.x ) + into.width, static_cast < int64_t > ( area [ 0 ] ) + area [ 2 ] );
	int64_t bottom = stock::min < int64_t > ( static_cast < int64_t > ( into.y ) + into.height, static_cast < int64_t > ( area [ 1 ] ) + area [ 3 ] );

	if ( right <= left || bottom <= top )
		return;

	into.work_x = static_cast < int32_t > ( left );
	into.work_y = static_cast < int32_t > ( top );
	into.work_width = static_cast < int32_t > ( right - left );
	into.work_height = static_cast < int32_t > ( bottom - top );

}