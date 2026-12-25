#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "code/reflect/problems/problems.h"
#include "code/reflect/tokens/tokens.h"
#include "code/reflect/source/source.h"

#define DECLARE_DEPTH_MOST 48

namespace code {

	enum class declared_kind : uint8_t {

		STRUCT,
		ENUM,
		FUNCTION

	};

	struct declared_argument {

		stock::text name;
		stock::list < stock::text > values;

	};

	struct declared_attribute {

		stock::text name;
		stock::list < declared_argument > arguments;
		int32_t line = 0;
		int32_t column = 0;

	};

	struct type_ref {

		stock::text name;
		bool is_const = false;
		bool is_reference = false;
		bool is_pointer = false;
		stock::list < int32_t > arguments;

	};

	struct declared_member {

		stock::text name;
		int32_t type = -1;
		int32_t count = 1;
		stock::list < stock::text > bounds;
		bool has_default = false;
		stock::text default_text;
		bool is_static = false;
		bool is_fixed = false;
		bool is_bit_field = false;
		stock::list < declared_attribute > attributes;
		int32_t line = 0;
		int32_t column = 0;

	};

	struct declared_value {

		stock::text name;
		int64_t value = 0;

	};

	struct declared_parameter {

		stock::text name;
		int32_t type = -1;
		bool has_default = false;
		bool has_words = false;
		stock::text fallback;

	};

	struct declaration {

		declared_kind kind = declared_kind::STRUCT;
		stock::text name;
		stock::text space;
		stock::list < declared_attribute > attributes;
		stock::list < declared_member > members;
		stock::list < declared_value > values;
		stock::list < declared_parameter > parameters;
		int32_t returns = -1;
		stock::text underlying;
		bool has_virtual = false;
		bool has_bases = false;
		bool has_functions = false;
		stock::text file;
		int32_t line = 0;
		int32_t column = 0;

	};

	struct declared_unit {

		stock::list < declaration > declarations;
		stock::list < declaration > methods;
		stock::list < declared_member > loose;
		stock::list < type_ref > types;
		bool every_function = false;
		bool every_template = false;

	};

	struct declare_reader {

		const source_file* file = nullptr;
		const char* letters = nullptr;
		const token* tokens = nullptr;
		int32_t count = 0;
		int32_t at = 0;
		int32_t depth = 0;
		int32_t pending_closes = 0;
		problems* report = nullptr;
		declared_unit* into = nullptr;
		stock::list < stock::text > spaces;

	};

	bool declare_read ( const source_file& file, declared_unit& into, problems& report );

	bool declare_at_mark ( const declare_reader& reader, const char* mark, int32_t ahead = 0 );

	bool declare_at_name ( const declare_reader& reader, const char* name, int32_t ahead = 0 );

	bool declare_is_name ( const declare_reader& reader, int32_t ahead = 0 );

	stock::text declare_text ( const declare_reader& reader, int32_t index );

	stock::text declare_span ( const declare_reader& reader, int32_t from, int32_t to );

	void declare_problem ( declare_reader& reader, const char* message );

	void declare_skip_group ( declare_reader& reader );

	void declare_skip_angles ( declare_reader& reader );

	void declare_skip_statement ( declare_reader& reader );

	void declare_skip_declaration ( declare_reader& reader );

	void declare_scope ( declare_reader& reader, declaration* holder, const stock::text& outer );

	bool declare_attributes ( declare_reader& reader, stock::list < declared_attribute >& out );

	void declare_attribute_arguments ( declare_reader& reader, declared_attribute& into );

	stock::text declare_qualified ( declare_reader& reader );

	int32_t declare_type ( declare_reader& reader );

	bool declare_template_close ( declare_reader& reader );

	void declare_struct ( declare_reader& reader, stock::list < declared_attribute >& attributes, const stock::text& outer );

	void declare_enum ( declare_reader& reader, stock::list < declared_attribute >& attributes, const stock::text& outer );

	void declare_member_or_function ( declare_reader& reader, stock::list < declared_attribute >& attributes, declaration* holder, const stock::text& outer );

	void declare_parameters ( declare_reader& reader, declaration& into );

	int32_t declare_array_bound ( declare_reader& reader );

	constant_state declare_enum_value ( void* context, const char* name, int32_t size, int32_t depth, constant& out );

	bool declare_has_attribute ( const stock::list < declared_attribute >& attributes, const char* name );

	const declared_attribute* declare_find_attribute ( const stock::list < declared_attribute >& attributes, const char* name );

	const declaration* declare_find ( const declared_unit& unit, const char* name );

}