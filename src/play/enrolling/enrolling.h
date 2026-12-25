#pragma once

#include "content/grids/grids.h"
#include "stock/containers/list/list.h"
#include "stock/essentials/integers/integers.h"
#include "stock/strings/text/text.h"
#include "world/rosters/rosters.h"
#include "world/world/world.h"

#define ENROLLING_FILE_MOST 268435456ll

namespace play {

	struct enroll_part {

		world::field_record field;
		int32_t offset = 0;

	};

	struct enroll_column {

		stock::list < enroll_part > parts;
		bool color = false;
		bool curve = false;

	};

	struct enroll_note {

		stock::text path;
		stock::text words;
		bool failed = false;

	};

	struct enroll_label {

		int64_t offset = 0;
		int32_t from = 0;

	};

	bool enrolling_load ( world::world& into, const stock::text& root, const stock::text& only, stock::list < enroll_note >& notes );

	bool enrolling_reads ( const world::world& in, const stock::text& path );

	world::roster* enrolling_make ( world::world& into, int32_t type, const content::grid& given, stock::list < enroll_note >& notes );

	bool enrolling_column ( const world::type_registry& types, const world::type_record& record, const stock::text& column, int32_t depth, int32_t base, enroll_column& out );

	void enrolling_parts ( const world::type_registry& types, const world::field_record& field, int32_t offset, enroll_column& out );

	bool enrolling_cell ( world::world& into, const enroll_column& column, const content::grid_cell& cell, uint8_t* row, stock::text& why );

	bool enrolling_color ( const stock::text& words, float* out );

	bool enrolling_value ( world::world& into, const world::field_record& field, const stock::text& words, uint8_t* at, stock::text& why );

	bool enrolling_whole ( const world::field_record& field, const stock::text& words, uint8_t* at, stock::text& why );

	void enrolling_note ( stock::list < enroll_note >& notes, const stock::text& path, const stock::text& words, bool failed );

}