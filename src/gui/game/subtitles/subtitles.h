#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/strings/text/text.h"
#include "gui/game/stage/stage.h"

#define SUBTITLES_SHOWN_MOST 4
#define SUBTITLES_WIDE 0.7f
#define SUBTITLES_ABOVE 48.0f
#define SUBTITLES_LEAST 1.5f
#define SUBTITLES_LONGEST 7.0f
#define SUBTITLES_LETTERS 15.0f

namespace gui {

	bool subtitles_wanted ( lathe::ui_captions kept, bool spoken );

	float subtitles_seconds ( const stock::text& words );

	stock::text subtitles_words ( stage& on, const stock::text& key, const stock::text& speaker, bool spoken );

	void subtitles_add ( stage& on );

}