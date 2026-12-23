#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/containers/table/table.h"
#include "stock/strings/text/text.h"

#define COLORING_TONES 20
#define COLORING_SCHEMES 4
#define COLORING_TEXT 13.0f
#define COLORING_TEXT_LEAST 8.0f
#define COLORING_TEXT_MOST 32.0f
#define COLORING_NAME_TYPE 0x01u
#define COLORING_NAME_ENUM 0x02u
#define COLORING_NAME_VALUE 0x04u
#define COLORING_NAME_FUNCTION 0x08u
#define COLORING_NAME_MACRO 0x10u
#define COLORING_NAME_SPACE 0x20u
#define COLORING_NAME_FIELD 0x40u
#define COLORING_NAME_GLOBAL 0x80u
#define COLORING_SCOPE_FILE 0
#define COLORING_SCOPE_SPACE 1
#define COLORING_SCOPE_TYPE 2
#define COLORING_SCOPE_ENUM 3
#define COLORING_SCOPE_FUNCTION 4
#define COLORING_SCOPE_BLOCK 5
#define COLORING_SCOPE_LIST 6
#define COLORING_LOOK_BACK 64
#define COLORING_RESULT_TOKENS 24

namespace workshop {

	enum class code_tone : uint8_t {

		PLAIN,
		KEYWORD,
		CONTROL,
		TYPE,
		ENUM,
		FUNCTION,
		MACRO,
		LOCAL,
		PARAMETER,
		FIELD,
		NAMESPACE,
		GLOBAL,
		NUMBER,
		STRING,
		QUOTE,
		ESCAPE,
		COMMENT,
		DIRECTIVE,
		OPERATOR,
		EXCLUDED

	};

	enum class code_token_kind : uint8_t {

		WORD,
		NUMBER,
		TEXT,
		MARK,
		COMMENT

	};

	struct code_look {

		float text = COLORING_TEXT;
		int32_t scheme = 0;
		uint32_t colors [ 2 ] [ COLORING_TONES ] = { };

		bool operator == ( const code_look& other ) const = default;

	};

	struct code_run {

		int32_t from = 0;
		int32_t to = 0;
		code_tone tone = code_tone::PLAIN;

	};

	struct code_line {

		stock::list < code_run > runs;

	};

	struct code_token {

		int32_t line = 0;
		int32_t from = 0;
		int32_t to = 0;
		code_token_kind kind = code_token_kind::MARK;
		code_tone tone = code_tone::PLAIN;
		bool directive = false;
		bool excluded = false;
		bool settled = false;
		int32_t mate = -1;
		int32_t scope = -1;

	};

	struct code_names {

		stock::table < stock::text, uint32_t > kinds;

	};

	struct code_local {

		stock::text name;
		bool parameter = false;

	};

	struct code_frame {

		int32_t kind = COLORING_SCOPE_FILE;
		int32_t first = 0;

	};

	struct code_lexing {

		bool in_comment = false;
		bool in_raw = false;
		bool in_directive = false;
		stock::text raw_end;

	};

	struct code_branch {

		bool parent = true;
		bool active = true;
		bool taken = false;

	};

	struct code_condition {

		const stock::list < stock::text >* lines = nullptr;
		const stock::list < code_token >* tokens = nullptr;
		const code_names* names = nullptr;
		const code_names* file = nullptr;
		int32_t at = 0;
		int32_t end = 0;
		bool unknown = false;

	};

	struct code_reading {

		const stock::list < stock::text >* lines = nullptr;
		stock::list < code_token > tokens;
		const code_names* names = nullptr;
		code_names file;
		int32_t depth = 0;
		int32_t declaring = -1;

	};

	void coloring_lines ( const stock::list < stock::text >& lines, const code_names* names, stock::list < code_line >& out );

	void coloring_read ( const stock::list < stock::text >& lines, const code_names* names, code_reading& reading );

	void coloring_scan ( const stock::list < stock::text >& lines, code_names& into );

	void coloring_split ( const char* letters, int64_t size, stock::list < stock::text >& out );

	int32_t coloring_signature ( const code_reading& reading, int32_t brace );

	int32_t coloring_before_result ( const code_reading& reading, int32_t at );

	bool coloring_word_of ( const code_reading& reading, int32_t at, const char* const* words, int32_t count );

	void coloring_lex ( const stock::list < stock::text >& lines, stock::list < code_token >& out );

	int32_t coloring_resume ( const stock::text& line, int32_t row, code_lexing& state, stock::list < code_token >& out );

	int32_t coloring_number_size ( const char* letters, int32_t size );

	int32_t coloring_mark_size ( const char* letters, int32_t size );

	void coloring_lex_line ( const stock::text& line, int32_t row, code_lexing& state, stock::list < code_token >& out );

	int32_t coloring_comment ( const stock::text& line, int32_t row, int32_t at, code_lexing& state, bool directive, stock::list < code_token >& out );

	int32_t coloring_literal ( const char* letters, int32_t size, int32_t at, int32_t row, int32_t prefix, code_lexing& state, bool directive, stock::list < code_token >& out );

	int32_t coloring_raw ( const char* letters, int32_t size, int32_t from, int32_t row, code_lexing& state, bool directive, stock::list < code_token >& out );

	int32_t coloring_escape_size ( const char* letters, int32_t size );

	bool coloring_directive_starts ( const char* letters, int32_t size );

	bool coloring_prefixes ( const char* letters, int32_t size, int32_t from, int32_t quote );

	void coloring_token ( stock::list < code_token >& out, int32_t row, int32_t from, int32_t to, code_token_kind kind, code_tone tone, bool directive );

	void coloring_branches ( code_reading& reading, int32_t name, int32_t end, stock::list < code_branch >& branches );

	code_tone coloring_directive_word ( const code_reading& reading, const stock::text& directive, int32_t at, bool first );

	void coloring_directives ( code_reading& reading );

	bool coloring_condition_value ( code_condition& state, bool& value );

	bool coloring_condition_or ( code_condition& state, bool& value );

	bool coloring_condition_and ( code_condition& state, bool& value );

	bool coloring_condition_unary ( code_condition& state, bool& value );

	bool coloring_condition_primary ( code_condition& state, bool& value );

	bool coloring_condition_defined ( code_condition& state, bool& value );

	bool coloring_condition_macro ( const code_condition& state, const stock::text& name );

	stock::text coloring_condition_text ( const code_condition& state, int32_t at );

	void coloring_brackets ( code_reading& reading );

	int32_t coloring_scope_of ( code_reading& reading, int32_t brace );

	void coloring_params ( code_reading& reading, int32_t open );

	int32_t coloring_typedef ( const code_reading& reading, int32_t from );

	bool coloring_declare_kind ( code_reading& reading, int32_t at );

	void coloring_declare_name ( code_reading& reading, int32_t at, int32_t frame );

	void coloring_declare_as ( code_reading& reading, int32_t at, uint32_t kind, code_tone tone );

	void coloring_settle ( code_token& token, code_tone tone );

	void coloring_declare ( code_reading& reading );

	void coloring_classify ( code_reading& reading );

	void coloring_classify_mark ( code_reading& reading, int32_t at, stock::list < code_frame >& frames, stock::list < code_local >& locals );

	void coloring_open_scope ( code_reading& reading, int32_t brace, stock::list < code_frame >& frames, stock::list < code_local >& locals );

	void coloring_bindings ( code_reading& reading, int32_t open, stock::list < code_local >& locals );

	code_tone coloring_word ( code_reading& reading, int32_t at, stock::list < code_local >& locals, const stock::list < code_frame >& frames );

	code_tone coloring_word_inside ( const code_reading& reading, int32_t at, uint32_t kind );

	bool coloring_declarator ( const code_reading& reading, int32_t at, int32_t strength );

	int32_t coloring_type_before ( const code_reading& reading, int32_t at, const stock::list < code_local >* locals );

	bool coloring_template_before ( const code_reading& reading, int32_t close );

	bool coloring_template_after ( const code_reading& reading, int32_t at );

	bool coloring_mark ( const code_reading& reading, int32_t at, const char* mark );

	int32_t coloring_local ( const stock::list < code_local >& locals, const stock::text& name );

	int32_t coloring_next ( const code_reading& reading, int32_t at );

	int32_t coloring_previous ( const code_reading& reading, int32_t at );

	bool coloring_is ( const code_reading& reading, int32_t at, const char* word );

	stock::text coloring_text ( const code_reading& reading, int32_t at );

	uint32_t coloring_kind_of ( const code_reading& reading, const stock::text& name );

	void coloring_name ( code_names& into, const stock::text& name, uint32_t kind );

	void coloring_names_merge ( const code_names& from, code_names& into );

	void coloring_names_platform ( code_names& out );

	void coloring_add ( code_line& out, int32_t from, int32_t to, code_tone tone );

	bool coloring_listed ( const char* const* words, int32_t count, const char* letters, int32_t size );

	bool coloring_keyword ( const char* letters, int32_t size );

	bool coloring_control ( const char* letters, int32_t size );

	bool coloring_type_keyword ( const char* letters, int32_t size );

	void coloring_color ( int32_t scheme, code_tone tone, bool dark, float* out );

	void coloring_hex ( uint32_t rgb, float* out );

	bool coloring_name_first ( char letter );

	bool coloring_name_letter ( char letter );

}