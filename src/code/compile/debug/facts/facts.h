#pragma once

#include "code/compile/front/unit/unit.h"
#include "code/compile/back/generate/generate.h"

namespace code {

	enum class fact_kind : uint8_t {

		NOTHING,
		TRUTH,
		LETTER,
		WIDE_LETTER,
		NUMBER,
		NATURAL,
		REAL,
		POINTER,
		REFERENCE,
		RVALUE,
		MEMBER_POINTER,
		CONSTANT,
		VOLATILE,
		ARRAY,
		CALLABLE,
		RECORD,
		CHOICE

	};

	enum class fact_role : uint8_t {

		FIELD,
		STATIC_FIELD,
		BASE,
		SHARED_BASE,
		FAR_SHARED_BASE,
		NAMED_VALUE,
		PARAMETER

	};

	struct fact_member {

		fact_role role = fact_role::FIELD;
		stock::text name;
		int32_t type = -1;
		int64_t offset = 0;
		int32_t bit = 0;
		int32_t bits = 0;
		int64_t value = 0;
		uint8_t access = ENTITIES_PUBLIC;

	};

	struct fact_method {

		stock::text name;
		int32_t callable = -1;
		int32_t implied = -1;
		int32_t slot = -1;
		uint8_t access = ENTITIES_PUBLIC;
		bool is_virtual = false;
		bool is_pure = false;
		bool is_constructor = false;

	};

	struct fact_type {

		fact_kind kind = fact_kind::NOTHING;
		stock::text name;
		stock::text unique;
		int32_t space = -1;
		int32_t base = -1;
		int32_t holder = -1;
		int64_t size = 0;
		int64_t length = 0;
		int64_t bases_at = 0;
		int32_t slots = 0;
		bool complete = true;
		bool is_union = false;
		bool is_class = false;
		bool is_scoped = false;
		bool variadic = false;
		stock::list < fact_member > members;
		stock::list < fact_method > methods;

	};

	struct fact_file {

		stock::text path;
		bool renamed = false;
		uint8_t digest [ SHA256_SIZE ] = { };

	};

	struct fact_space {

		stock::text name;
		int32_t parent = -1;

	};

	struct fact_line {

		int32_t offset = 0;
		int32_t file = 0;
		int32_t line = 0;
		int32_t column = 0;

	};

	struct fact_variable {

		stock::text name;
		int32_t type = -1;
		int32_t file = 0;
		int32_t line = 0;
		int64_t offset = -1;
		int32_t first = 0;
		int32_t end = 0;
		bool parameter = false;
		bool indirect = false;
		bool implied = false;

	};

	struct fact_function {

		int32_t symbol = -1;
		int32_t generated = -1;
		stock::text name;
		int32_t space = -1;
		int32_t holder = -1;
		int32_t callable = -1;
		int32_t implied = -1;
		bool is_constructor = false;
		int32_t file = 0;
		int32_t line = 0;
		stock::list < fact_line > lines;
		stock::list < fact_variable > variables;

	};

	struct fact_global {

		int32_t symbol = -1;
		stock::text name;
		int32_t space = -1;
		int32_t holder = -1;
		int32_t type = -1;
		int32_t file = 0;
		int32_t line = 0;

	};

	struct unit_facts {

		stock::text folder;
		stock::list < fact_file > files;
		stock::list < fact_space > spaces;
		stock::list < fact_type > types;
		stock::list < fact_function > functions;
		stock::list < fact_global > globals;

	};

	struct facts_gathering {

		translation* t = nullptr;
		unit_facts* out = nullptr;
		stock::list < int32_t > file_of;
		stock::list < int32_t > space_of;
		stock::list < int32_t > type_of;
		stock::list < int32_t > sources;
		stock::list < stock::list < int32_t > > methods_of;
		stock::list < stock::list < int32_t > > statics_of;

	};

	void facts_gather ( translation& t, const generated_unit& made, unit_facts& out );

	int32_t facts_file ( facts_gathering& g, int32_t file );

	int32_t facts_space ( facts_gathering& g, int32_t scope );

	int32_t facts_inside ( facts_gathering& g, int32_t scope, stock::writer& name );

	int32_t facts_holder ( facts_gathering& g, int32_t scope );

	int32_t facts_type ( facts_gathering& g, int32_t type );

	stock::text facts_unique ( facts_gathering& g, int32_t type );

	int32_t facts_implied ( facts_gathering& g, int32_t function_index );

	void facts_insides ( facts_gathering& g );

	void facts_describe ( facts_gathering& g, int32_t index );

	void facts_describe_record ( facts_gathering& g, int32_t record_index, fact_type& made );

	void facts_describe_bases ( facts_gathering& g, const record& one, fact_type& made );

	void facts_describe_insides ( facts_gathering& g, int32_t record_index, fact_type& made );

	void facts_describe_choice ( facts_gathering& g, int32_t enumeration_index, fact_type& made );

	void facts_function ( facts_gathering& g, const ir_function& from, const assembled_function& code, int32_t generated );

	void facts_lines ( facts_gathering& g, const ir_function& from, const assembled_function& code, stock::list < fact_line >& out );

	bool facts_range ( const assembled_function& code, const ir_function& from, const ir_home& home, fact_variable& made );

	void facts_globals ( facts_gathering& g );

}