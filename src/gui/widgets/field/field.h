#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/strings/text/text.h"
#include "gui/nodes/nodes.h"

namespace gui {

	bool text_field ( context& ui, const char* key, const char* shown, stock::text& out, int32_t index = 0 );

	void field_hint ( context& ui, int32_t at, const char* words );

	void field_edit ( context& ui );

	int32_t field_step_back ( const stock::text& words, int32_t at );

	int32_t field_step_on ( const stock::text& words, int32_t at );

}