#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/strings/text/text.h"
#include "world/world/world.h"

#define PASSAGE_EXTENSION ".scene"

namespace world {

	struct pattern_library;

	void passage_offer ( world& into, const stock::text& name, const stock::text& letters );

	int32_t passage_find ( const world& in, const char* name );

	bool passage_stays ( const world& in, entity one );

	void passage_leave ( world& in );

	void passage_enter ( world& into, const pattern_library& library );

	bool passage_open ( world& in, int32_t file );

}