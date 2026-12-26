#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/strings/text/text.h"
#include "gui/game/stage/stage.h"
#include "input/remapping/remapping.h"

#define PROMPTING_PARTS 4

namespace gui {

	int32_t prompting_found ( stage& on, const char* action, input::binding* out, bool& pad );

	stock::text prompting_name ( const input::binding& bound );

	const char* prompting_folder ( const stage& on, bool pad );

	bool prompting_picture ( stage& on, const input::binding& bound, bool pad, stock::text& out );

	stock::text prompting_words ( stage& on, const char* action );

	int32_t prompting_make ( stage& on, const lathe::ui_item& item, const char* action );

	const char* prompting_say ( stage& on, const char* action, int32_t* device );

	const char* prompting_output ( void* given, const char* action, int32_t* device );

}