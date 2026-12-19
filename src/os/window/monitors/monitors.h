#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"

#define MONITORS_GUESS_WIDTH 1920
#define MONITORS_GUESS_HEIGHT 1080

namespace os {

	struct monitor {

		uint64_t id = 0;
		int32_t x = 0;
		int32_t y = 0;
		int32_t width = 0;
		int32_t height = 0;
		int32_t work_x = 0;
		int32_t work_y = 0;
		int32_t work_width = 0;
		int32_t work_height = 0;
		float scale = 1.0f;
		float refresh = 0.0f;
		bool primary = false;
		char name [ 32 ] = { };

	};

	struct monitor_state {

		bool aware = false;

	};

	extern monitor_state monitors_now;

	void monitors_begin ( );

	void monitors_list ( stock::list < monitor >& out );

	bool monitor_find ( uint64_t id, monitor& out );

	monitor monitor_primary ( );

	bool monitor_read ( void* handle, monitor& out );

	float monitor_refresh ( const wchar_t* device );

	void monitor_name ( monitor& into, const char* name, int32_t size );

	void monitors_order ( stock::list < monitor >& out );

	int64_t monitors_overlap ( const monitor& one, int32_t x, int32_t y, int32_t width, int32_t height );

	int32_t monitors_nearest ( const stock::list < monitor >& all, int32_t x, int32_t y, int32_t width, int32_t height );

	void monitors_clip_work ( monitor& into, const int32_t* area );

	int32_t __stdcall monitors_visit ( void* handle, void* context, void* area, intptr_t given );

}