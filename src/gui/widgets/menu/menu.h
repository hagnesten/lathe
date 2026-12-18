#pragma once

#include "stock/essentials/integers/integers.h"
#include "gui/nodes/nodes.h"

#define MENU_KEYS_GAP 32.0f
#define MENU_LEAST_WIDTH 220.0f

namespace gui {

	bool menu_title ( context& ui, const char* key, const char* words, bool open );

	bool menu_item ( context& ui, const char* key, const char* words, const char* keys, bool enabled, int32_t index = 0 );

}