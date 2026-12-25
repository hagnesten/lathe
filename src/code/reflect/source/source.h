#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "code/reflect/problems/problems.h"
#include "code/reflect/tokens/tokens.h"
#include "code/reflect/constants/constants.h"

#define SOURCE_KNOWN_MACRO_COUNT 10

namespace code {

	struct known_macro {

		const char* name = "";
		int64_t value = 0;

	};

	extern const known_macro source_known_macros [ SOURCE_KNOWN_MACRO_COUNT ];

	struct source_define {

		stock::text name;
		int64_t value = 1;

	};

	struct source_options {

		const known_macro* known = source_known_macros;
		int32_t known_count = SOURCE_KNOWN_MACRO_COUNT;

	};

	struct source_include {

		stock::text path;
		bool angled = false;
		int32_t line = 0;
		int32_t column = 0;

	};

	struct source_macro {

		int32_t name_at = 0;
		int32_t name_size = 0;
		int32_t first = 0;
		int32_t count = 0;
		int32_t line = 0;
		bool function_like = false;
		bool removed = false;

	};

	struct source_file {

		stock::text name;
		stock::list < char > letters;
		stock::list < int32_t > splices;
		stock::list < token > tokens;
		stock::list < source_include > includes;
		stock::list < source_macro > macros;
		stock::list < token > macro_tokens;
		bool pragma_once = false;
		int32_t lines = 0;

		const char* text ( ) const;

		int32_t size ( ) const;

	};

	struct source_branch {

		bool taking = false;
		bool taken = false;
		bool seen_else = false;
		int32_t line = 0;
		int32_t column = 0;

	};

	struct source_reader {

		source_file* file = nullptr;
		problems* report = nullptr;
		const source_options* options = nullptr;
		lexer state;
		stock::list < source_branch > branches;
		stock::list < token > line;
		token directive;

	};

	bool source_read ( const char* name, const char* letters, int32_t size, source_file& into, problems& report, const source_options* options = nullptr );

	void source_known ( const stock::list < source_define >* defines, stock::list < known_macro >& known, source_options& out );

	void source_splice (const char* letters, int32_t size, source_file& into );

	bool source_skipping ( const source_reader& reader );

	void source_directive ( source_reader& reader );

	void source_include_line ( source_reader& reader );

	void source_define_line ( source_reader& reader );

	bool source_condition ( source_reader& reader, int32_t first );

	void source_report ( source_reader& reader, problem_level level, const token& at, const char* message );

	const source_macro* source_find_macro ( const source_file& file, const char* name, int32_t size );

	const known_macro* source_find_known ( const source_options& options, const char* name, int32_t size );

	constant_state source_macro_value ( void* context, const char* name, int32_t size, int32_t depth, constant& out );

	bool source_macro_defined ( void* context, const char* name, int32_t size );

}