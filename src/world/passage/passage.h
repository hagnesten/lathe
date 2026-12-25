#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/strings/text/text.h"
#include "world/world/world.h"

#define PASSAGE_EXTENSION ".scene"

namespace world {

	struct pattern_library;

	void passage_offer ( world& into, const stock::text& name, const stock::text& letters );

	int32_t passage_find ( const world& in, const char* name );

	int32_t passage_find ( const world& in, uint64_t hash );

	uint32_t passage_changes ( const world& in, uint64_t& hash );

	void passage_first ( world& in, const stock::text& name );

	bool passage_stays ( const world& in, entity one, bool mirrored );

	void passage_leave ( world& in, bool mirrored );

	void passage_enter ( world& into, const pattern_library& library );

	bool passage_open ( world& in, int32_t file, bool mirrored = false );

}