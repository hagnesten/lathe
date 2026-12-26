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

	bool enrolling_holds ( const world::type_record& record, const stock::text& path );

	bool enrolling_apart ( const world::type_record& record );

	stock::text enrolling_key ( const world::type_record& record, const stock::text& path );

	stock::text enrolling_file ( const world::type_record& record, const stock::text& key );

	void enrolling_files ( const world::type_record& record, const stock::text& root, stock::list < stock::text >& keys );

	bool enrolling_before ( const stock::text& a, const stock::text& b );

	bool enrolling_table ( const world::type_record& record, const stock::text& root, content::grid& out, stock::list < enroll_note >& notes );

	bool enrolling_folder ( const world::type_record& record, const stock::text& root, content::grid& out, stock::list < enroll_note >& notes );

	world::roster* enrolling_make ( world::world& into, int32_t type, const content::grid& given, stock::list < enroll_note >& notes );

	bool enrolling_column ( const world::type_registry& types, const world::type_record& record, const stock::text& column, int32_t depth, int32_t base, enroll_column& out );

	void enrolling_parts ( const world::type_registry& types, const world::field_record& field, int32_t offset, enroll_column& out );

	bool enrolling_decimals ( const enroll_column& column, const content::grid_cell& cell, content::grid_cell& out );

	bool enrolling_cell ( world::world& into, const enroll_column& column, const content::grid_cell& cell, uint8_t* row, stock::text& why );

	bool enrolling_color ( const stock::text& words, float* out );

	bool enrolling_value ( world::world& into, const world::field_record& field, const stock::text& words, uint8_t* at, stock::text& why );

	bool enrolling_whole ( const world::field_record& field, const stock::text& words, uint8_t* at, stock::text& why );

	void enrolling_note ( stock::list < enroll_note >& notes, const stock::text& path, const stock::text& words, bool failed );

}