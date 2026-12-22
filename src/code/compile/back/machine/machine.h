#pragma once

#include "stock/essentials/integers/integers.h"
#include "code/compile/middle/ir/ir.h"

#define MACHINE_RAX 0
#define MACHINE_RCX 1
#define MACHINE_RDX 2
#define MACHINE_RBX 3
#define MACHINE_RSP 4
#define MACHINE_RBP 5
#define MACHINE_RSI 6
#define MACHINE_RDI 7
#define MACHINE_R8 8
#define MACHINE_R9 9
#define MACHINE_R10 10
#define MACHINE_R11 11
#define MACHINE_R12 12
#define MACHINE_R13 13
#define MACHINE_R14 14
#define MACHINE_R15 15
#define MACHINE_XMM0 16
#define MACHINE_XMM4 20
#define MACHINE_XMM5 21
#define MACHINE_XMM6 22
#define MACHINE_XMM15 31
#define MACHINE_STACK_ALIGN 16
#define MACHINE_FIRST_VIRTUAL 32
#define MACHINE_SCRATCH_A MACHINE_R10
#define MACHINE_SCRATCH_B MACHINE_R11
#define MACHINE_FLOAT_SCRATCH_A MACHINE_XMM4
#define MACHINE_FLOAT_SCRATCH_B MACHINE_XMM5
#define MACHINE_VOLATILE_MASK 0x003F0F07u
#define MACHINE_SAVED_MASK 0xFFC0F0E8u
#define MACHINE_CC_O 0
#define MACHINE_CC_NO 1
#define MACHINE_CC_B 2
#define MACHINE_CC_AE 3
#define MACHINE_CC_E 4
#define MACHINE_CC_NE 5
#define MACHINE_CC_BE 6
#define MACHINE_CC_A 7
#define MACHINE_CC_S 8
#define MACHINE_CC_NS 9
#define MACHINE_CC_P 10
#define MACHINE_CC_NP 11
#define MACHINE_CC_L 12
#define MACHINE_CC_GE 13
#define MACHINE_CC_LE 14
#define MACHINE_CC_G 15
#define MACHINE_OP_COUNT 72
#define MACHINE_THREAD_BLOCKS 0x58

namespace code {

	enum class machine_kind : uint8_t {

		NONE,
		REGISTER,
		IMMEDIATE,
		MEMORY

	};

	enum class machine_op : uint8_t {

		NOP,
		MOV,
		MOVZX,
		MOVSX,
		LEA,
		ADD,
		SUB,
		AND,
		OR,
		XOR,
		CMP,
		TEST,
		IMUL,
		IMUL3,
		NEG,
		NOT,
		SHL,
		SHR,
		SAR,
		EXTEND_AX,
		IDIV,
		DIV,
		SETCC,
		CMOV,
		JCC,
		JMP,
		CALL,
		RET,
		PUSH,
		POP,
		MOVSS,
		MOVSD,
		MOVAPS,
		ADDSS,
		SUBSS,
		MULSS,
		DIVSS,
		SQRTSS,
		ADDSD,
		SUBSD,
		MULSD,
		DIVSD,
		SQRTSD,
		UCOMISS,
		UCOMISD,
		CVTSI2SS,
		CVTSI2SD,
		CVTTSS2SI,
		CVTTSD2SI,
		CVTSS2SD,
		CVTSD2SS,
		XORPS,
		ANDPS,
		MOVD,
		UD2,
		COPY,
		REP_MOVSB,
		REP_STOSB,
		PROBE,
		RAW,
		CMPXCHG,
		XADD,
		XCHG,
		PAUSE,
		MFENCE,
		GS_LOAD,
		ADD_SECREL,
		MUL_WIDE,
		IMUL_WIDE,
		BSR,
		BSF,
		BSWAP

	};

	struct machine_operand {

		machine_kind kind = machine_kind::NONE;
		uint8_t size = 0;
		uint8_t scale = 1;
		int32_t reg = -1;
		int32_t index = -1;
		int64_t value = 0;
		int32_t symbol = -1;
		int32_t slot = -1;
		int32_t incoming = -1;

	};

	struct machine_instruction {

		machine_op op = machine_op::NOP;
		uint8_t size = 8;
		uint8_t condition = 0;
		machine_operand a;
		machine_operand b;
		int32_t target = -1;
		int32_t unwind = -1;
		int32_t line = 0;
		uint32_t clobbers = 0;
		uint32_t reads = 0;

	};

	struct machine_block {

		stock::list < machine_instruction > code;
		int32_t source = -1;

	};

	struct machine_slot {

		int64_t size = 0;
		int32_t align = 1;
		int64_t offset = 0;

	};

	struct machine_function {

		stock::list < machine_block > blocks;
		stock::list < uint8_t > classes;
		stock::list < int32_t > hints;
		stock::list < machine_slot > slots;
		int32_t outgoing = 0;
		bool calls = false;
		int32_t parameters = 0;
		uint32_t saved = 0;
		int32_t spills = 0;
		bool guarded = false;
		int32_t cookie_slot = -1;
		int32_t exception_slot = -1;
		const ir_listing* listings = nullptr;

	};

	machine_operand machine_register ( int32_t reg, uint8_t size );

	machine_operand machine_immediate ( int64_t value, uint8_t size );

	machine_operand machine_memory ( int32_t base, int64_t displacement, uint8_t size );

	machine_operand machine_slot_memory ( int32_t slot, int64_t displacement, uint8_t size );

	machine_operand machine_symbol_memory ( int32_t symbol, int64_t displacement, uint8_t size );

	bool machine_is_float_register ( int32_t reg );

	bool machine_is_virtual ( int32_t reg );

	int32_t machine_new_register ( machine_function& into, bool is_float );

	machine_instruction& machine_add ( machine_function& into, int32_t block, machine_op op, uint8_t size, const machine_operand& a, const machine_operand& b );

	bool machine_fits_32 ( int64_t value );

	uint8_t machine_flip ( uint8_t condition );

	uint8_t machine_negate ( uint8_t condition );

	const char* machine_op_name ( machine_op op );

}