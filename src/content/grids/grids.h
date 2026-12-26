#pragma once

#include "stock/containers/list/list.h"
#include "stock/containers/table/table.h"
#include "stock/essentials/integers/integers.h"
#include "stock/formats/json/json.h"
#include "stock/formats/xml/xml.h"
#include "stock/strings/text/text.h"
#include "stock/strings/writer/writer.h"

#define GRIDS_ROWS_MOST 1000000
#define GRIDS_COLUMNS_MOST 1024
#define GRIDS_CELLS_MOST 16000000
#define GRIDS_DEPTH_MOST 16
#define GRIDS_KEY "key"
#define GRIDS_FILE "."

namespace content {

	enum class grid_format : int32_t {

		NONE,
		COMMAS,
		TABS,
		JSON,
		XML

	};

	enum class grid_kind : uint8_t {

		NOTHING,
		TEXT,
		NUMBER,
		TRUTH,
		LIST,
		OBJECT

	};

	struct grid_cell {

		stock::text words;
		grid_kind kind = grid_kind::NOTHING;

	};

	struct grid_row {

		stock::list < grid_cell > cells;
		int32_t line = 0;

	};

	struct grid {

		grid_format format = grid_format::NONE;
		stock::list < stock::text > columns;
		stock::list < grid_row > rows;
		stock::text root;
		stock::text element;
		bool keyed = false;
		bool returns = false;
		bool marked = false;
		bool told = false;
		char separator = ',';

	};

	struct grid_filler {

		grid* into = nullptr;
		stock::table < stock::text, int32_t > places;
		int64_t cells = 0;
		stock::text problem;

	};

	grid_format grids_format ( const stock::text& path );

	bool grids_read ( const stock::text& path, const uint8_t* bytes, int32_t size, grid& out, stock::text& why );

	void grids_letters ( grid_format format, const char*& letters, int32_t& size, stock::list < char >& held );

	bool grids_read_lines ( const char* letters, int32_t size, char separator, grid_filler& filler );

	bool grids_read_json ( const char* letters, int32_t size, grid_filler& filler );

	bool grids_read_object ( const stock::text& key, const uint8_t* bytes, int32_t size, grid_filler& filler );

	bool grids_read_member ( const stock::json_document& document, int32_t node, const stock::text& name, int32_t depth, grid_row& row, grid_filler& filler );

	bool grids_read_xml ( const char* letters, int32_t size, grid_filler& filler );

	bool grids_read_element ( const stock::xml_document& document, int32_t node, const stock::text& name, int32_t depth, grid_row& row, grid_filler& filler );

	bool grids_put ( grid_filler& filler, grid_row& row, const stock::text& column, const stock::text& words, grid_kind kind );

	bool grids_push ( grid_filler& filler, grid_row& row );

	bool grids_check ( const grid& of, stock::text& why );

	int32_t grids_column ( const grid& of, const stock::text& name );

	int32_t grids_row ( const grid& of, const stock::text& key );

	stock::text grids_segment ( const stock::text& column, int32_t depth );

	int32_t grids_segments ( const stock::text& column );

	bool grids_counted ( const stock::text& segment );

	bool grids_rewrites ( grid_format format, const char* letters, int32_t size, stock::text& why );

	void grids_order ( const grid& of, stock::list < int32_t >& columns );

	int32_t grids_shared ( const stock::text& left, const stock::text& right );

	void grids_write ( const grid& of, stock::writer& out );

	void grids_write_lines ( const grid& of, char separator, stock::writer& out );

	void grids_write_json ( const grid& of, stock::writer& out );

	void grids_write_members ( const grid& of, const grid_row& row, const stock::list < int32_t >& columns, int32_t depth, stock::json_writer& to );

	void grids_write_xml ( const grid& of, stock::writer& out );

	void grids_write_elements ( const grid& of, const grid_row& row, const stock::list < int32_t >& columns, int32_t depth, stock::xml_writer& to );

	bool grids_group ( const grid& of, const grid_row& row, const stock::list < int32_t >& columns, int32_t depth, int32_t& at, stock::text& segment, stock::list < int32_t >& inside );

}