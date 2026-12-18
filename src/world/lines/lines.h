#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/containers/table/table.h"
#include "stock/strings/text/text.h"
#include "stock/strings/writer/writer.h"
#include "stock/formats/lines/lines.h"
#include "world/world/world.h"

#define SCENE_VERSION 1

namespace world {

	struct scene_link {

		entity holder;
		int32_t type = TYPES_NONE;
		int32_t offset = 0;
		uint64_t target = 0;

	};

	struct scene_reader {

		const stock::lines_document* document = nullptr;
		world* into = nullptr;
		stock::table < uint64_t, entity > ids;
		stock::list < scene_link > links;
		int32_t line = 0;
		int32_t token = 0;
		stock::text problem;

	};

	bool scene_saved ( const world& in, int32_t type );

	void scene_write ( const world& in, stock::lines_writer& out );

	void scene_write_values ( const world& in, const type_record& record, const uint8_t* cell, stock::lines_writer& out );

	void scene_write_field ( const world& in, const field_record& field, const uint8_t* at, stock::lines_writer& out );

	bool scene_read ( world& into, const char* letters, int32_t size, stock::text& why );

	bool scene_read_lines ( scene_reader& reader );

	bool scene_fail ( scene_reader& reader, const char* what );

	entity scene_entity ( scene_reader& reader, uint64_t id );

	bool scene_read_values ( scene_reader& reader, const type_record& record, entity holder, int32_t type, int32_t base, uint8_t* cell );

	bool scene_read_field ( scene_reader& reader, const field_record& field, entity holder, int32_t type, int32_t base, uint8_t* at );

	const stock::lines_token* scene_next ( scene_reader& reader );

}