#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/table/table.h"
#include "stock/strings/text/text.h"
#include "stock/formats/json/json.h"
#include "world/world/world.h"

#define RECORDS_EXACT_MOST 9007199254740992ll

namespace world {

	struct record_reader {

		world* into = nullptr;
		const stock::json_document* document = nullptr;
		bool extras = false;
		bool placing = false;
		bool indexed = false;
		stock::table < uint64_t, entity > keys;
		stock::text problem;

	};

	void record_write ( const world& in, const type_record& record, const uint8_t* cell, stock::json_writer& out );

	void record_write_field ( const world& in, const field_record& field, const uint8_t* at, stock::json_writer& out );

	void record_write_one ( const world& in, const field_record& field, const uint8_t* one, stock::json_writer& out );

	void record_write_whole ( uint64_t value, bool natural, stock::json_writer& out );

	void record_write_real ( double value, bool single, stock::json_writer& out );

	bool record_read ( world& into, const type_record& record, uint8_t* cell, const stock::json_document& document, int32_t node, stock::text& why, bool extras = false );

	bool record_read_values ( record_reader& reader, const type_record& record, uint8_t* cell, int32_t node );

	bool record_read_field ( record_reader& reader, const field_record& field, uint8_t* at, int32_t node );

	bool record_read_items ( record_reader& reader, const field_record& field, uint8_t* at, int32_t node );
	bool record_read_one ( record_reader& reader, const field_record& field, uint8_t* one, int32_t node );

	bool record_read_whole ( record_reader& reader, const field_record& field, int32_t node, uint64_t& out );

	bool record_read_real ( record_reader& reader, bool single, int32_t node, double& out );

	bool record_read_link ( record_reader& reader, int32_t node, entity& out );

	bool record_fail ( record_reader& reader, const char* what );

	void record_index ( record_reader& reader );

	bool record_within ( record_reader& reader, const char* name, int32_t index );

}