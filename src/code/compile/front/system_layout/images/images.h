#pragma once

#include "code/compile/front/system_layout/tables/tables.h"
#include "code/compile/front/unit/unit.h"

#define IMAGES_PURE "__cxa_pure_virtual"

namespace code {

	enum class image_home : uint8_t {

		LOCAL,
		SHARED,
		HERE,
		ELSEWHERE

	};

	int32_t images_key ( const translation& t, int32_t record_index );

	image_home images_home ( const translation& t, int32_t record_index );

	int32_t images_symbol ( translation& t, int32_t record_index, const stock::writer& name, const char* shown );

	int32_t images_table ( translation& t, int32_t record_index );

	int32_t images_pointers ( translation& t, int32_t record_index );

	int32_t images_building ( translation& t, int32_t record_index, int32_t base, int64_t start, table_group& group );

	bool images_define ( translation& t, int32_t record_index, int32_t symbol, int64_t size );

	void images_write ( translation& t, int32_t symbol, const table_group& group );

	void images_number ( translation& t, int32_t symbol, int64_t at, int64_t value );

	void images_aim ( translation& t, int32_t symbol, int64_t at, int32_t target, int64_t addend );

	int32_t images_target ( translation& t, const table_item& item );

	int32_t images_outside ( translation& t, const char* name, ir_symbol_kind kind );

	void images_keep ( translation& t, int32_t function_index );

	void images_finish ( translation& t );

}