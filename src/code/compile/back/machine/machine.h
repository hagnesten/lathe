#pragma once

#include "stock/essentials/integers/integers.h"
#include "code/compile/middle/ir/ir.h"
#include "os/process/machine/machine.h"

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
#define MACHINE_XMM6 22
#define MACHINE_XMM15 31
#define MACHINE_STACK_ALIGN 16
#define MACHINE_FIRST_VIRTUAL 64
#define MACHINE_INTEGER_POOL 26
#define MACHINE_FLOAT_POOL 32
#define MACHINE_MOST_INTEGERS 8
#define MACHINE_TAKES_A 0x01
#define MACHINE_GIVES_A 0x02
#define MACHINE_TAKES_B 0x04
#define MACHINE_CLEARS 0x08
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
#define MACHINE_OP_COUNT 94
#define MACHINE_ABOVE_OUTGOING -2
#define MACHINE_NOT_INCOMING -1
#define MACHINE_THREAD_BLOCKS 0x58
#define MACHINE_GENERAL 0
#define MACHINE_SCALAR 1
#define MACHINE_LANES 2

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
		MINSS,
		MAXSS,
		MINSD,
		MAXSD,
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
		FS_LOAD,
		ADD_SECREL,
		MUL_WIDE,
		IMUL_WIDE,
		BSR,
		BSF,
		BSWAP,
		MOVUPS,
		LANES,
		ARM_NUMBER,
		ARM_REAL,
		ARM_ADDRESS,
		ARM_LOAD,
		ARM_LOAD_SIGNED,
		ARM_LOAD_FIRST,
		ARM_STORE,
		ARM_STORE_LAST,
		ARM_FORM,
		ARM_FORM_KEEP,
		ARM_FORM_TAKES,
		ARM_ATOMIC,
		ARM_THREAD,
		ARM_COPY_LOOP,
		ARM_ZERO_LOOP

	};

	struct machine_trait {

		const char* name = "";
		uint16_t roles = 0;

	};

	extern const machine_trait machine_traits [ MACHINE_OP_COUNT ];

	struct machine_operand {

		machine_kind kind = machine_kind::NONE;
		uint8_t size = 0;
		uint8_t scale = 1;
		int32_t reg = -1;
		int32_t index = -1;
		int64_t value = 0;
		int32_t symbol = -1;
		int32_t slot = -1;
		int64_t incoming = MACHINE_NOT_INCOMING;

	};

	struct machine_instruction {

		machine_op op = machine_op::NOP;
		uint8_t size = 8;
		uint8_t condition = 0;
		machine_operand a;
		machine_operand b;
		int32_t target = -1;
		int32_t unwind = -1;
		int32_t pad = -1;
		int32_t place = -1;
		uint64_t clobbers = 0;
		uint64_t reads = 0;
		bool steady = false;

	};

	struct machine_block {

		stock::list < machine_instruction > code;
		int32_t source = -1;
		int32_t guard = -1;

	};

	struct machine_slot {

		int64_t size = 0;
		int32_t align = 1;
		int64_t offset = 0;

	};

	struct machine_rules {

		int32_t integers [ MACHINE_MOST_INTEGERS ];
		int32_t integer_count;
		int32_t float_count;
		bool by_position;
		int32_t shadow;
		uint64_t volatiles;
		uint64_t saved;
		int32_t integer_pool_count;
		int32_t integer_pool [ MACHINE_INTEGER_POOL ];
		int32_t float_pool_count;
		int32_t float_pool [ MACHINE_FLOAT_POOL ];
		os::processor_kind processor;
		int32_t stack;
		int32_t frame;
		int32_t first_float;
		uint64_t pooled;
		uint64_t halved;

	};

	machine_rules machine_rules_of ( os::system_kind system, os::processor_kind processor = os::processor_kind::X64 );

	struct machine_places {

		int32_t given = 0;
		int32_t integers = 0;
		int32_t floats = 0;
		int32_t stacked = 0;

	};

	struct machine_function {

		stock::list < machine_block > blocks;
		stock::list < uint8_t > classes;
		stock::list < machine_slot > slots;
		stock::list < int32_t > homes;
		machine_rules rules = machine_rules_of ( os::system_kind::WINDOWS );
		int64_t outgoing = 0;
		bool calls = false;
		int32_t parameters = 0;
		int32_t place = -1;
		uint64_t saved = 0;
		bool guarded = false;
		bool saves_all = false;
		int32_t cookie_slot = -1;
		int32_t exception_slot = -1;
		bool based = false;
		bool takes_stack = false;
		bool merges = false;
		bool homed = false;
		bool coded = false;
		const ir_listing* listings = nullptr;

	};

	int32_t machine_next_place ( const machine_rules& rules, machine_places& used, bool is_float );

	machine_operand machine_register ( int32_t reg, uint8_t size );

	machine_operand machine_immediate ( int64_t value, uint8_t size );

	machine_operand machine_memory ( int32_t base, int64_t displacement, uint8_t size );

	machine_operand machine_slot_memory ( int32_t slot, int64_t displacement, uint8_t size );

	machine_operand machine_symbol_memory ( int32_t symbol, int64_t displacement, uint8_t size );

	bool machine_is_float_register ( int32_t reg );

	bool machine_is_virtual ( int32_t reg );

	int32_t machine_new_register ( machine_function& into, uint8_t kind );

	machine_instruction& machine_add ( machine_function& into, int32_t block, machine_op op, uint8_t size, const machine_operand& a, const machine_operand& b );

	bool machine_jumps ( machine_op op );

	bool machine_ends ( machine_op op );

	void machine_successors ( const machine_function& from, int32_t block, stock::list < int32_t >& out );

	bool machine_fits_32 ( int64_t value );

	uint8_t machine_flip ( uint8_t condition );

	uint8_t machine_negate ( uint8_t condition );

	const char* machine_op_name ( machine_op op );

}