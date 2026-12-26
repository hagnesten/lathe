#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "stock/numbers/random/random.h"
#include "stock/formats/lines/lines.h"
#include "world/world/world.h"

#define SCENES_STREAM 0x5343454E45ull

namespace world {

	struct scene_slot {

		stock::text name;
		uint32_t number = 0;
		bool loaded = false;

	};

	struct scene_set {

		stock::list < scene_slot > slots;
		stock::random_state ids;
		uint32_t next = 1;

	};

	void scenes_start ( scene_set& set, uint64_t seed );

	uint32_t scenes_open ( scene_set& set, const char* name );

	uint32_t scenes_load ( world& into, scene_set& set, const char* name, const char* letters, int32_t size, stock::text& why, bool apart = false );

	int32_t scenes_unload ( world& from, scene_set& set, uint32_t scene );

	void scenes_save ( const world& in, uint32_t scene, stock::lines_writer& out );

	uint64_t scenes_new_id ( world& in, scene_set& set );

	entity scenes_create ( world& into, scene_set& set, uint32_t scene );

	void scenes_fill ( world& into, scene_set& set, uint32_t scene, int32_t count, stock::list < entity >& out );

	bool scenes_adopt ( world& in, scene_set& set, entity one, uint32_t scene );

	entity scenes_find ( const world& in, uint64_t id );

	int32_t scenes_count ( const world& in, uint32_t scene );

	const scene_slot* scenes_slot ( const scene_set& set, uint32_t scene );

	uint32_t scenes_named ( const scene_set& set, const char* name );

}