#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "gui/nodes/nodes.h"

#define FLOATING_TIP_DELAY 0.6
#define FLOATING_TIP_GAP 6.0f
#define FLOATING_TIP_WIDTH 380.0f
#define FLOATING_ARROW 16.0f
#define FLOATING_LEAST_WIDTH 160.0f

namespace gui {

	void tip ( context& ui, int32_t at, const char* words );

	bool drawer ( context& ui, const char* key, const char* shown, bool open, int32_t index = 0 );

	bool choice ( context& ui, const char* key, const char* shown, const stock::list < stock::text >& options, int32_t& picked, int32_t index = 0 );

	void choice_flags ( context& ui, int32_t at, const char* shown, const stock::list < stock::text >& codes );

	void floating ( context& ui );

	void floating_popup ( context& ui );

	void floating_tip ( context& ui );

	stock::text floating_wrap ( const context& ui, const stock::text& words, float most );

}