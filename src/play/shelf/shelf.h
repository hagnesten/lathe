#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "stock/numbers/random/random.h"
#include "sound/sources/sets/sets.h"

#define SHELF_DEPTH_MOST 8
#define SHELF_SEED 0x50F7ull

namespace play {

	struct shelf_set {

		stock::text path;
		sound::sound_set made;
		sound::set_memory memory;
		int64_t stamp = -1;
		int64_t size = -1;

	};

	struct sound_shelf {

		stock::list < shelf_set > sets;
		stock::list < sound::set_choice > choices;
		stock::random_state chance = stock::random_seeded ( SHELF_SEED );
		stock::text problem;

	};

	void shelf_load ( sound_shelf& shelf, shelf_set& one );

	void shelf_check ( sound_shelf& shelf );

	shelf_set& shelf_find ( sound_shelf& shelf, const stock::text& full );

	void shelf_pick ( sound_shelf& shelf, const stock::text& root, const stock::text& path, stock::list < sound::set_pick >& out, int32_t depth = 0 );

}