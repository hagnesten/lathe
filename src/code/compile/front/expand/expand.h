#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/memory/arena/arena.h"
#include "stock/strings/text/text.h"
#include "stock/strings/writer/writer.h"
#include "stock/codecs/sha/sha.h"
#include "code/reflect/problems/problems.h"
#include "code/reflect/tokens/tokens.h"
#include "code/reflect/source/source.h"
#include "code/reflect/constants/constants.h"
#include "code/compile/front/names/names.h"
#include "code/compile/front/predefined/predefined.h"
#include "os/process/machine/machine.h"
#include "os/files/files/files.h"

#define EXPAND_PAINTED 0x20
#define EXPAND_PLACEMARKER 0x40
#define EXPAND_MOST_INCLUDES 200
#define EXPAND_MOST_MODULES 1024
#define EXPAND_MOST_CONTEXTS 4096
#define EXPAND_MOST_PIECES 2097152
#define EXPAND_MOST_ERRORS 100
#define EXPAND_MOST_PARAMETERS 256
#define EXPAND_MOST_LINE 2147483647u
#define EXPAND_MOST_FILE_BYTES 268435456
#define EXPAND_MOST_EMBED_BYTES 524288ll
#define EXPAND_BUILT_IN "<built-in>"
#define EXPAND_COMMAND_LINE "<command line>"
#define EXPAND_OPENING "<support>"

namespace code {

	enum class expand_builtin : uint8_t {

		NONE,
		FILE_NAME,
		LINE,
		COUNTER,
		DATE,
		TIME,
		PRAGMA,
		PRAGMA_WORDS

	};

	struct piece {

		const char* letters = "";
		int32_t size = 0;
		int32_t name = -1;
		int32_t file = 0;
		int32_t line = 0;
		int32_t column = 0;
		uint32_t mark = 0;
		int16_t slot = -1;
		token_kind kind = token_kind::END;
		uint8_t flags = 0;

	};

	struct expand_file {

		stock::text path;
		stock::text folder;
		source_file source;
		int32_t found_in = -1;
		bool once = false;
		bool renamed = false;
		int8_t guard = -1;
		stock::list < int32_t > seen;
		uint8_t digest [ SHA256_SIZE ] = { };

	};

	struct expand_macro {

		int32_t name = -1;
		int32_t first = 0;
		int32_t count = 0;
		int32_t parameters = 0;
		int32_t file = 0;
		int32_t line = 0;
		bool function_like = false;
		bool variadic = false;
		bool active = false;
		bool removed = false;
		expand_builtin builtin = expand_builtin::NONE;

	};

	struct expand_pushed {

		int32_t name = -1;
		int32_t macro = -1;

	};

	struct expand_level {

		int32_t file = 0;
		int32_t shown = 0;
		lexer state;
		int32_t branches = 0;

	};

	struct expand_context {

		int32_t first = 0;
		int32_t count = 0;
		int32_t at = 0;
		int32_t macro = -1;
		bool barrier = false;

	};

	struct expand_pack {

		int32_t at = 0;
		int32_t name = -1;
		int32_t value = 0;

	};

	struct expand_layers {

		stock::list < expand_pack > changes;
		stock::list < expand_pack > pushed;

	};

	struct expand_module {

		stock::text name;
		stock::text wanted;
		int32_t purview = -1;
		bool interface = false;
		bool open = false;
		stock::list < int32_t > given;
		stock::list < int32_t > passed;

	};

	struct expand_segment {

		int32_t first = 0;
		int32_t module = 0;

	};

	struct expand_settings {

		stock::list < stock::text > folders;
		stock::list < stock::text > modules;
		stock::list < stock::text > defines;
		stock::list < stock::text > undefines;
		stock::list < stock::text > includes;

		const char* language = LANGUAGE_CPP_20;
		stock::list < const char* > openings;
		os::system_kind system = os::system_kind::WINDOWS;
		os::processor_kind processor = os::processor_kind::X64;
		bool predefined = true;
		bool hosted = true;
		bool strict = false;
		bool digests = false;
		bool follows = true;

	};

	struct expander {

		name_table* names = nullptr;
		const expand_settings* settings = nullptr;
		stock::list < expand_module > modules;
		stock::list < expand_segment > segments;
		int32_t reading = 0;
		int32_t opened = 0;
		stock::list < expand_file > files;
		stock::list < expand_macro > macros;
		stock::list < int32_t > macro_of;
		stock::list < expand_pushed > pushed;
		stock::list < piece > bodies;
		stock::list < expand_level > levels;
		stock::list < source_branch > branches;
		stock::list < expand_context > contexts;
		stock::list < piece > pool;
		stock::list < piece > held;
		stock::list < piece > out;
		expand_layers packing;
		expand_layers hiding;
		stock::writer directives;
		stock::list < stock::text > folders;
		stock::list < stock::text > included;
		stock::arena made;
		problems* report = nullptr;
		int32_t counter = 0;
		int32_t errors = 0;
		int32_t main_file = 0;
		int32_t last_file = 0;
		int32_t last_line = 0;
		int64_t produced = 0;
		int32_t c_year = 0;

		os::system_kind system = os::system_kind::WINDOWS;
		os::processor_kind processor = os::processor_kind::X64;

		bool stopped = false;
		bool digests = false;

	};

	void expand_begin ( const expand_settings& settings, name_table& names, expander& into, problems& report );

	void expand_fresh ( expander& into );

	void expand_given ( expander& into );

	bool expand_path ( const stock::text& path, const expand_settings& settings, name_table& names, expander& into, problems& report );

	bool expand_text ( const char* name, const char* letters, int32_t size, const expand_settings& settings, name_table& names, expander& into, problems& report );

	void expand_run_text ( expander& into, const char* name, const char* letters, int32_t size, bool keep );

	int32_t expand_add_file ( expander& into, const stock::text& path, const char* letters, int32_t size );

	bool expand_push_file ( expander& into, int32_t file, const piece* at );

	void expand_run ( expander& into, bool keep );

	void expand_problem ( expander& into, const piece& at, const char* message );

	void expand_problem ( expander& into, const piece& at, const stock::writer& message );

	void expand_warning ( expander& into, const piece& at, const stock::writer& message );

	piece expand_piece ( expander& into, const expand_level& level, const token& one );

	bool expand_file_token ( expander& into, piece& out );

	void expand_read_line ( expander& into, stock::list < piece >& line );

	bool expand_skipping ( const expander& into );

	void expand_directive ( expander& into, const piece& hash, stock::list < piece >& line );

	void expand_conditional ( expander& into, const piece& name, stock::list < piece >& line, bool skipping );

	void expand_pragma ( expander& into, const piece& at, const piece* words, int32_t count );

	void expand_pragma_macro ( expander& into, const piece* words, int32_t count );

	void expand_pragma_comment ( expander& into, const piece* words, int32_t count );

	void expand_split ( expander& into, const stock::text& letters, const piece& at, stock::list < piece >& out );

	void expand_define ( expander& into, const stock::list < piece >& line );

	void expand_undefine ( expander& into, const stock::list < piece >& line );

	void expand_line ( expander& into, const stock::list < piece >& line, int32_t first );

	int32_t expand_renamed ( expander& into, const stock::text& path );

	void expand_include ( expander& into, const piece& at, stock::list < piece >& line, bool next );

	void expand_embed_words ( const stock::list < piece >& line, const char* name, stock::writer& out );

	void expand_embed ( expander& into, const piece& at, stock::list < piece >& line );

	os::file_error expand_read ( const stock::text& path, int64_t limit, int64_t most, stock::list < uint8_t >& out );

	bool expand_include_path ( expander& into, const piece& at, const stock::list < piece >& line, int32_t first, stock::text& path, bool& angled );

	bool expand_find_include ( expander& into, const stock::text& asked, bool angled, bool next, stock::text& found, int32_t& found_in );

	bool expand_tests ( expander& into, const stock::list < piece >& line, int32_t first, stock::list < piece >& ready );

	bool expand_condition ( expander& into, const piece& at, stock::list < piece >& line, int32_t first );

	bool expand_defined ( const expander& into, int32_t name );

	int32_t expand_find ( const expander& into, int32_t name );

	int32_t expand_new_macro ( expander& into, int32_t name );

	bool expand_raw ( expander& into, piece& out, bool& from_context );

	void expand_unread ( expander& into, const piece& one, bool from_context );

	bool expand_next ( expander& into, piece& out );

	bool expand_invoke ( expander& into, int32_t macro, const piece& name );

	bool expand_arguments ( expander& into, const piece& name, const expand_macro& macro, stock::list < piece >& tokens, stock::list < int32_t >& starts );

	bool expand_joins_rest ( const expand_macro& macro, const piece* body, int32_t count, int32_t at );

	void expand_substitute ( expander& into, const expand_macro& macro, const piece* body, int32_t count, const stock::list < piece >& tokens, const stock::list < int32_t >& starts, stock::list < piece >& out );

	void expand_argument_range ( const stock::list < piece >& tokens, const stock::list < int32_t >& starts, int32_t slot, int32_t& first, int32_t& end );

	void expand_paste_all ( expander& into, const piece& name, stock::list < piece >& list );

	bool expand_paste ( expander& into, const piece& left, const piece& right, piece& out );

	piece expand_stringize ( expander& into, const piece& at, const piece* tokens, int32_t count );

	void expand_isolated ( expander& into, const piece* in, int32_t count, stock::list < piece >& out );

	bool expand_push_context ( expander& into, const piece* items, int32_t count, int32_t macro, bool barrier, const piece& at );

	bool expand_builtin_value ( expander& into, int32_t macro, const piece& name );

	piece expand_made ( expander& into, const piece& at, const char* letters, int32_t size, token_kind kind );

	piece expand_number ( expander& into, const piece& at, int64_t value );

	bool piece_is ( const piece& one, const char* name );

	bool piece_mark ( const piece& one, const char* mark );

	stock::text piece_text ( const piece& one );

	bool piece_same ( const piece& a, const piece& b );

	constant_state expand_zero_value ( void* context, const char* name, int32_t size, int32_t depth, constant& out );

	bool expand_known_attribute ( const char* letters, int32_t size, bool in_c );

	const char* expand_file_path ( const expander& into, int32_t file );

}