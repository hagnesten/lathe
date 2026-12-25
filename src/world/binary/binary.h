#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "world/world/world.h"

#define BINARY_MAGIC 0x444C574Cu
#define BINARY_VERSION 5u
#define BINARY_NAME_MOST 1024
#define BINARY_VALUES_MOST 268435456
#define BINARY_EVENTS_MOST 268435456
#define BINARY_PART_ENTITIES 1ull
#define BINARY_PART_FREE 2ull
#define BINARY_PART_TABLES 3ull
#define BINARY_PART_STORE 4ull
#define BINARY_PART_STORE_FREE 5ull
#define BINARY_PART_RESOURCES 6ull
#define BINARY_PART_EVENTS 7ull

namespace world {

	struct binary_field {

		stock::text name;
		field_kind kind = field_kind::INT32;
		int32_t offset = 0;
		int32_t count = 1;
		int32_t record = -1;
		field_kind item = field_kind::BUFFER;
		int32_t item_record = -1;
		bool keyed = false;

	};

	struct binary_type {

		stock::text name;
		uint64_t layout_hash = 0;
		int32_t version = 1;
		int64_t values = 0;
		bool older = false;
		int32_t size = 0;
		type_role role = type_role::COMPONENT;
		type_clock clock = type_clock::TICK;
		stock::list < binary_field > fields;
		int32_t current = TYPES_NONE;

	};

	struct binary_older {

		const stock::list < binary_type >* types = nullptr;
		int32_t type = 0;
		const uint8_t* bytes = nullptr;

	};

	struct binary_list {

		store_handle handle;
		const binary_field* from = nullptr;
		const field_record* to = nullptr;

	};

	struct binary_part {

		uint64_t key = 0;
		int32_t end = 0;

	};

	struct binary_reader {

		const uint8_t* bytes = nullptr;
		int64_t size = 0;
		int64_t at = 0;
		bool fine = true;

	};

	void binary_put ( stock::list < uint8_t >& out, const void* from, int32_t size );

	void binary_put_u32 ( stock::list < uint8_t >& out, uint32_t value );

	void binary_put_u64 ( stock::list < uint8_t >& out, uint64_t value );

	void binary_put_text ( stock::list < uint8_t >& out, const stock::text& value );

	bool binary_take ( binary_reader& reader, void* to, int64_t size );

	uint32_t binary_take_u32 ( binary_reader& reader );

	uint64_t binary_take_u64 ( binary_reader& reader );

	stock::text binary_take_text ( binary_reader& reader );

	bool binary_write ( const world& from, stock::list < uint8_t >& out );

	void binary_write_types ( const world& from, stock::list < uint8_t >& out );

	void binary_write_state ( const world& from, stock::list < uint8_t >& out, stock::list < binary_part >* parts );

	void binary_part_end ( const stock::list < uint8_t >& out, stock::list < binary_part >* parts, uint64_t key );

	bool binary_read_events ( binary_reader& reader, uint32_t version, world& into, const stock::list < binary_type >& types, stock::list < binary_list >& lists );

	bool binary_read_waits ( binary_reader& reader, uint32_t each, event_queue* queue, uint32_t& size );

	bool binary_read ( world& into, const uint8_t* bytes, int64_t size, stock::text& why );

	bool binary_read_types ( binary_reader& reader, uint32_t version, world& into, stock::list < binary_type >& types );

	double binary_number ( const uint8_t* at, field_kind kind );

	void binary_put_number ( uint8_t* at, field_kind kind, double value );

	bool binary_numeric ( field_kind kind );

	double binary_ask ( const void* self, const char* field, int32_t index, bool* has );

	int64_t binary_values ( const stock::list < binary_type >& types, const binary_field& field );

	bool binary_value ( const binary_older& from, const binary_field& field, int64_t index, double& out );

	void binary_carry ( const world& in, const stock::list < binary_type >& file_types, int32_t file_type, const uint8_t* old, uint8_t* out, stock::list < binary_list >& lists );

	void binary_convert ( const world& in, const stock::list < binary_type >& file_types, int32_t file_type, const uint8_t* old, int32_t to_type, uint8_t* out, stock::list < binary_list >& lists );

	void binary_convert_field ( const world& in, const stock::list < binary_type >& file_types, const binary_field& from, const uint8_t* old, const field_record& to, uint8_t* out, stock::list < binary_list >& lists );

	bool binary_items_changed ( const world& in, const stock::list < binary_type >& file_types, const binary_field& from, const field_record& to );

	bool binary_convert_items ( world& in, const stock::list < binary_type >& file_types, const binary_list& one );

}