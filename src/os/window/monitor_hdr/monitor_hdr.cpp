#include "os/window/monitor_hdr/monitor_hdr.h"
#include "os/windows/window/window.h"
#include "os/windows/dxgi/dxgi.h"
#include "os/process/library/library.h"
#include "stock/containers/list/list.h"

const char* os::monitor_space_name ( monitor_space space ) {

	const char* names [ 4 ] = { "standard", "hdr10", "linear", "other" };
	int32_t at = static_cast < int32_t > ( space );

	return at >= 0 && at < 4 ? names [ at ] : "other";

}

#if defined ( _WIN32 )

bool os::monitor_hdr_read ( uint64_t id, monitor_hdr& out, stock::text& why ) {

	win32_monitor_info info = { };
	void* handle = reinterpret_cast < void* > ( static_cast < uintptr_t > ( id ) );

	out = monitor_hdr ( );
	info.size = sizeof ( win32_monitor_info );

	if ( !handle || !GetMonitorInfoW ( handle, &info ) ) {

		why = stock::text ( "there is no such monitor" );

		return false;

	}

	bool config = monitor_hdr_config ( info.device, out );
	bool measured = monitor_hdr_measure ( handle, out );

	if ( !config && !measured ) {

		why = stock::text ( "neither the display configuration nor DXGI describes this monitor" );

		return false;

	}

	if ( !config )
		out.enabled = out.space == monitor_space::HDR10;

	return true;

}

bool os::monitor_hdr_config ( const wchar_t* device, monitor_hdr& out ) {

	uint32_t path_count = 0;
	uint32_t mode_count = 0;

	if ( GetDisplayConfigBufferSizes ( WIN32_QDC_ONLY_ACTIVE_PATHS, &path_count, &mode_count ) != 0 || path_count == 0 || mode_count == 0 )
		return false;

	stock::list < win32_display_path > paths;
	stock::list < win32_display_mode > modes;

	paths.resize ( static_cast < int32_t > ( path_count ) );
	modes.resize ( static_cast < int32_t > ( mode_count ) );

	if ( QueryDisplayConfig ( WIN32_QDC_ONLY_ACTIVE_PATHS, &path_count, paths.data ( ), &mode_count, modes.data ( ), nullptr ) != 0 )
		return false;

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

		win32_display_advanced_color color = { };
		win32_display_white_level level = { };

		color.type = WIN32_DISPLAY_TARGET_ADVANCED_COLOR;
		color.size = sizeof ( win32_display_advanced_color );
		color.adapter_low = paths [ i ].target_adapter_low;
		color.adapter_high = paths [ i ].target_adapter_high;
		color.id = paths [ i ].target_id;
		level.type = WIN32_DISPLAY_TARGET_WHITE_LEVEL;
		level.size = sizeof ( win32_display_white_level );
		level.adapter_low = paths [ i ].target_adapter_low;
		level.adapter_high = paths [ i ].target_adapter_high;
		level.id = paths [ i ].target_id;

		if ( DisplayConfigGetDeviceInfo ( &color ) != 0 )
			return false;

		out.supported = ( color.value & WIN32_ADVANCED_COLOR_SUPPORTED ) != 0;
		out.enabled = ( color.value & WIN32_ADVANCED_COLOR_ENABLED ) != 0;
		out.wide_color = ( color.value & WIN32_ADVANCED_COLOR_WIDE ) != 0;
		out.forced_off = ( color.value & WIN32_ADVANCED_COLOR_FORCED_OFF ) != 0;
		out.bits = static_cast < int32_t > ( color.bits );

		if ( DisplayConfigGetDeviceInfo ( &level ) == 0 && level.level > 0 )
			out.white = static_cast < float > ( level.level ) * MONITOR_HDR_SDR_WHITE / 1000.0f;

		return true;

	}

	return false;

}

bool os::monitor_hdr_measure ( void* handle, monitor_hdr& out ) {

	const win32_guid factory_id = { 0x770AAE78u, 0xF26Fu, 0x4DBAu, { 0xA8, 0x29, 0x25, 0x3C, 0x83, 0xD1, 0xB3, 0x87 } };
	const win32_guid newest_id = { 0x068346E8u, 0xAAECu, 0x4B84u, { 0xAD, 0xD7, 0x13, 0x7F, 0x51, 0x3F, 0x77, 0xA1 } };
	void* library = library_open ( "dxgi.dll" );
	win32_dxgi_factory_make make = library ? reinterpret_cast < win32_dxgi_factory_make > ( library_find ( library, "CreateDXGIFactory1" ) ) : nullptr;
	void* factory = nullptr;
	bool found = false;

	if ( !make || make ( &factory_id, &factory ) != 0 || !factory ) {

		if ( library )
			library_close ( library );

		return false;

	}

	for ( uint32_t a = 0; a < WIN32_DXGI_ADAPTERS_MOST && !found; a++ ) {

		void* adapter = nullptr;

		if ( reinterpret_cast < win32_dxgi_enumerate > ( monitor_hdr_method ( factory, WIN32_DXGI_FACTORY_ADAPTERS ) ) ( factory, a, &adapter ) != 0 || !adapter )
			break;

		for ( uint32_t o = 0; o < WIN32_DXGI_OUTPUTS_MOST && !found; o++ ) {

			void* output = nullptr;
			win32_output_desc plain = { };

			if ( reinterpret_cast < win32_dxgi_enumerate > ( monitor_hdr_method ( adapter, WIN32_DXGI_ADAPTER_OUTPUTS ) ) ( adapter, o, &output ) != 0 || !output )
				break;

			if ( reinterpret_cast < win32_dxgi_describe > ( monitor_hdr_method ( output, WIN32_DXGI_OUTPUT_DESC ) ) ( output, &plain ) == 0 && plain.monitor == handle ) {

				void* newest = nullptr;

				if ( reinterpret_cast < win32_com_query > ( monitor_hdr_method ( output, WIN32_COM_QUERY ) ) ( output, &newest_id, &newest ) == 0 && newest ) {

					win32_output_desc1 facts = { };

					if ( reinterpret_cast < win32_dxgi_describe > ( monitor_hdr_method ( newest, WIN32_DXGI_OUTPUT_DESC1 ) ) ( newest, &facts ) == 0 ) {

						out.measured = true;
						out.bits = facts.bits > 0 ? static_cast < int32_t > ( facts.bits ) : out.bits;
						out.space = facts.color_space == WIN32_DXGI_SPACE_HDR10 ? monitor_space::HDR10 : facts.color_space == WIN32_DXGI_SPACE_LINEAR ? monitor_space::LINEAR : facts.color_space == WIN32_DXGI_SPACE_SDR ? monitor_space::STANDARD : monitor_space::OTHER;
						out.least = facts.least;
						out.most = facts.most;
						out.full_frame = facts.full_frame;

						for ( int32_t c = 0; c < 2; c++ ) {

							out.red [ c ] = facts.red [ c ];
							out.green [ c ] = facts.green [ c ];
							out.blue [ c ] = facts.blue [ c ];
							out.white_point [ c ] = facts.white [ c ];

						}

						found = true;

					}

					reinterpret_cast < win32_com_release > ( monitor_hdr_method ( newest, WIN32_COM_RELEASE ) ) ( newest );

				}

			}

			reinterpret_cast < win32_com_release > ( monitor_hdr_method ( output, WIN32_COM_RELEASE ) ) ( output );

		}

		reinterpret_cast < win32_com_release > ( monitor_hdr_method ( adapter, WIN32_COM_RELEASE ) ) ( adapter );

	}

	reinterpret_cast < win32_com_release > ( monitor_hdr_method ( factory, WIN32_COM_RELEASE ) ) ( factory );
	library_close ( library );

	return found;

}

void* os::monitor_hdr_method ( void* object, int32_t index ) {

	return ( *reinterpret_cast < void*** > ( object ) ) [ index ];

}

#else

bool os::monitor_hdr_read ( uint64_t id, monitor_hdr& out, stock::text& why ) {

	out = monitor_hdr ( );
	why = stock::text ( "Linux windows show frames copied through X11 or wl_shm in 8-bit sRGB, so monitors report no HDR" );

	return false;

}

bool os::monitor_hdr_config ( const wchar_t* device, monitor_hdr& out ) {

	return false;

}

bool os::monitor_hdr_measure ( void* handle, monitor_hdr& out ) {

	return false;

}

void* os::monitor_hdr_method ( void* object, int32_t index ) {

	return nullptr;

}

#endif