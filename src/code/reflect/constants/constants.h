#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/strings/text/text.h"
#include "code/reflect/tokens/tokens.h"

#define CONSTANTS_MOST_NESTING 200
#define CONSTANTS_MOST_DEPTH 32
#define CONSTANTS_NAME_MOST 256

namespace code {

	struct constant {

		int64_t value = 0;
		bool is_unsigned = false;

	};

	enum class constant_state : uint8_t {

		CONSTANT,
		NOT_CONSTANT,
		BROKEN

	};

	struct constant_names {

		void* context = nullptr;
		constant_state ( *value ) ( void* context, const char* name, int32_t size, int32_t depth, constant& out ) = nullptr;
		bool ( *defined ) ( void* context, const char* name, int32_t size ) = nullptr;

	};

	struct constant_reader {

		const char* letters = nullptr;
		const token* tokens = nullptr;
		int32_t count = 0;
		int32_t at = 0;
		const constant_names* names = nullptr;
		int32_t depth = 0;
		int32_t nesting = 0;
		int32_t dead = 0;
		constant_state state = constant_state::CONSTANT;
		const char* why = "";
		int32_t why_token = -1;

	};

	struct constant_result {

		constant_state state = constant_state::NOT_CONSTANT;
		constant value;
		const char* why = "";
		int32_t why_token = -1;

	};

	constant_result constant_evaluate ( const char* letters, const token* tokens, int32_t count, const constant_names* names, int32_t depth = 0 );

	void constant_fail ( constant_reader& reader, constant_state state, const char* why );

	bool constant_at_mark ( const constant_reader& reader, const char* mark );

	bool constant_at_name ( const constant_reader& reader, const char* name );

	void constant_skip_group ( constant_reader& reader, uint32_t open, uint32_t close );

	constant constant_conditional ( constant_reader& reader );

	int32_t constant_precedence ( const constant_reader& reader, uint32_t& operation );

	constant constant_binary ( constant_reader& reader, int32_t least );

	constant constant_apply ( constant_reader& reader, uint32_t operation, constant left, constant right );

	constant constant_unary ( constant_reader& reader );

	constant constant_primary ( constant_reader& reader );

	constant constant_name ( constant_reader& reader );

	stock::text constant_write ( constant value );

}