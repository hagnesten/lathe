#pragma once

#include "code/compile/front/passing/passing.h"

#define CALLS_SHARED_BODY ".body"

namespace code {

	operand calls_self ( int32_t object, int32_t object_type, bool lvalue, int32_t place );

	operand calls_invoke ( translation& t, const operand& callee, stock::list < operand >& arguments, int32_t place );

	int32_t calls_resolve ( translation& t, const operand& callee, stock::list < operand >& arguments, int32_t place );

	int32_t calls_forward ( translation& t, int32_t callee, int32_t symbol, int32_t self, int32_t hidden, int32_t sret );

	int32_t calls_vtable ( translation& t, int32_t record_index );

	void calls_store_vfptr ( translation& t, int32_t address, int32_t type );

	operand calls_function ( translation& t, int32_t function_index, int32_t object, int32_t object_type, stock::list < operand >& arguments, int32_t place );

	operand calls_object ( translation& t, const operand& object, const char* name, stock::list < operand >& arguments, int32_t place );

	operand calls_through ( translation& t, int32_t function_type, int32_t object, int32_t callee, stock::list < operand >& arguments, int32_t place );

	int64_t calls_argument_bytes ( translation& t, int32_t function_type );

	bool calls_only_floats ( translation& t, int32_t type );

	void calls_check_vector ( translation& t, int32_t function_type, bool member, int32_t place );

	bool calls_returns_twice ( const translation& t, int32_t symbol );

	operand calls_emit ( translation& t, int32_t function_type, bool member, int32_t this_value, int32_t callee_value, int32_t symbol, stock::list < operand >& arguments, int32_t hidden, int32_t place );

	int32_t calls_table_address ( translation& t, int32_t address, int32_t record_index, int32_t k );

	bool calls_has_vbases ( const translation& t, int32_t function_index );

	int64_t calls_this_offset ( const translation& t, int32_t function_index );

	void calls_pass_rest ( translation& t, passing_call& call, const operand& given, bool open, int32_t place );

	bool calls_bind ( translation& t, int32_t function_index, const operand& given, operand& out, int32_t place );

	int32_t calls_pass ( translation& t, const operand& given, int32_t type, int32_t place );

	operand calls_braced ( translation& t, const operand& value, int32_t type, int32_t place );

	operand calls_default ( translation& t, int32_t function_index, int32_t index, int32_t place );

	bool calls_settle ( translation& t, int32_t function_index, int32_t place );

	int32_t calls_imported ( translation& t, int32_t symbol );

	int32_t calls_symbol ( translation& t, int32_t function_index, int32_t place = -1 );

	bool calls_has_body ( const translation& t, int32_t function_index );

	void calls_ask ( translation& t, int32_t function_index, int32_t place );

	void calls_need ( translation& t, int32_t function_index, int32_t place );

	void calls_request ( translation& t, int32_t function_index, int32_t place );

	void calls_mangle ( translation& t, int32_t function_index, stock::writer& out );

	bool calls_twice_named ( const translation& t, int32_t function_index );

	void calls_link_name ( translation& t, int32_t function_index, stock::writer& out );

	int32_t calls_named ( translation& t, const operand& overloads, int32_t symbol, int32_t function_type );

	void calls_parameters ( const translation& t, int32_t function_type, stock::list < operand >& out );

	int32_t calls_type ( translation& t, int32_t function_index );
	bool calls_fits ( translation& t, int32_t function_index, int32_t function_type );
	int32_t calls_matching ( translation& t, const operand& overloads, int32_t function_type );

	operand calls_only ( translation& t, const operand& overloads );

	operand calls_pointer ( translation& t, int32_t function_index );

	bool calls_is_member ( const translation& t, int32_t function_index );

}