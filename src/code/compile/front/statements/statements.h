#pragma once

#include "code/compile/front/unit/unit.h"
#include "code/compile/front/declarations/declarations.h"
#include "code/compile/front/initialize/initialize.h"

namespace code {

	void statements_function ( translation& t, int32_t function_index );

	void statements_base_part ( translation& t, const init_place& inner, int32_t base, const stock::list < int32_t >& names, const stock::list < int32_t >& starts, const stock::list < int32_t >& places, int32_t place );

	void statements_construct ( translation& t, int32_t function_index );

	int32_t statements_begin ( translation& t, int32_t function_index, int32_t outer );

	void statements_end ( translation& t );

	int32_t statements_label ( translation& t, int32_t name, int32_t place, bool defining );

	void statements_goto ( translation& t, int32_t name, int32_t place );

	int32_t statements_shared_depth ( const stock::list < cleanup_entry >& a, const stock::list < cleanup_entry >& b );

	void statements_leave ( translation& t, int32_t value, int32_t mark, int32_t skip, int32_t place );

	void statements_lambda ( translation& t, int32_t function_index, int32_t record_index, stock::list < int32_t >& captures, int32_t capture_default );

	void statements_block ( translation& t );

	void statements_one ( translation& t );

	bool statements_starts_declaration ( translation& t );

	void statements_declaration ( translation& t );

	bool statements_variable ( translation& t, const declarator& named, int32_t& made );

	int32_t statements_local ( translation& t, int32_t name, int32_t type, int32_t place );

	int32_t statements_adopt ( translation& t, int32_t name, int32_t type, const operand& value, int32_t place );

	int32_t statements_bind_reference ( translation& t, int32_t name, int32_t type, const operand& value, int32_t place );

	void statements_structured ( translation& t, bool by_reference, const operand* given, int32_t place );

	void statements_bind_tuple ( translation& t, const stock::list < int32_t >& names, const stock::list < int32_t >& places, const operand& whole, int32_t place );

	bool statements_condition ( translation& t, int32_t& value, int32_t& known );

	operand statements_condition_value ( translation& t, bool init );

	void statements_if ( translation& t );

	void statements_while ( translation& t );

	void statements_do ( translation& t );

	void statements_for ( translation& t );

	void statements_range_for ( translation& t, int32_t declaration, int32_t colon, int32_t close );

	void statements_switch ( translation& t );

	void statements_case ( translation& t );

	void statements_return ( translation& t );

	void statements_loop_body ( translation& t, int32_t exit, int32_t step );

	void statements_loop_body_at ( translation& t, int32_t exit, int32_t step, int32_t break_depth, int32_t continue_depth );

	void statements_declare_from ( translation& t, int32_t declaration, const operand& value );

	int32_t statements_std_template ( translation& t, const char* name );

}