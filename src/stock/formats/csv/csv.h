#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "stock/strings/writer/writer.h"

namespace stock {

	struct csv_options {

		char separator = ',';
		bool strict_quotes = true;

	};

	struct csv_table {

		list < char > letters;
		list < int32_t > starts;
		list < int32_t > sizes;
		list < int32_t > rows;
		int32_t columns_most = 0;
		bool ragged = false;
		text problem;
		int32_t line = 0;

	};

	struct csv_reader {

		const char* letters = nullptr;
		int32_t size = 0;
		int32_t at = 0;
		int32_t line = 1;
		csv_options options;
		csv_table* into = nullptr;

	};

	bool csv_read ( const char* letters, int32_t size, csv_table& out, const csv_options& options = csv_options ( ) );

	bool csv_told ( const char* letters, int32_t size, char& separator, int32_t& used );

	char csv_separator ( const char* letters, int32_t size );

	bool csv_fail ( csv_reader& reader, const char* why );

	bool csv_field_read ( csv_reader& reader );

	bool csv_line_end ( csv_reader& reader );

	int32_t csv_rows ( const csv_table& table );

	int32_t csv_fields ( const csv_table& table, int32_t row );

	const char* csv_field ( const csv_table& table, int32_t row, int32_t column );

	int32_t csv_field_size ( const csv_table& table, int32_t row, int32_t column );

	int32_t csv_column ( const csv_table& table, const char* name );

	void csv_write_field ( writer& out, const char* value, int32_t size, char separator, bool first );

	void csv_end_row ( writer& out );

}