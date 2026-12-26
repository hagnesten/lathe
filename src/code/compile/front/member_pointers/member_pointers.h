#pragma once
#include "code/compile/front/initialize/initialize.h"
#include "code/compile/front/mangle/mangle.h"

namespace code {

	enum class member_shape : uint8_t {

		SINGLE,
		SEVERAL,
		SHARED,
		UNKNOWN

	};

	struct member_parts {

		int32_t first = -1;
		int32_t adjust = -1;
		int32_t table = -1;

	};

	member_shape member_pointers_shape ( const translation& t, int32_t type );
	bool member_pointers_calls ( const translation& t, int32_t type );
	bool member_pointers_known ( translation& t, int32_t type, int32_t place );
	ir_type member_pointers_ir ( const translation& t, int32_t type );
	int64_t member_pointers_table_start ( const translation& t, int32_t record_index );
	int64_t member_pointers_pack ( const translation& t, int64_t adjust, int64_t table );
	int64_t member_pointers_adjust ( const translation& t, int64_t packed );
	int64_t member_pointers_table ( const translation& t, int64_t packed );

	ir_type member_pointers_width ( const translation& t );

	bool member_pointers_doubled ( const translation& t );

	int64_t member_pointers_entry_word ( const translation& t, int32_t symbol );

	int32_t member_pointers_aimed ( const translation& t, int32_t record_index, int64_t adjust, int64_t slot );

	void member_pointers_read ( translation& t, int32_t type, const uint8_t* bytes, int32_t symbol, int64_t& number, int32_t& global );

	void member_pointers_settle ( translation& t );

	operand member_pointers_null ( const translation& t, int32_t type );
	bool member_pointers_null_zero ( const translation& t, int32_t type );
	void member_pointers_store_nulls ( translation& t, const init_place& at, int32_t type, int64_t size );

	bool member_pointers_name ( translation& t, operand& out );
	operand member_pointers_field ( translation& t, int32_t field_index, int32_t place );
	operand member_pointers_function ( translation& t, int32_t function_index, int32_t place );
	void member_pointers_entry_name ( translation& t, mangle_state& state, int32_t function_index, int64_t offset, stock::writer& out );

	int32_t member_pointers_entry ( translation& t, int32_t function_index, int64_t slot );
	void member_pointers_emit_entry ( translation& t, int32_t function_index );

	int32_t member_pointers_materialize ( translation& t, const operand& from );
	member_parts member_pointers_split ( translation& t, const operand& from );
	int32_t member_pointers_join ( translation& t, int32_t type, const member_parts& parts );
	int32_t member_pointers_holds ( translation& t, const operand& from );

	int32_t member_pointers_rank ( translation& t, int32_t from, int32_t to );
	operand member_pointers_convert ( translation& t, const operand& from, int32_t to, bool cast, int32_t place );
	int32_t member_pointers_table_moved ( translation& t, int32_t table, int32_t from, int32_t to );
	operand member_pointers_compare ( translation& t, bool equal, const operand& left, const operand& right, int32_t place );

	operand member_pointers_apply ( translation& t, const operand& given, const operand& member, bool arrow, int32_t place );
	int32_t member_pointers_called ( translation& t, int32_t object, int32_t first, int32_t marked );

	int32_t member_pointers_object ( translation& t, int32_t address, int32_t holder, const member_parts& parts );
	operand member_pointers_call ( translation& t, const operand& bound, stock::list < operand >& arguments, int32_t place );

}