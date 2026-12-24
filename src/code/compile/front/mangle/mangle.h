#pragma once

#include "code/compile/front/unit/unit.h"

#define MANGLE_MOST_BACK 10

namespace code {

	enum class spelled_type : uint8_t {

		NEVER,
		PARTS,
		ALWAYS

	};

	struct mangle_state {

		stock::list < stock::text > names;
		stock::list < int32_t > types;

	};

	struct mangle_path {

		int32_t vbase = -1;
		int64_t offset = 0;
		int64_t at = 0;
		int32_t next = -1;
		stock::list < int32_t > path;

	};

	struct mangle_operator_code {

		const char* name;
		const char* code;

	};

	void mangle_number ( int64_t value, stock::writer& out );

	void mangle_piece ( mangle_state& state, const char* letters, int32_t size, stock::writer& out );

	bool mangle_operator ( const translation& t, mangle_state& state, int32_t name, stock::writer& out );

	void mangle_unit ( const translation& t, mangle_state& state, stock::writer& out );

	void mangle_scope ( translation& t, mangle_state& state, int32_t scope, stock::writer& out, int32_t place = -1 );

	void mangle_type_name ( translation& t, mangle_state& state, int32_t name, int32_t scope, int32_t place, int32_t ordinal, bool is_lambda, stock::writer& out );

	void mangle_owned ( translation& t, mangle_state& state, int32_t number, const lambda_owner& owner, stock::writer& out );

	void mangle_record_name ( translation& t, mangle_state& state, int32_t record_index, stock::writer& out );

	void mangle_template_id ( translation& t, int32_t template_index, int32_t name, const template_argument* arguments, int32_t count, stock::writer& out );

	spelled_type mangle_typed_value ( translation& t, int32_t template_index, int32_t index );

	void mangle_argument ( translation& t, mangle_state& state, const template_argument& argument, spelled_type typed, stock::writer& out );

	void mangle_qualifiers ( uint8_t qualifiers, stock::writer& out );

	void mangle_vector ( translation& t, mangle_state& state, const type_entry& shape, stock::writer& out );

	void mangle_type ( translation& t, mangle_state& state, int32_t type, stock::writer& out );

	void mangle_pointer ( uint8_t qualifiers, stock::writer& out );

	int32_t mangle_element ( const translation& t, int32_t type );

	void mangle_array ( translation& t, mangle_state& state, int32_t type, stock::writer& out );

	void mangle_pointee ( translation& t, mangle_state& state, int32_t type, stock::writer& out, bool wide = true );

	void mangle_function_type ( translation& t, mangle_state& state, int32_t function_type, const function* written, stock::writer& out );

	void mangle_parameter ( translation& t, mangle_state& state, int32_t type, stock::writer& out );

	void mangle_result ( translation& t, mangle_state& state, int32_t type, stock::writer& out );

	void mangle_access ( uint8_t access, bool is_static, bool is_virtual, stock::writer& out );

	bool mangle_starts_program ( const translation& t, int32_t function_index );

	bool mangle_plain ( const translation& t, int32_t function_index );

	void mangle_function_name ( translation& t, mangle_state& state, int32_t function_index, stock::writer& out );

	void mangle_function ( translation& t, int32_t function_index, stock::writer& out );

	void mangle_function_in ( translation& t, mangle_state& state, int32_t function_index, stock::writer& out );

	void mangle_object ( uint8_t qualifiers, stock::writer& out );

	void mangle_thunk ( translation& t, int32_t function_index, int32_t type, int64_t adjust, const hidden_reach& hidden, stock::writer& out );

	void mangle_variable_type ( translation& t, mangle_state& state, int32_t type, stock::writer& out );

	void mangle_variable ( translation& t, int32_t name, int32_t scope, int32_t type, bool member, uint8_t access, stock::writer& out );

	void mangle_variable_in ( translation& t, mangle_state& state, int32_t name, int32_t scope, int32_t type, bool member, uint8_t access, stock::writer& out );

	void mangle_kept ( translation& t, int32_t variable_index, stock::writer& out );

	void mangle_kept_guard ( translation& t, int32_t variable_index, int32_t number, stock::writer& out );

	void mangle_variable_template ( translation& t, int32_t template_index, const template_argument* arguments, int32_t count, int32_t type, stock::writer& out );

	void mangle_paths ( translation& t, int32_t record_index, bool vbtables, stock::list < mangle_path >& out );

	bool mangle_rebucket ( stock::list < mangle_path >& paths );

	void mangle_path_at ( translation& t, int32_t record_index, bool vbtables, int64_t location, stock::list < int32_t >& path );

	void mangle_table ( translation& t, int32_t record_index, int64_t location, const char* prefix, char kind, stock::writer& out );

	void mangle_class ( translation& t, int32_t record_index, stock::writer& out );

	void mangle_descriptor_name ( translation& t, int32_t type, stock::writer& out );

}