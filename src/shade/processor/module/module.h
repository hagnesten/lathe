#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"

#define PROCESSOR_POINTER_WORDS 5
#define PROCESSOR_HANDLE_WORDS 3
#define PROCESSOR_PARAMETERS_MOST 16
#define PROCESSOR_COLUMN_OF_ROWS 0x2u
#define PROCESSOR_ROW_MAJOR 0x1u
#define PROCESSOR_SPACE_LANE 0u
#define PROCESSOR_SCRATCH_WORDS 64
#define PROCESSOR_QUERY_WORDS 16
#define PROCESSOR_WORDS_BEYOND 8

namespace shade {

	enum class processor_kind : int32_t {

		NONE,
		VOID,
		BOOL,
		INT,
		UINT,
		FLOAT,
		VECTOR,
		MATRIX,
		ARRAY,
		RUNTIME_ARRAY,
		STRUCTURE,
		POINTER,
		FUNCTION,
		IMAGE,
		SAMPLER,
		SAMPLED_IMAGE,
		RAY_SCENE,
		RAY_QUERY

	};

	struct processor_member {

		uint32_t type = 0;
		int32_t offset = 0;
		int32_t plain = 0;
		int32_t matrix_stride = 0;
		bool row_major = false;
		int32_t built = -1;

	};

	struct processor_type {

		processor_kind kind = processor_kind::NONE;
		uint32_t element = 0;
		int32_t count = 0;
		int32_t words = 0;
		processor_kind scalar = processor_kind::NONE;
		int32_t rows = 1;
		int32_t columns = 1;
		int32_t stride = 0;
		uint32_t storage = 0;
		int32_t first_member = 0;
		bool block = false;
		int32_t dimension = 0;
		int32_t depth = 0;
		bool arrayed = false;
		int32_t sampled = 0;
		int32_t format = 0;

	};

	struct processor_variable {

		uint32_t id = 0;
		uint32_t type = 0;
		uint32_t storage = 0;
		int32_t set = -1;
		int32_t binding = -1;
		int32_t location = -1;
		int32_t built = -1;
		int32_t memory = -1;
		uint32_t initial = 0;
		bool global = true;
		bool flat = false;

	};

	struct processor_function {

		uint32_t id = 0;
		uint32_t returns = 0;
		int32_t first = 0;
		int32_t parameter_count = 0;
		uint32_t parameters [ PROCESSOR_PARAMETERS_MOST ] = { };
		int32_t value_first = 0;
		int32_t value_words = 0;
		int32_t memory_first = 0;
		int32_t memory_words = 0;

	};

	struct processor_instruction {

		uint32_t code = 0;
		int32_t at = 0;
		int32_t count = 0;

	};

	enum class processor_quick : int32_t {

		TURN,
		STEP,
		NOTHING,
		BLOCK,
		COPY,
		GATHER,
		PICK,
		CHOOSE,
		ADD,
		SUBTRACT,
		MULTIPLY,
		DIVIDE,
		BINARY,
		UNARY,
		DOT,
		TRANSFORM,
		EACH,
		WHOLE,
		CHAIN,
		RECALL,
		KEEP,
		FETCH,
		PLACE

	};

	struct processor_decoded {

		processor_quick kind = processor_quick::TURN;
		int32_t words = 0;
		int32_t out = 0;
		int32_t in [ 3 ] = { };
		int32_t step [ 3 ] = { };
		uint32_t extra = 0;

	};

	struct processor_module {

		stock::list < uint32_t > words;
		stock::list < processor_instruction > code;
		stock::list < processor_type > types;
		stock::list < processor_member > members;
		stock::list < uint32_t > type_of;
		stock::list < int32_t > value_at;
		stock::list < int32_t > label_at;
		stock::list < int32_t > function_at;
		stock::list < int32_t > variable_at;
		stock::list < uint32_t > literal;
		stock::list < uint32_t > defaults;
		stock::list < processor_variable > variables;
		stock::list < processor_function > functions;
		stock::list < processor_decoded > decoded;
		stock::list < int32_t > gathered;
		int32_t value_words = 0;
		int32_t memory_words = 0;
		int32_t shared_memory = 0;
		uint32_t bound = 0;
		uint32_t glsl = 0;
		uint32_t entry = 0;
		int32_t model = -1;
		int32_t group [ 3 ] = { 1, 1, 1 };
		bool upper_left = false;
		bool depth_replacing = false;
		bool writes = false;

	};

	extern const processor_type processor_no_type;

	bool processor_load ( const uint32_t* words, int32_t count, processor_module& into, stock::text& why );

	bool processor_types_add ( processor_module& into, uint32_t id, const processor_instruction& at, stock::text& why );

	bool processor_has_result ( uint32_t code );

	bool processor_result_first ( uint32_t code );

	bool processor_type_code ( uint32_t code );

	void processor_lay_values ( processor_module& into, const stock::list < int32_t >& owner, const stock::list < uint8_t >& fixed );

	bool processor_constant_fill ( processor_module& into, const processor_instruction& at, stock::text& why );

	void processor_decorate ( processor_module& into, const processor_instruction& at );

	const processor_type& processor_type_at ( const processor_module& module, uint32_t id );

	const processor_type& processor_value_type ( const processor_module& module, uint32_t id );

}