#pragma once

#include "stock/essentials/integers/integers.h"
#include "os/windows/window/window.h"

#if defined ( _WIN32 )

#define WIN32_DISPLAY_TARGET_ADVANCED_COLOR 9u
#define WIN32_DISPLAY_TARGET_WHITE_LEVEL 11u
#define WIN32_ADVANCED_COLOR_SUPPORTED 0x1u
#define WIN32_ADVANCED_COLOR_ENABLED 0x2u
#define WIN32_ADVANCED_COLOR_WIDE 0x4u
#define WIN32_ADVANCED_COLOR_FORCED_OFF 0x8u
#define WIN32_DXGI_SPACE_SDR 0u
#define WIN32_DXGI_SPACE_LINEAR 1u
#define WIN32_DXGI_SPACE_HDR10 12u
#define WIN32_DXGI_NOT_FOUND ( static_cast < int32_t > ( 0x887A0002u ) )
#define WIN32_COM_RELEASE 2
#define WIN32_COM_QUERY 0
#define WIN32_DXGI_FACTORY_ADAPTERS 12
#define WIN32_DXGI_ADAPTER_OUTPUTS 7
#define WIN32_DXGI_OUTPUT_DESC 7
#define WIN32_DXGI_OUTPUT_DESC1 27
#define WIN32_DXGI_ADAPTERS_MOST 16
#define WIN32_DXGI_OUTPUTS_MOST 16

namespace os {

	struct win32_guid {

		uint32_t a;
		uint16_t b;
		uint16_t c;
		uint8_t d [ 8 ];

	};

	struct win32_output_desc {

		wchar_t device [ 32 ];
		win32_rect desktop;
		int32_t attached;
		uint32_t rotation;
		void* monitor;

	};

	struct win32_output_desc1 {

		wchar_t device [ 32 ];
		win32_rect desktop;
		int32_t attached;
		uint32_t rotation;
		void* monitor;
		uint32_t bits;
		uint32_t color_space;
		float red [ 2 ];
		float green [ 2 ];
		float blue [ 2 ];
		float white [ 2 ];
		float least;
		float most;
		float full_frame;

	};

	struct win32_display_advanced_color {

		uint32_t type;
		uint32_t size;
		uint32_t adapter_low;
		int32_t adapter_high;
		uint32_t id;
		uint32_t value;
		uint32_t encoding;
		uint32_t bits;

	};

	struct win32_display_white_level {

		uint32_t type;
		uint32_t size;
		uint32_t adapter_low;
		int32_t adapter_high;
		uint32_t id;
		uint32_t level;

	};

	typedef int32_t ( __stdcall *win32_dxgi_factory_make ) ( const win32_guid* id, void** out );

	typedef uint32_t ( __stdcall *win32_com_release ) ( void* self );

	typedef int32_t ( __stdcall *win32_com_query ) ( void* self, const win32_guid* id, void** out );

	typedef int32_t ( __stdcall *win32_dxgi_enumerate ) ( void* self, uint32_t index, void** out );

	typedef int32_t ( __stdcall *win32_dxgi_describe ) ( void* self, void* out );

}

#endif