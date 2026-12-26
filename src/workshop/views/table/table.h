#pragma once

#include "stock/essentials/integers/integers.h"
#include "workshop/shell/shell.h"

#define TABLE_NAME_WIDTH 168.0f
#define TABLE_CELL_LEAST 96.0f
#define TABLE_CELL_MOST 220.0f
#define TABLE_ROWS_MOST 500
#define TABLE_EDGE_GAPS 4
#define TABLE_SHADE_BYTES 16

namespace workshop {

	void views_table_cell ( shell& made, const world::type_record& record, const world::field_record& field, int32_t index, uint64_t id, const uint8_t* data, stock::text& pending );

	void views_table_names ( shell& made, const world::field_record& field, const char* place, int32_t index, uint64_t id, const stock::text& value, stock::text& pending );

	bool views_table_shade ( const world::world& in, const world::field_record& field, const uint8_t* data, float* shade );

	void views_table ( shell& made );

	int32_t views_table_choice ( shell& made, const world::world* in, const stock::list < int32_t >& types );

	void views_table_rows ( const shell& made, const world::world& in, int32_t type, stock::list < uint64_t >& out );

	void views_table_types ( const shell& made, const world::world& in, stock::list < int32_t >& out );

}