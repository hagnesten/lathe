#pragma once

#include "code/compile/front/unit/unit.h"

namespace code {

	ir_function* lower_function ( translation& t );

	void lower_at ( translation& t, int32_t place );

	int32_t lower_homes ( translation& t );

	void lower_home ( translation& t, int32_t name, int32_t type, int32_t address, int32_t place, bool parameter );

	void lower_close_homes ( translation& t, int32_t before, int32_t first, int32_t last );

	bool lower_live ( const translation& t );

	ir_type lower_type ( const translation& t, int32_t type );

	int32_t lower_add ( translation& t, ir_op op, ir_type type, int32_t a = -1, int32_t b = -1, int32_t c = -1 );

	int32_t lower_constant ( translation& t, ir_type type, int64_t number );

	int32_t lower_real ( translation& t, ir_type type, double value );

	int32_t lower_symbol ( translation& t, int32_t symbol );

	int32_t lower_thread_address ( translation& t, int32_t symbol, int32_t index_symbol );

	int32_t lower_slot ( translation& t, int64_t size, int32_t align );

	void lower_align_slot ( translation& t, int32_t slot, int32_t align );

	int32_t lower_flag ( translation& t, ir_type type = ir_type::I8 );

	bool lower_place_slot ( translation& t, int32_t slot, int32_t address, int64_t room );

	int32_t lower_load ( translation& t, ir_type type, int32_t address );

	void lower_volatile ( translation& t, int32_t value );

	void lower_ordered ( translation& t, int32_t value );

	void lower_store_ordered ( translation& t, int32_t address, int32_t value );

	void lower_store ( translation& t, int32_t address, int32_t value );

	void lower_copy ( translation& t, int32_t to, int32_t from, int64_t size );

	void lower_copy_range ( translation& t, int32_t to, int32_t from, int64_t first, int64_t end );

	void lower_zero ( translation& t, int32_t to, int64_t size );

	int32_t lower_offset ( translation& t, int32_t address, int64_t offset );

	int32_t lower_call ( translation& t, ir_type result, int32_t callee, int32_t symbol, const int32_t* arguments, int32_t count );

	int32_t lower_block ( translation& t );

	void lower_enter ( translation& t, int32_t block );

	int32_t lower_here ( translation& t );

	void lower_jump ( translation& t, int32_t block );

	void lower_branch ( translation& t, int32_t condition, int32_t yes, int32_t no );

	void lower_return ( translation& t, int32_t value );

	int32_t lower_phi ( translation& t, ir_type type );

	void lower_phi_add ( translation& t, int32_t phi, int32_t block, int32_t value );

	bool lower_open ( translation& t );

}