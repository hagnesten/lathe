#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "world/world/world.h"

#define FIELDS_DEPTH 8
#define FIELDS_PATH_MOST 256
#define FIELDS_BYTES 16
#define FIELDS_PLAIN 0u
#define FIELDS_YAW 1u
#define FIELDS_PITCH 2u
#define FIELDS_ROLL 3u
#define FIELDS_NAMED 4u
#define FIELDS_NAMES 64

namespace animation {

	struct field_place {

		int32_t type = -1;
		int32_t offset = 0;
		world::field_kind kind = world::field_kind::FLOAT32;
		uint32_t meaning = FIELDS_PLAIN;
		uint32_t key = 0;
		double least = 0.0;
		double most = 0.0;

	};

	struct field_bits {

		uint8_t bytes [ FIELDS_BYTES ] = { };

	};

	bool fields_kind ( world::field_kind kind );

	bool fields_whole ( const field_place& place );

	int32_t fields_part ( const char* path, int32_t& at, stock::text& out );

	bool fields_find ( const world::type_registry& types, const char* path, field_place& out );

	bool fields_inside ( const world::type_registry& types, int32_t record, const char* path, int32_t at, field_place& out );

	void fields_list ( const world::type_registry& types, const char* path, stock::list < stock::text >& out );

	void fields_list_inside ( const world::type_registry& types, const world::field_record& field, const stock::text& path, int32_t depth, stock::list < stock::text >& out );

	double fields_number ( const uint8_t* bytes, world::field_kind kind );

	void fields_store ( uint8_t* bytes, world::field_kind kind, double value );

	int32_t fields_named ( const field_place& place, const uint8_t* cell, uint32_t key );

	bool fields_get ( const world::world& in, world::entity one, const field_place& place, float& out );

	bool fields_set ( world::world& in, world::entity one, const field_place& place, float value );

	int32_t fields_bytes ( const field_place& place );

	bool fields_keep ( const world::world& in, world::entity one, const field_place& place, field_bits& out );

	bool fields_return ( world::world& in, world::entity one, const field_place& place, const field_bits& from );

}