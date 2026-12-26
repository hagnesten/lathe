#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/formats/xml/xml.h"
#include "stock/strings/text/text.h"
#include "image/atlas/atlas.h"

namespace image {

	enum class packed_kind : uint8_t {

		NONE,
		XML,
		BINARY,
		ROWS,
		LINES

	};

	struct packed_reader {

		const char* letters = nullptr;
		int32_t size = 0;
		int32_t at = 0;
		int32_t line = 0;

		bool next ( stock::text& out );

	};

	struct packed_part {

		atlas_frame frame;
		double place [ 4 ] = { 0.0, 0.0, 0.0, 0.0 };
		double whole [ 2 ] = { 0.0, 0.0 };
		double offset [ 2 ] = { 0.0, 0.0 };
		int32_t number = -1;
		bool placed = false;
		bool trimmed = false;

	};

	packed_kind packed_kind_of ( const char* letters, int32_t size );

	bool packed_read ( const char* letters, int32_t size, packed_kind kind, atlas& out, stock::text& why );

	int32_t packed_numbers ( const char* letters, double* out, int32_t most );

	bool packed_true ( const char* letters );

	bool packed_whole ( double value, int32_t& out );

	bool packed_add ( packed_part& part, atlas& out, stock::text& why );

	bool packed_line_fail ( int32_t line, const char* what, stock::text& why );

	bool packed_xml ( const char* letters, int32_t size, atlas& out, stock::text& why );

	int32_t packed_value ( const stock::xml_document& xml, int32_t node, const char* key );

	stock::text packed_text ( const stock::xml_document& xml, int32_t node, const char* key );

	int32_t packed_values ( const stock::xml_document& xml, int32_t node, const char* key, double* out, int32_t most );

	bool packed_plist ( const stock::xml_document& xml, atlas& out, stock::text& why );

	stock::text packed_plist_picture ( const stock::xml_document& xml, int32_t meta );

	bool packed_plist_frame ( const stock::xml_document& xml, int32_t node, const stock::text& name, atlas& out, stock::text& why );

	double packed_number ( const stock::xml_document& xml, int32_t node, const char* name, double fallback );

	bool packed_elements ( const stock::xml_document& xml, atlas& out, stock::text& why );

	bool packed_short_elements ( const stock::xml_document& xml, atlas& out, stock::text& why );

	bool packed_rows ( const char* letters, int32_t size, atlas& out, stock::text& why );

	stock::text packed_row_name ( const stock::text& written );

	bool packed_lines ( const char* letters, int32_t size, atlas& out, stock::text& why );

	bool packed_lines_add ( packed_part& part, atlas& out, stock::text& why );

	bool packed_line ( const stock::text& key, const char* value, packed_part& part );

}