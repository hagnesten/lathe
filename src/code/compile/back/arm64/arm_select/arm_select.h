#pragma once

#include "code/compile/back/select/select.h"
#include "code/compile/back/arm64/arm_encode/arm_encode.h"

#define ARM_SELECT_ZERO -2
#define ARM_SELECT_MOST_MOVED 256
#define ARM_SELECT_LOOP_STEP 32
#define ARM_SELECT_REST_INTEGERS 64
#define ARM_SELECT_REST_FLOATS 128

namespace code {

	machine_instruction& arm_select_form ( select_state& s, uint32_t word, int32_t made, int32_t left, int32_t right = -1, int32_t third = -1 );

	int32_t arm_select_made ( select_state& s, uint32_t word, int32_t left, int32_t right = -1, int32_t third = -1 );

	uint32_t arm_select_wide ( uint32_t word, uint8_t width );

	uint32_t arm_select_double ( uint32_t word, uint8_t size );

	uint32_t arm_select_bits ( bool is_signed, uint8_t width, int32_t first, int32_t last );

	int64_t arm_select_number_of ( const ir_instruction& one );

	bool arm_select_number ( const select_state& s, int32_t value, int64_t& number );

	int32_t arm_select_loaded ( select_state& s, uint64_t number, uint8_t width );

	int32_t arm_select_register ( select_state& s, int32_t value );

	int32_t arm_select_given ( select_state& s, int32_t value );

	int32_t arm_select_extended ( select_state& s, int32_t value, bool is_signed );

	void arm_select_copy ( select_state& s, int32_t made, int32_t from, uint8_t size );

	void arm_select_jump ( select_state& s, int32_t to );

	void arm_select_jump_if ( select_state& s, uint8_t condition, int32_t to );

	void arm_select_jump_on ( select_state& s, int32_t reg, uint8_t size, int32_t bit, uint8_t condition, int32_t to );

	machine_operand arm_select_memory ( select_state& s, int32_t address, uint8_t size );

	machine_operand arm_select_moved ( select_state& s, const machine_operand& from, int64_t offset, uint8_t size );

	uint8_t arm_select_condition ( ir_op op );

	uint8_t arm_select_flags ( select_state& s, const ir_instruction& one );

	uint8_t arm_select_flag_of ( select_state& s, int32_t value );

	void arm_select_branch ( select_state& s, const ir_instruction& one );

	bool arm_select_test ( select_state& s, const ir_instruction& condition, int32_t yes, int32_t no );

	bool arm_select_is_shift ( const ir_function& from, const ir_instruction& one );

	void arm_select_sum ( select_state& s, const ir_instruction& one, int32_t made );

	void arm_select_multiply ( select_state& s, const ir_instruction& one, int32_t made );

	void arm_select_shift ( select_state& s, const ir_instruction& one, int32_t made );

	void arm_select_extend ( select_state& s, const ir_instruction& one, int32_t made );

	void arm_select_real ( select_state& s, const ir_instruction& one, int32_t made );

	void arm_select_choose ( select_state& s, const ir_instruction& one, int32_t made );

	void arm_select_bits_of ( select_state& s, const ir_instruction& one, int32_t made );

	void arm_select_copy_memory ( select_state& s, const ir_instruction& one );

	void arm_select_zero_memory ( select_state& s, const ir_instruction& one );

	void arm_select_call ( select_state& s, int32_t value );

	void arm_select_returned ( select_state& s, uint16_t flags, int32_t address, bool returning, uint64_t& reads );

	void arm_select_return ( select_state& s, const ir_instruction& one );

	void arm_select_listing ( select_state& s, const ir_instruction& one );

	void arm_select_thread ( select_state& s, const ir_instruction& one, int32_t made );

	void arm_select_instruction ( select_state& s, int32_t value );

	void arm_select_arguments ( select_state& s );

	void arm_select_rest ( select_state& s, const machine_places& named );

	void arm_select_landing ( select_state& s );

	bool arm_select_near ( const select_state& s, int32_t value, const ir_instruction& user );

	void arm_select_addresses ( select_state& s );

	void arm_select_combine ( select_state& s );

	void arm_select_loads ( select_state& s );

}