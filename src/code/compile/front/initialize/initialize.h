#pragma once

#include "code/compile/front/unit/unit.h"

#define INITIALIZE_LOOP_ELEMENTS 8

namespace code {

	struct init_place {

		int32_t address = -1;
		int32_t symbol = -1;
		int64_t offset = 0;
		bit_span bits;
		bool keeps = false;

	};

	struct object_part {

		int64_t offset = 0;
		int32_t type = 0;
		int32_t base = -1;
		bit_span bits;
		bool empty = false;
		bool is_mutable = false;

	};

	shared_tables initialize_enter ( translation& t, const init_place& at, int32_t owner, int32_t base, int64_t offset );

	init_place initialize_at ( const init_place& base, int64_t offset );

	init_place initialize_field ( const init_place& base, const field& member );

	int32_t initialize_address ( translation& t, const init_place& at );

	void initialize_hold ( translation& t, const init_place& at, int32_t type, bool part );

	void initialize_local ( translation& t, int32_t address, int32_t type, int32_t place );

	void initialize_default ( translation& t, const init_place& at, int32_t type, int32_t place );

	void initialize_value ( translation& t, const init_place& at, int32_t type, int32_t place );

	void initialize_zero ( translation& t, const init_place& at, int32_t type, int64_t size );

	void initialize_fields ( translation& t, const init_place& at, int32_t record_index, int32_t first_field, bool zeroed, int32_t place );

	void initialize_fields_between ( translation& t, const init_place& at, int32_t record_index, int32_t first_field, int32_t end_field, bool zeroed, int32_t place );

	void initialize_member ( translation& t, const init_place& at, int32_t record_index, int32_t field_index, int32_t place );

	void initialize_from ( translation& t, const init_place& at, int32_t type, const operand& value, int32_t place );

	void initialize_write_long ( translation& t, int32_t type, const operand& value, uint8_t* bytes );

	void initialize_write_number ( translation& t, int32_t type, const operand& value, uint8_t* bytes );

	bool initialize_constant ( translation& t, const init_place& at, int32_t type, const operand& value, int32_t place );

	bool initialize_constant_reference ( translation& t, const init_place& at, int32_t type, const operand& value, int32_t place );

	bool initialize_reference_fits ( translation& t, int32_t type, const operand& value, int32_t place );

	int32_t initialize_reference ( translation& t, int32_t type, const operand& given, bool keeps, int32_t place );

	bool initialize_global_held ( translation& t, int32_t symbol, int32_t type, int32_t start, int32_t place );

	bool initialize_global ( translation& t, int32_t symbol, int32_t type, int32_t place );

	int32_t initialize_set_member ( const translation& t, int32_t record_index );

	bool initialize_needs_code ( translation& t, int32_t type );

	bool initialize_is_text ( translation& t, int32_t array, int32_t given );

	int32_t initialize_constructors ( translation& t, int32_t type );

	void initialize_vfptr ( translation& t, const init_place& at, int32_t type, bool complete );

	void initialize_virtual_bases ( translation& t, const init_place& at, int32_t record_index, int32_t place );

	void initialize_part ( translation& t, const init_place& at, int32_t type, int32_t place );

	void initialize_copy_part ( translation& t, int32_t to, const operand& from, int32_t type, int32_t place );

	bool initialize_in_place ( translation& t, int32_t to, const operand& from );

	void initialize_copy_as ( translation& t, int32_t to, const operand& from, int32_t type, bool part, int32_t place );

	void initialize_copy_vbases ( translation& t, int32_t to, const operand& source, int32_t record_index, int32_t place );

	void initialize_relocate ( translation& t, int32_t symbol, int64_t offset, int32_t target, int64_t addend = 0 );

	void initialize_inherited ( translation& t, const init_place& at, int32_t record_index, int32_t constructor, stock::list < operand >& arguments, int32_t place );

	bool initialize_copies ( translation& t, int32_t constructor );

	bool initialize_nearer ( translation& t, int32_t constructors, int32_t plain, const operand& value, bool allow_explicit, int32_t place );

	bool initialize_greedy ( translation& t, int32_t constructors, int32_t plain, const operand& value, bool allow_explicit, int32_t place );

	operand initialize_as_class ( translation& t, int32_t type, const operand& value, bool allow_explicit, int32_t place );

	bool initialize_one_value ( translation& t, operand& out );

	bool initialize_construct ( translation& t, int32_t address, int32_t type, stock::list < operand >& arguments, bool copying, int32_t place );

	bool initialize_braced_arguments ( translation& t, stock::list < operand >& out );

	bool initialize_copy_nontrivial ( translation& t, int32_t type );

	void initialize_copy ( translation& t, int32_t to, const operand& from, int32_t type, int32_t place );

	void initialize_copy_fields ( translation& t, int32_t to, const operand& source, int32_t record_index, int32_t place );

	int32_t initialize_part_type ( translation& t, const object_part& part, int32_t whole );

	void initialize_parts ( translation& t, int32_t record_index, stock::list < object_part >& parts, bool empties = false );

	void initialize_bases ( translation& t, const init_place& at, int32_t record_index, int32_t place );

	bool initialize_assign_nontrivial ( translation& t, int32_t type );

	void initialize_assign_members ( translation& t, const operand& target, const operand& source, int32_t record_index, int32_t place );

	void initialize_assign ( translation& t, const operand& to, const operand& from, int32_t type, int32_t place );

	int64_t initialize_text_length ( const translation& t, int32_t start );

	int64_t initialize_count ( translation& t, int32_t element );

	int64_t initialize_unsized_length ( translation& t, int32_t type );

}