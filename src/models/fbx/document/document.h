#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"

#define FBX_FILE_MOST 1073741824ll
#define FBX_DEPTH_MOST 64
#define FBX_POOL_MOST 268435456
#define FBX_ELEMENTS_MOST 33554432
#define FBX_VERSION_LEAST 6000
#define FBX_VERSION_NUMBERED 7000
#define FBX_VERSION_MOST 7700
#define FBX_WIDE_VERSION 7500

namespace models {

	enum class fbx_kind : int32_t {

		NONE,
		WHOLE,
		REAL,
		TEXT,
		BYTES,
		WHOLES,
		REALS

	};

	struct fbx_value {

		fbx_kind kind = fbx_kind::NONE;
		int64_t whole = 0;
		double real = 0.0;
		int32_t from = 0;
		int32_t count = 0;

	};

	struct fbx_element {

		int32_t name_from = 0;
		int32_t name_size = 0;
		int32_t first_value = 0;
		int32_t value_count = 0;
		int32_t first_child = -1;
		int32_t last_child = -1;
		int32_t next = -1;

	};

	struct fbx_document {

		stock::list < fbx_element > elements;
		stock::list < fbx_value > values;
		stock::list < uint8_t > letters;
		stock::list < int64_t > wholes;
		stock::list < double > reals;
		int32_t version = 0;
		bool binary = false;

	};

	void fbx_document_start ( fbx_document& out );

	bool fbx_element_add ( fbx_document& into, int32_t parent, const char* name, int32_t size, int32_t& made );

	bool fbx_letters_add ( fbx_document& into, const void* from, int64_t size, int32_t& at );

	void fbx_value_add ( fbx_document& into, int32_t element, const fbx_value& value );

	bool fbx_is ( const fbx_document& from, int32_t element, const char* name );

	int32_t fbx_child ( const fbx_document& from, int32_t element, const char* name );

	int32_t fbx_sibling ( const fbx_document& from, int32_t element, const char* name );

	const fbx_value* fbx_value_of ( const fbx_document& from, int32_t element, int32_t index );

	int64_t fbx_whole_of ( const fbx_document& from, int32_t element, int32_t index, int64_t fallback );

	double fbx_real_of ( const fbx_document& from, int32_t element, int32_t index, double fallback );

	stock::text fbx_text_of ( const fbx_document& from, int32_t element, int32_t index );

	bool fbx_value_is ( const fbx_document& from, const fbx_value* value, const char* wanted );

	bool fbx_value_folded ( const fbx_document& from, const fbx_value* value, const char* wanted );

	const fbx_value* fbx_array_of ( const fbx_document& from, int32_t element, const char* name );

	int32_t fbx_array_count ( const fbx_value* array );

	double fbx_real_at ( const fbx_document& from, const fbx_value* array, int32_t at );

	int64_t fbx_whole_at ( const fbx_document& from, const fbx_value* array, int32_t at );

	int32_t fbx_property_in ( const fbx_document& from, int32_t properties, const char* name );

	stock::text fbx_object_named ( const fbx_document& from, int32_t element );

	int32_t fbx_version_of ( const fbx_document& from );

}