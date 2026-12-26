#pragma once

#include "code/compile/back/arm64/arm_rules/arm_rules.h"
#include "code/compile/back/encode/encode.h"

#define ARM_ENCODE_BRANCH 2
#define ARM_ENCODE_PAGE 3
#define ARM_ENCODE_PAGE_ADD 4
#define ARM_ENCODE_PAGE_LOAD 5
#define ARM_ENCODE_THREAD_HIGH 6
#define ARM_ENCODE_THREAD_LOW 7
#define ARM_ENCODE_BRANCH_SHORT 8
#define ARM_ENCODE_BRANCH_TEST 9
#define ARM_ENCODE_NEAR 10
#define ARM_ENCODE_THREAD_LOAD 11
#define ARM_ENCODE_SLOT_PAGE 12
#define ARM_ENCODE_SLOT_LOAD 13
#define ARM_ENCODE_THREAD_PAGE 14
#define ARM_ENCODE_THREAD_SLOT 15
#define ARM_ENCODE_SWAP 0
#define ARM_ENCODE_CHANGE 1
#define ARM_ENCODE_COMPARE 2
#define ARM_ENCODE_SCALE 0x1F
#define ARM_ENCODE_SLOT 0x80
#define ARM_ENCODE_SIGNED_INDEX 0x40
#define ARM_ENCODE_UNSIGNED_INDEX 0x80
#define ARM_ENCODE_WIDE 0x80000000u
#define ARM_ENCODE_DOUBLE 0x00400000u
#define ARM_ENCODE_FIRST_ZERO 0x000003E0u
#define ARM_ENCODE_SECOND_ZERO 0x001F0000u
#define ARM_ENCODE_THIRD_ZERO 0x00007C00u
#define ARM_ENCODE_INTO_ZERO 0x0000001Fu
#define ARM_ENCODE_THREAD_BLOCK 0x58

#define ARM_ADD 0x0B000000u
#define ARM_ADDS 0x2B000000u
#define ARM_SUB 0x4B000000u
#define ARM_SUBS 0x6B000000u
#define ARM_ADD_EXTENDED 0x0B200000u
#define ARM_SUBS_EXTENDED 0x6B200000u
#define ARM_ADD_NUMBER 0x11000000u
#define ARM_ADDS_NUMBER 0x31000000u
#define ARM_SUB_NUMBER 0x51000000u
#define ARM_SUBS_NUMBER 0x71000000u
#define ARM_AND 0x0A000000u
#define ARM_ORR 0x2A000000u
#define ARM_EOR 0x4A000000u
#define ARM_ANDS 0x6A000000u
#define ARM_INVERT 0x00200000u
#define ARM_AND_NUMBER 0x12000000u
#define ARM_ORR_NUMBER 0x32000000u
#define ARM_EOR_NUMBER 0x52000000u
#define ARM_ANDS_NUMBER 0x72000000u
#define ARM_BITS_UNSIGNED 0x53000000u
#define ARM_BITS_SIGNED 0x13000000u
#define ARM_BITS_NUMBER 0x00400000u
#define ARM_EXTRACT 0x13800000u
#define ARM_SHIFT_LEFT 0x1AC02000u
#define ARM_SHIFT_RIGHT 0x1AC02400u
#define ARM_SHIFT_SIGNED 0x1AC02800u
#define ARM_SHIFT_AROUND 0x1AC02C00u
#define ARM_DIVIDE_UNSIGNED 0x1AC00800u
#define ARM_DIVIDE_SIGNED 0x1AC00C00u
#define ARM_MULTIPLY_ADD 0x1B000000u
#define ARM_MULTIPLY_SUB 0x1B008000u
#define ARM_MULTIPLY_LONG_SIGNED 0x9B200000u
#define ARM_MULTIPLY_LONG_UNSIGNED 0x9BA00000u
#define ARM_MULTIPLY_HIGH_SIGNED 0x9B407C00u
#define ARM_MULTIPLY_HIGH_UNSIGNED 0x9BC07C00u
#define ARM_CHOOSE 0x1A800000u
#define ARM_CHOOSE_NEXT 0x1A800400u
#define ARM_COUNT_ZEROS 0x5AC01000u
#define ARM_REVERSE_BITS 0x5AC00000u
#define ARM_REVERSE_BYTES 0x5AC00800u
#define ARM_REVERSE_BYTES_WIDE 0xDAC00C00u
#define ARM_REVERSE_HALVES 0x5AC00400u
#define ARM_FADD 0x1E202800u
#define ARM_FSUB 0x1E203800u
#define ARM_FMUL 0x1E200800u
#define ARM_FDIV 0x1E201800u
#define ARM_FMOVE 0x1E204000u
#define ARM_FABSOLUTE 0x1E20C000u
#define ARM_FNEGATE 0x1E214000u
#define ARM_FROOT 0x1E21C000u
#define ARM_FWIDEN 0x1E22C000u
#define ARM_FNARROW 0x1E624000u
#define ARM_FCOMPARE 0x1E202000u
#define ARM_FCOMPARE_ZERO 0x1E202008u
#define ARM_FCHOOSE 0x1E200C00u
#define ARM_FFROM_SIGNED 0x1E220000u
#define ARM_FFROM_UNSIGNED 0x1E230000u
#define ARM_FTO_SIGNED 0x1E380000u
#define ARM_FTO_UNSIGNED 0x1E390000u
#define ARM_FTAKE_SHORT 0x1E270000u
#define ARM_FGIVE_SHORT 0x1E260000u
#define ARM_FTAKE_WIDE 0x9E670000u
#define ARM_FGIVE_WIDE 0x9E660000u
#define ARM_FNUMBER 0x1E201000u
#define ARM_VMOVE 0x4EA01C00u
#define ARM_VZERO 0x6F00E400u
#define ARM_COUNT_BITS 0x0E205800u
#define ARM_ADD_ACROSS 0x0E31B800u
#define ARM_TAKE_BYTE 0x0E013C00u
#define ARM_LOAD_NUMBER 0x39400000u
#define ARM_STORE_NUMBER 0x39000000u
#define ARM_LOAD_NEAR 0x38400000u
#define ARM_STORE_NEAR 0x38000000u
#define ARM_LOAD_INDEXED 0x38600800u
#define ARM_STORE_INDEXED 0x38200800u
#define ARM_LANE_REGISTER 0x04000000u
#define ARM_PAGE 0x90000000u
#define ARM_BRANCH 0x14000000u
#define ARM_BRANCH_LINK 0x94000000u
#define ARM_BRANCH_TO 0xD61F0000u
#define ARM_CALL_TO 0xD63F0000u
#define ARM_RETURN 0xD65F03C0u
#define ARM_BRANCH_IF 0x54000000u
#define ARM_BRANCH_ZERO 0x34000000u
#define ARM_BRANCH_BIT 0x36000000u
#define ARM_THREAD_POINTER 0xD53BD040u
#define ARM_BARRIER 0xD5033BBFu
#define ARM_YIELD 0xD503203Fu
#define ARM_NOTHING 0xD503201Fu
#define ARM_FAST_FAIL 0xD43E0060u
#define ARM_BREAK 0xD4200000u
#define ARM_NUMBER_ZEROED 0x52800000u
#define ARM_NUMBER_INVERTED 0x12800000u
#define ARM_NUMBER_KEPT 0x72800000u
#define ARM_LOAD_EXCLUSIVE 0x085FFC00u
#define ARM_STORE_EXCLUSIVE 0x0800FC00u
#define ARM_LOAD_ACQUIRE 0x08DFFC00u
#define ARM_STORE_RELEASE 0x089FFC00u

namespace code {

	void arm_encode_word ( encode_output& out, uint32_t word );

	uint32_t arm_encode_field ( int32_t reg );

	void arm_encode_symbol ( encode_output& out, uint8_t kind, int32_t symbol, int64_t addend );

	void arm_encode_aim ( encode_output& out, uint8_t kind, int32_t label );

	int32_t arm_encode_steps ( uint64_t value, uint8_t width );

	void arm_encode_number ( encode_output& out, int32_t reg, uint64_t value, uint8_t width );

	bool arm_encode_logical ( uint64_t value, uint8_t width, uint32_t& field );

	bool arm_encode_is_sum ( int64_t value );

	bool arm_encode_is_real ( uint64_t bits, uint8_t size, uint32_t& field );

	void arm_encode_real ( encode_output& out, int32_t reg, uint64_t bits, uint8_t size );

	void arm_encode_sum ( encode_output& out, int32_t to, int32_t from, int64_t offset, int32_t scratch );

	int32_t arm_encode_log ( uint8_t size );

	uint32_t arm_encode_access ( uint32_t word, uint8_t size, int32_t reg, int32_t base );

	bool arm_encode_reaches ( int64_t offset, uint8_t size );

	bool arm_encode_memory ( encode_output& out, uint32_t plain, uint32_t near, uint32_t indexed, uint8_t size, int32_t reg, const machine_operand& at );

	void arm_encode_slot ( encode_output& out, int32_t to, int32_t symbol, bool thread );

	bool arm_encode_address ( encode_output& out, int32_t to, const machine_operand& at );

	void arm_encode_move ( encode_output& out, int32_t to, int32_t from, uint8_t size );

	void arm_encode_form ( encode_output& out, const machine_instruction& one );

	void arm_encode_atomic ( encode_output& out, const machine_instruction& one );

	void arm_encode_loop ( encode_output& out, bool copies );

	void arm_encode_jump ( encode_output& out, const machine_instruction& one, bool short_jump );

	bool arm_encode_one ( encode_output& out, const machine_instruction& one, bool short_jump );

}