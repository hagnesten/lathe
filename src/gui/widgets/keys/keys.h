#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/strings/text/text.h"
#include "gui/nodes/nodes.h"

#define KEYS_WAITING "Press keys"
#define KEYS_CANCEL "Escape"

namespace gui {

	bool keys_field ( context& ui, const char* key, const char* shown, stock::text& out, int32_t index = 0 );

}