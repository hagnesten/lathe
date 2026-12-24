#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "os/window/monitors/monitors.h"
#include "os/window/window/window.h"
#include "workshop/docking/docking.h"

#define REOPENING_FILE "window.lines"
#define REOPENING_LEAST_WIDTH 640
#define REOPENING_LEAST_HEIGHT 400
#define REOPENING_SETTLE 500000000ll

namespace program {

	struct window_frame {

		int32_t x = 0;
		int32_t y = 0;
		int32_t width = 0;
		int32_t height = 0;
		bool maximized = false;

		bool operator== ( const window_frame& other ) const;

	};

	struct reopening_state {

		window_frame seen;
		window_frame kept;
		workshop::dock_layout layout_seen;
		workshop::dock_layout layout_kept;
		int64_t changed = 0;

	};

	bool reopening_file ( stock::text& out );

	bool reopening_read ( const stock::text& path, window_frame& out );

	bool reopening_keep ( const stock::text& path, const window_frame& frame );

	window_frame reopening_fit ( const window_frame& wanted, const stock::list < os::monitor >& monitors );

	window_frame reopening_of ( const os::window& shown, const window_frame& before );

	void reopening_start ( reopening_state& state, const window_frame& frame, const workshop::dock_layout& layout, int64_t now );

	bool reopening_settled ( reopening_state& state, const window_frame& frame, const workshop::dock_layout& layout, bool held, int64_t now );

	bool reopening_save ( reopening_state& state, bool layout_too, stock::text& why );

}