#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "content/intros/intros.h"
#include "graphics/canvas/canvas.h"
#include "input/devices/devices.h"
#include "play/screening/screening.h"
#include "play/hearing/hearing.h"
#include "sdk/lathe/lathe.h"

#define PRELUDE_STEP_MOST 0.1

namespace play {

	struct prelude_state {

		stock::list < content::intro_film > films;
		int32_t which = 0;
		lathe::film now;
		screening_state screen;
		bool pressing = true;
		bool shown = false;
		double past = 0.0;
		stock::text problem;

	};

	void prelude_start ( prelude_state& state, const stock::text& root, const stock::list < content::intro_film >& films );

	bool prelude_running ( const prelude_state& state );

	bool prelude_held ( const input::device_state& held );

	bool prelude_pressed ( prelude_state& state, const input::device_frame& now );

	void prelude_step ( prelude_state& state, double seconds, const input::device_frame& now );

	void prelude_next ( prelude_state& state );

	void prelude_draw ( prelude_state& state, graphics::canvas& paint, float x, float y, float width, float height );

	void prelude_hear ( prelude_state& state, hearing_state& hearing );

	void prelude_stop ( prelude_state& state );

}