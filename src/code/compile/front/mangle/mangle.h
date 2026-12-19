#pragma once

#include "code/compile/front/unit/unit.h"

#define MANGLE_MOST_BACK 10

namespace code {

	struct mangle_state {

		stock::list < stock::text > names;
		stock::list < int32_t > types;

	};

	struct mangle_operator_code {

		const char* name;
		const char* code;

	};

	void mangle_number ( int64_t value, stock::writer& out );

	void mangle_piece ( mangle_state& state, const char* letters, int32_t size, stock::writer& out );

	bool mangle_operator ( const translation& t, int32_t name, stock::writer& out );

	void mangle_scope ( translation& t, mangle_state& state, int32_t scope, stock::writer& out );

	void mangle_record_name ( translation& t, mangle_state& state, int32_t record_index, stock::writer& out );

	void mangle_template_id ( translation& t, int32_t name, const template_argument* arguments, int32_t count, stock::writer& out );

	void mangle_argument ( translation& t, mangle_state& state, const template_argument& argument, stock::writer& out );

	void mangle_qualifiers ( uint8_t qualifiers, stock::writer& out );

	void mangle_type ( translation& t, mangle_state& state, int32_t type, stock::writer& out );

	void mangle_pointee ( translation& t, mangle_state& state, int32_t type, stock::writer& out );

	void mangle_function_type ( translation& t, mangle_state& state, int32_t function_type, bool structor, stock::writer& out );

	void mangle_parameter ( translation& t, mangle_state& state, int32_t type, stock::writer& out );

	void mangle_result ( translation& t, mangle_state& state, int32_t type, stock::writer& out );

	void mangle_access ( uint8_t access, bool is_static, bool is_virtual, stock::writer& out );

	bool mangle_plain ( const translation& t, int32_t function_index );

	void mangle_function_name ( translation& t, mangle_state& state, int32_t function_index, stock::writer& out );

	void mangle_function ( translation& t, int32_t function_index, stock::writer& out );

	void mangle_thunk ( translation& t, int32_t function_index, int64_t adjust, stock::writer& out );

	void mangle_variable ( translation& t, int32_t name, int32_t scope, int32_t type, bool member, uint8_t access, stock::writer& out );

	void mangle_variable_template ( translation& t, int32_t template_index, const template_argument* arguments, int32_t count, int32_t type, stock::writer& out );

	void mangle_table ( translation& t, int32_t record_index, int32_t holder, char kind, stock::writer& out );

}