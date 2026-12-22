#pragma once
#include "code/compile/front/unit/unit.h"
#include "code/compile/front/initialize/initialize.h"

namespace code {

	struct member_init {

		int32_t name = -1;
		int32_t field = -1;
		int32_t record = -1;
		int32_t start = 0;
		int32_t place = 0;
		pack_expansion packs;
		int32_t element = 0;

	};

	void statements_construct ( translation& t, int32_t function_index );

	void construction_read ( translation& t, int32_t function_index, stock::list < member_init >& out );

	bool construction_read_one ( translation& t, int32_t record_index, int32_t open, member_init& out );

	void construction_check ( translation& t, int32_t record_index, const stock::list < member_init >& given );

	bool construction_hands_off ( translation& t, int32_t record_index, const stock::list < member_init >& given );

	bool construction_arguments ( translation& t, int32_t type, const member_init& given, stock::list < operand >& out );

	void construction_apply ( translation& t, const init_place& at, int32_t type, const member_init& given );

	void construction_base ( translation& t, const init_place& at, int32_t base, const stock::list < member_init >& given, int32_t place );

	void construction_field ( translation& t, const init_place& at, int32_t record_index, int32_t field_index, const stock::list < member_init >& given, int32_t place );

	bool construction_anonymous ( translation& t, const init_place& at, int32_t record_index, int32_t holder, const stock::list < member_init >& given, int32_t place );

}