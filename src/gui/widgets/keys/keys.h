#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/strings/text/text.h"
#include "gui/nodes/nodes.h"

#define KEYS_WAITING "Press keys"
#define KEYS_WAITING_ONE "Press a key"
#define KEYS_CANCEL "Escape"

namespace gui {

	bool keys_field ( context& ui, const char* key, const char* shown, stock::text& out, int32_t index = 0 );

	bool key_field ( context& ui, const char* key, const char* shown, stock::text& out, int32_t index = 0 );

	bool keys_listen ( context& ui, int32_t at, const stock::text& got, const char* waiting, const char* shown, stock::text& out );

}