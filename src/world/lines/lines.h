#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/containers/table/table.h"
#include "stock/strings/text/text.h"
#include "stock/strings/writer/writer.h"
#include "stock/formats/lines/lines.h"
#include "world/world/world.h"
#include "world/older/older.h"

#define SCENE_VERSION 1
#define SCENE_ORDER_MOST 1000000000
#define SCENE_NONE 0u
#define SCENE_EVERY 0xffffffffu
#define SCENE_TOKENS_MOST 0x7fffffff
#define SCENE_UNLISTED -1
#define SCENE_MARK_HELD 1
#define SCENE_MARK_NESTED 2

namespace world {

	struct scene_link {

		entity holder;
		int32_t type = TYPES_NONE;
		int32_t offset = 0;
		uint64_t target = 0;
		int32_t listed = SCENE_UNLISTED;

	};

	struct scene_map {

		entity holder;
		int32_t type = TYPES_NONE;
		int32_t offset = 0;
		int32_t line = 0;
		bool placed = false;
		stock::list < uint8_t > bytes;
		stock::list < uint8_t > before;

	};

	struct scene_reader {

		const stock::lines_document* document = nullptr;
		world* into = nullptr;
		uint32_t scene = SCENE_NONE;
		bool existing = false;
		bool strict = false;
		bool loose = false;
		stock::table < uint64_t, entity > ids;
		stock::table < uint64_t, entity > loaded;
		stock::list < entity > touched;
		stock::group < uint64_t > touching;
		stock::group < uint64_t > unlisted;
		stock::list < scene_link > links;
		stock::list < scene_map > maps;
		stock::table < uint64_t, int32_t > mapped;
		int32_t line = 0;
		int32_t token = 0;
		int32_t stop = SCENE_TOKENS_MOST;
		int32_t listed = SCENE_UNLISTED;
		stock::table < stock::text, older_shape > shapes;
		stock::list < older_lines > olds;
		stock::text problem;

	};

	struct scene_place {

		uint64_t key = 0;
		entity one;

	};

	bool scene_saved ( const world& in, int32_t type );

	void scene_write ( const world& in, stock::lines_writer& out );

	void scene_write_scene ( const world& in, uint32_t scene, stock::lines_writer& out );

	void scene_write_where ( const world& in, bool every, uint32_t scene, stock::lines_writer& out );

	uint64_t scene_key ( const world& in, entity one );

	uint32_t scene_of ( const world& in, entity one );

	bool scene_within ( const world& in, entity one, uint32_t scene );

	bool scene_rehome ( world& in, entity one, uint32_t scene );

	int32_t scene_order ( const world& in, entity one );

	bool scene_set_order ( world& in, entity one, int32_t order );

	bool scene_before ( const world& in, entity a, entity b );

	void scene_tops ( const world& in, uint32_t scene, stock::list < entity >& out );

	void scene_write_head ( const world& in, entity one, stock::lines_writer& out );

	void scene_index ( const world& in, stock::table < uint64_t, entity >& out );

	void scene_write_assets ( const world& in, const stock::list < scene_place >& placed, stock::lines_writer& out );

	bool scene_read_scene ( world& into, const char* letters, int32_t size, uint32_t scene, stock::text& why );

	void scene_write_component ( const world& in, entity one, int32_t type, stock::lines_writer& out );

	void scene_write_entity ( const world& in, entity one, stock::lines_writer& out );

	bool scene_apply ( world& into, uint32_t scene, const char* letters, int32_t size, stock::text& why );

	bool scene_read_with ( world& into, const char* letters, int32_t size, uint32_t scene, bool existing, bool strict, stock::text& why, bool apart = false );

	void scene_write_values ( const world& in, const type_record& record, const uint8_t* cell, stock::lines_writer& out );

	void scene_write_field ( const world& in, const field_record& field, const uint8_t* at, stock::lines_writer& out );

	void scene_write_held ( const world& in, const field_record& field, const uint8_t* at, stock::lines_writer& out );

	void scene_write_value ( const world& in, field_kind kind, const uint8_t* one, stock::lines_writer& out );

	void scene_write_link ( const world& in, const uint8_t* one, stock::lines_writer& out );

	int64_t scene_whole ( field_kind kind, const uint8_t* one );

	bool scene_set_line ( world& into, uint32_t scene, const char* letters, int32_t size, stock::text& why );

	void scene_write_shapes ( const world& in, const stock::list < scene_place >& placed, stock::lines_writer& out );

	void scene_mark ( const world& in, int32_t type, bool nested, stock::list < uint8_t >& marked );

	void scene_write_shape ( const world& in, const type_record& record, bool nested, stock::lines_writer& out );

	int32_t scene_values ( const world& in, const field_record& field );

	const char* scene_misfit ( const stock::lines_token& token, field_kind kind, bool read );

	bool scene_read_shape ( scene_reader& reader );

	bool scene_note ( scene_reader& reader, entity holder, int32_t type, const stock::text& type_name, const stock::text& field_name, int32_t tokens );

	bool scene_read_shaped ( scene_reader& reader, const older_shape& shape, const type_record& record, entity holder, int32_t type, int32_t base, uint8_t* cell );

	bool scene_read_number ( scene_reader& reader, const stock::lines_token& token, field_kind kind, uint8_t* one );

	bool scene_read ( world& into, const char* letters, int32_t size, stock::text& why );

	bool scene_read_lines ( scene_reader& reader );

	bool scene_read_asset ( scene_reader& reader );

	bool scene_read_head ( scene_reader& reader, entity holder );

	bool scene_read_component ( scene_reader& reader, entity holder, const stock::text& path );

	void scene_unlist ( scene_reader& reader, entity holder );

	bool scene_join ( scene_reader& reader, stock::text& why );

	void scene_store_maps ( scene_reader& reader );

	void scene_restore_maps ( scene_reader& reader );

	bool scene_settle ( scene_reader& reader, stock::text& why );

	scene_map& scene_mapped ( scene_reader& reader, entity holder, int32_t type, int32_t offset );

	void scene_write_keys ( const world& in, uint64_t key, const type_record& record, const field_record& field, const uint8_t* at, stock::lines_writer& out );

	bool scene_loop_free ( const world& in, const stock::list < entity >& children, stock::text& why );

	bool scene_fail ( scene_reader& reader, const char* what );

	entity scene_entity ( scene_reader& reader, uint64_t id );

	bool scene_read_values ( scene_reader& reader, const type_record& record, entity holder, int32_t type, int32_t base, uint8_t* cell );

	bool scene_read_field ( scene_reader& reader, const field_record& field, entity holder, int32_t type, int32_t base, uint8_t* at );

	bool scene_read_value ( scene_reader& reader, field_kind kind, const stock::lines_token& token, const scene_link& link, uint8_t* one );

	bool scene_read_held ( scene_reader& reader, field_kind kind, const stock::lines_token& token, uint8_t* one );

	bool scene_read_items ( scene_reader& reader, const field_record& field, entity holder, int32_t type, uint8_t* at );

	bool scene_read_item ( scene_reader& reader, const field_record& field, const field_record& item, entity holder, int32_t type, int32_t slot, const uint8_t* at );

	bool scene_write_named ( const world& in, entity one, int32_t type, const stock::text& name, stock::lines_writer& out );

	const stock::lines_token* scene_next ( scene_reader& reader );

}