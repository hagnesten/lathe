#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "sound/sources/captions/captions.h"
#include "gui/game/stage/stage.h"

#define CAPTIONING_DUE_MOST 256
#define CAPTIONING_LOOK 0.5
#define CAPTIONING_STEP_MOST 0.25

namespace play {

	struct captioned_sound {

		stock::text path;
		sound::caption_file made;
		int64_t stamp = -1;
		int64_t size = -1;
		double looked = 0.0;

	};

	struct caption_due {

		sound::caption_line line;
		double from = 0.0;

	};

	struct captioning_state {

		stock::list < captioned_sound > sounds;
		stock::list < caption_due > due;
		double now = 0.0;
		double looked = -1.0;
		stock::text problem;

	};

	void captioning_load ( captioning_state& state, captioned_sound& one );

	captioned_sound& captioning_find ( captioning_state& state, const stock::text& path );

	bool captioning_start ( captioning_state& state, const stock::text& sound, float speed );

	void captioning_say ( captioning_state& state, const sound::caption_line& line );

	void captioning_pass ( captioning_state& state, double seconds );

	void captioning_show ( captioning_state& state, gui::stage& on );

	void captioning_stopped ( captioning_state& state, gui::stage& on, double clock );

}