#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "os/linux/x11/x11.h"
#include "os/window/monitors/monitors.h"

#if defined ( __linux__ )

#define X11_RANDR_NAME "RANDR"
#define X11_RANDR_QUERY_VERSION 0
#define X11_RANDR_SELECT_INPUT 4
#define X11_RANDR_GET_OUTPUT_INFO 9
#define X11_RANDR_GET_CRTC_INFO 20
#define X11_RANDR_GET_RESOURCES_CURRENT 25
#define X11_RANDR_GET_OUTPUT_PRIMARY 31
#define X11_RANDR_GET_MONITORS 42
#define X11_RANDR_SET_MONITOR 43
#define X11_RANDR_DELETE_MONITOR 44
#define X11_RANDR_WATCH 0x7u
#define X11_RANDR_INTERLACE 0x10u
#define X11_RANDR_DOUBLE_SCAN 0x20u
#define X11_RANDR_MONITOR_HEAD 24
#define X11_RANDR_MODE_SIZE 32
#define X11_MONITOR_ID 0x5831000000000000ull
#define X11_MONITOR_SCREEN 0x58310000ull
#define X11_SCALE_FACTORS "QT_SCREEN_SCALE_FACTORS"

namespace os {

	struct x11_crtc {

		uint32_t id = 0;
		uint32_t mode = 0;
		uint32_t output = 0;
		int32_t x = 0;
		int32_t y = 0;
		int32_t width = 0;
		int32_t height = 0;
		float refresh = 0.0f;

	};

	bool x11_randr_start ( x11_link& link );

	void x11_randr_watch ( x11_link& link );

	bool x11_randr_event ( const x11_link& link, const uint8_t* event );

	bool x11_randr_crtcs ( x11_link& link, stock::list < x11_crtc >& out );

	bool x11_randr_list ( x11_link& link, const stock::list < x11_crtc >& crtcs, stock::list < monitor >& out );

	void x11_monitors ( x11_link& link, int32_t dpi, stock::list < monitor >& out );

	stock::text x11_atom_name ( x11_link& link, uint32_t atom );

	stock::text x11_output_name ( x11_link& link, uint32_t output );

	bool x11_work_area ( x11_link& link, int32_t* area );

	float x11_monitor_scale ( const char* name, int32_t index, float fallback );

	float x11_scale_number ( const stock::text& words, int32_t from, int32_t to );

	float x11_mode_refresh ( const uint8_t* modes, int32_t count, uint32_t mode );

	uint32_t x11_name_key ( const char* name, int32_t size );

}

#endif