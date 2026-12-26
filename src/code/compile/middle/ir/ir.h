#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/containers/lookup/lookup.h"
#include "stock/strings/text/text.h"
#include "stock/strings/writer/writer.h"
#include "os/process/machine/machine.h"

#define IR_DIRECT 0x01
#define IR_VOLATILE 0x02
#define IR_TAIL 0x04
#define IR_INVOKE 0x08
#define IR_WIDE 0x10
#define IR_SUPPLIED 0x20
#define IR_LOW_FLOAT 0x40
#define IR_HIGH_FLOAT 0x80
#define IR_COUNTED 0x100
#define IR_STACK_ONLY 0x200
#define IR_PLACED 0x400
#define IR_ORDERED 0x400
#define IR_PIECES 0x1800
#define IR_PIECES_AT 11
#define IR_PIECE_AT 13
#define IR_LONG_PAIR 0x8000
#define IR_MOST_VALUES 16777216
#define IR_RELOCATION_ADDRESS 0
#define IR_RELOCATION_IMAGE 1
#define IR_CATCH_CONST 0x01
#define IR_CATCH_VOLATILE 0x02
#define IR_CATCH_REFERENCE 0x08
#define IR_CATCH_ANY 0x40
#define IR_CATCH_ENDS 0x100
#define IR_LANES_OPCODE 0xFF
#define IR_LANES_66 0x100
#define IR_LANES_F3 0x200
#define IR_LANES_F2 0x300
#define IR_LANES_BOTH 0x400
#define IR_LANES_BYTE 0x800
#define IR_LANES_STORED 0x1000
#define IR_LANES_WIDE 0x2000
#define IR_LANES_GROUP 0x4000
#define IR_LANES_GROUP_AT 16
#define IR_LANES_BYTE_AT 32
#define IR_LANES_KEPT ( 1ll << 61 )
#define IR_LANES_DIRECT ( 1ll << 62 )
#define IR_RETURN_PLACE -4096

namespace code {

	enum class ir_type : uint8_t {

		NONE,
		B,
		I8,
		I16,
		I32,
		I64,
		F32,
		F64,
		I128,
		V128,
		F80,
		F128

	};

	enum class ir_op : uint8_t {

		NOP,
		CONSTANT,
		SYMBOL,
		PARAMETER,
		SLOT,
		LOAD,
		STORE,
		COPY_MEMORY,
		ZERO_MEMORY,
		ADD,
		SUB,
		MUL,
		DIV_S,
		DIV_U,
		REM_S,
		REM_U,
		AND,
		OR,
		XOR,
		SHL,
		SHR_U,
		SHR_S,
		NEG,
		NOT,
		FADD,
		FSUB,
		FMUL,
		FDIV,
		FLEAST,
		FMOST,
		FNEG,
		FSQRT,
		EQ,
		NE,
		LT_S,
		LE_S,
		GT_S,
		GE_S,
		LT_U,
		LE_U,
		GT_U,
		GE_U,
		FEQ,
		FNE,
		FLT,
		FLE,
		FGT,
		FGE,
		EXTEND_S,
		EXTEND_U,
		TRUNCATE,
		INT_TO_FLOAT_S,
		INT_TO_FLOAT_U,
		FLOAT_TO_INT_S,
		FLOAT_TO_INT_U,
		FLOAT_WIDEN,
		FLOAT_NARROW,
		BITS,
		SELECT,
		CALL,
		PHI,
		COPY,
		JUMP,
		BRANCH,
		RETURN,
		TRAP,
		ATOMIC_CAS,
		ATOMIC_SWAP,
		ATOMIC_ADD,
		PAUSE,
		FENCE,
		SEGMENT_LOAD,
		THREAD_ADDRESS,
		MUL_HIGH_S,
		MUL_HIGH_U,
		COUNT_LEADING,
		COUNT_TRAILING,
		COUNT_ONES,
		REVERSE_BYTES,
		REVERSE_BITS,
		REST_ADDRESS,
		INCOMING,
		OUTGOING,
		LISTING,
		EVALUATING,
		SET_STACK,
		TAKE_STACK,
		LANES,
		GUARD,
		COUNT

	};

	enum class ir_symbol_kind : uint8_t {

		FUNCTION,
		DATA,
		READ_ONLY,
		ZEROED,
		THREAD

	};

	struct ir_instruction {

		ir_op op = ir_op::NOP;
		ir_type type = ir_type::NONE;
		uint16_t flags = 0;
		int32_t block = -1;
		int32_t a = -1;
		int32_t b = -1;
		int32_t c = -1;
		int32_t first = 0;
		int32_t count = 0;
		int32_t place = -1;
		int64_t number = 0;
		int64_t extra = 0;

	};

	struct ir_block {

		stock::list < int32_t > code;
		int32_t guard = -1;
		bool alive = true;

	};

	struct ir_relocation {

		int64_t offset = 0;
		int32_t symbol = -1;
		int64_t addend = 0;
		uint8_t kind = IR_RELOCATION_ADDRESS;

	};

	struct ir_listing {

		stock::list < uint8_t > bytes;
		stock::list < ir_relocation > relocations;
		stock::list < int32_t > inputs;
		stock::list < int32_t > outputs;
		stock::list < ir_type > stored;
		uint64_t clobbers = 0;

	};

	struct ir_home {

		int32_t value = -1;
		int32_t name = -1;
		int32_t type = 0;
		int32_t place = -1;
		int32_t first = -1;
		int32_t last = -1;
		bool parameter = false;
		bool indirect = false;

	};

	struct ir_catch {

		int32_t symbol = -1;
		int32_t flags = 0;
		int32_t choice = 0;

	};

	struct ir_pad {

		int32_t block = -1;
		int32_t first = 0;
		int32_t count = 0;

	};

	struct ir_guard {

		int32_t parent = -1;
		int32_t filter = -1;
		int32_t body = -1;

	};

	enum class ir_stage : uint8_t {

		WRITTEN,
		WORKING,
		READY

	};

	struct ir_function {

		stock::list < ir_instruction > values;
		stock::list < ir_block > blocks;
		stock::list < int32_t > layout;
		stock::list < int32_t > operands;
		stock::list < ir_type > parameters;
		stock::list < ir_listing > listings;
		stock::list < ir_home > homes;
		stock::list < ir_catch > catches;
		stock::list < ir_pad > pads;
		stock::list < ir_guard > guards;
		stock::list < int32_t > savings;
		ir_type result = ir_type::NONE;
		uint16_t returning = 0;
		int32_t symbol = -1;
		int32_t current = -1;
		int32_t entry = 0;
		int32_t start = -1;
		int32_t place = -1;
		int32_t exception_slot = -1;
		int32_t handler = -1;
		bool guarded = false;
		bool wide = false;
		bool longs = false;
		bool naked = false;
		bool apart = false;
		bool pinned = false;
		ir_stage stage = ir_stage::WRITTEN;
		int32_t weight = 0;

	};

	enum class ir_memory : uint8_t {

		NONE,
		TAKES,
		TAKES_ROW,
		GIVES,
		GIVES_ROW,
		PLACES

	};

	struct ir_symbol {

		stock::text name;
		stock::text second_name;
		stock::text shown;
		stock::text section;
		ir_symbol_kind kind = ir_symbol_kind::FUNCTION;
		ir_memory memory = ir_memory::NONE;
		bool defined = false;
		bool exported = false;
		bool local = false;
		bool shared = false;
		bool firm = false;
		bool kept = false;
		bool weak = false;
		int32_t alias = -1;
		int32_t fallback = -1;
		int32_t follows = -1;
		int32_t function = -1;
		int32_t align = 1;
		int64_t size = 0;
		int64_t head = 0;
		stock::list < uint8_t > bytes;
		stock::list < ir_relocation > relocations;
		int32_t file = -1;
		int32_t line = 0;

	};

	struct ir_module {

		os::system_kind system = os::system_kind::WINDOWS;
		os::processor_kind processor = os::processor_kind::X64;
		bool debug = false;
		bool in_memory = false;
		bool optimize = false;
		bool hosted = true;
		stock::list < ir_symbol > symbols;
		stock::list < ir_function > functions;
		stock::text directives;
		stock::lookup named;

	};

	bool ir_is_float ( ir_type type );

	int32_t ir_returned_count ( uint16_t flags );

	int32_t ir_returned_size ( uint16_t flags );

	int32_t ir_size ( ir_type type );

	const char* ir_type_name ( ir_type type );

	const char* ir_op_name ( ir_op op );

	bool ir_is_terminator ( ir_op op );

	bool ir_is_compare ( ir_op op );

	ir_op ir_opposite ( ir_op compare );

	bool ir_has_effect ( ir_op op );

	bool ir_takes_list ( ir_op op );

	int32_t ir_symbol_find ( const ir_module& module, const char* name, int32_t size );

	int32_t ir_symbol_find_shown ( const ir_module& module, const char* name, int32_t size );

	int32_t ir_symbol_add ( ir_module& module, const char* name, int32_t size, ir_symbol_kind kind );

	uint64_t ir_name_key ( const char* name, int32_t size );

	int32_t ir_block_add ( ir_function& into );

	void ir_block_enter ( ir_function& into, int32_t block );

	bool ir_block_open ( const ir_function& into );

	int32_t ir_add ( ir_function& into, ir_op op, ir_type type, int32_t a = -1, int32_t b = -1, int32_t c = -1 );

	int32_t ir_constant ( ir_function& into, ir_type type, int64_t number );

	int32_t ir_float ( ir_function& into, float value );

	int32_t ir_double ( ir_function& into, double value );

	int32_t ir_long_real ( ir_function& into, ir_type type, int64_t low, int64_t high );

	bool ir_is_long_real ( ir_type type );

	int32_t ir_symbol_address ( ir_function& into, int32_t symbol );

	int32_t ir_parameter ( ir_function& into, int32_t index );

	int32_t ir_slot ( ir_function& into, int64_t size, int32_t align );

	int32_t ir_incoming ( ir_function& into, int64_t offset );

	int32_t ir_outgoing ( ir_function& into, int64_t offset, int64_t size );

	int32_t ir_flag ( ir_function& into, ir_type type );

	bool ir_can_place ( const ir_function& from, int32_t slot, int32_t address, int64_t room );

	void ir_place_slot ( ir_function& into, int32_t slot, int32_t address );

	int32_t ir_load ( ir_function& into, ir_type type, int32_t address );

	void ir_store ( ir_function& into, int32_t address, int32_t value );

	void ir_copy_memory ( ir_function& into, int32_t to, int32_t from, int64_t size );

	void ir_zero_memory ( ir_function& into, int32_t to, int64_t size );

	int32_t ir_offset ( ir_function& into, int32_t address, int64_t offset );

	int32_t ir_call ( ir_function& into, ir_type result, int32_t callee, int32_t symbol, const int32_t* arguments, int32_t count );

	void ir_list ( ir_function& into, ir_listing&& listing, const stock::list < int32_t >& values );

	int32_t ir_phi ( ir_function& into, ir_type type );

	void ir_phi_add ( ir_function& into, int32_t phi, int32_t block, int32_t value );

	void ir_jump ( ir_function& into, int32_t block );

	void ir_branch ( ir_function& into, int32_t condition, int32_t yes, int32_t no );

	void ir_return ( ir_function& into, int32_t value );

	int32_t ir_phi_value ( const ir_function& from, const ir_instruction& phi, int32_t block );

	int32_t ir_invoke_pad ( const ir_function& from, int32_t block );

	void ir_successors ( const ir_function& from, int32_t block, int32_t* out, int32_t& count );

	void ir_predecessors ( const ir_function& from, stock::list < stock::list < int32_t > >& out );

	void ir_write_function ( const ir_module& module, const ir_function& from, stock::writer& out );

	void ir_write_value ( const ir_function& from, int32_t value, stock::writer& out );

}