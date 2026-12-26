#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/containers/table/table.h"
#include "stock/strings/text/text.h"
#include "stock/strings/writer/writer.h"
#include "code/reflect/problems/problems.h"
#include "os/process/machine/machine.h"
#include "code/compile/link/coff/coff.h"
#include "code/compile/link/archives/archives.h"

#define LINK_BASE_DLL 0x180000000ull
#define LINK_BASE_EXECUTABLE 0x140000000ull
#define LINK_SECTION_ALIGN 4096
#define LINK_LARGE_PAGE 65536
#define LINK_FILE_ALIGN 512
#define LINK_COOKIE_DEFAULT 0x00002B992DDFA232ull
#define LINK_COOKIE_SYMBOL "__security_cookie"
#define LINK_CONFIG_SYMBOL "_load_config_used"
#define LINK_TLS_SYMBOL "_tls_used"
#define LINK_IMAGE_BASE_SYMBOL "__ImageBase"
#define LINK_CONFIG_SIZE 0x140
#define LINK_CONFIG_COOKIE 0x58
#define LINK_TLS_SIZE 0x28
#define LINK_TLS_ALIGN 0x24
#define LINK_MOST_IMAGE 0x7FFF0000ll
#define LINK_STARTERS ".CRT$XC"
#define LINK_START_LIBRARY "_DllMainCRTStartup"
#define LINK_START_CONSOLE "mainCRTStartup"
#define LINK_START_WINDOWS "WinMainCRTStartup"
#define LINK_START_LINUX "_start"
#define LINK_SYSTEM_RUNTIME "libcmt"
#define LINK_SYSTEM_OLD_NAMES "oldnames"
#define LINK_AT_EXIT "atexit"
#define LINK_SYSTEM_START "__libc_start_main"
#define LINK_SCRIPT "/* GNU ld script"
#define LINK_MOST_ERRORS 50
#define LINK_MOST_WEAK_STEPS 32
#define LINK_SUBSYSTEM_WINDOWS 2
#define LINK_SUBSYSTEM_CONSOLE 3
#define LINK_OUT_TEXT 0
#define LINK_OUT_READ_ONLY 1
#define LINK_OUT_DATA 2
#define LINK_OUT_EXCEPTIONS 3
#define LINK_OUT_TLS 4
#define LINK_OUT_LOCKED 5
#define LINK_OUT_RELOCATIONS 6
#define LINK_OUT_COUNT 7
#define LINK_MADE_NONE 0
#define LINK_MADE_ADDRESSES 1
#define LINK_MADE_IMPORTS 2
#define LINK_MADE_THUNKS 3
#define LINK_MADE_EXPORTS 4
#define LINK_MADE_CONFIG 5
#define LINK_MADE_COOKIE 6
#define LINK_MADE_COMMON 7
#define LINK_MADE_NOTES 8
#define LINK_MADE_FRAMES 9
#define LINK_MADE_FRAMES_TABLE 10
#define LINK_MADE_COUNT 11
#define LINK_DIRECTORY_EXPORT 0
#define LINK_DIRECTORY_IMPORT 1
#define LINK_DIRECTORY_EXCEPTION 3
#define LINK_DIRECTORY_RELOCATIONS 5
#define LINK_DIRECTORY_NOTES 6
#define LINK_DIRECTORY_TLS 9
#define LINK_DIRECTORY_CONFIG 10
#define LINK_DIRECTORY_ADDRESSES 12
#define LINK_DIRECTORY_COUNT 16

namespace code {

	enum class link_kind : uint8_t {

		DLL,
		EXECUTABLE

	};

	struct link_known_import {

		stock::text dll;
		stock::text name;

	};

	struct link_options {

		link_kind kind = link_kind::DLL;
		os::system_kind system = os::system_kind::WINDOWS;
		os::processor_kind processor = os::processor_kind::X64;
		stock::text output;
		uint64_t base = 0;
		stock::text entry;
		stock::text end;
		uint16_t subsystem = LINK_SUBSYSTEM_CONSOLE;
		bool collect = true;
		bool default_libraries = true;
		bool dynamic_base = true;
		bool high_entropy = true;
		bool debug = false;
		uint64_t stack_reserve = 1048576;
		uint64_t stack_commit = 4096;
		stock::list < stock::text > exports;
		stock::list < stock::text > library_folders;
		stock::list < stock::text > libraries;
		stock::list < link_known_import > known;
		stock::writer* map = nullptr;
		stock::list < uint8_t >* notes = nullptr;
		stock::text notes_path;
		stock::text start_name;
		stock::text end_name;
		const coff_object* start = nullptr;
		const coff_object* system_start = nullptr;
		const coff_object* runtime = nullptr;

	};

	struct link_input {

		coff_object object;
		stock::text from;
		stock::list < uint8_t > kept;
		stock::list < int32_t > globals;
		stock::list < int32_t > pieces;
		stock::list < stock::list < int32_t > > followers;

	};

	struct link_global {

		stock::text name;
		int32_t input = -1;
		int32_t symbol = -1;
		int32_t import = -1;
		bool thunk = false;
		int32_t piece = -1;
		int64_t offset = 0;
		bool absolute = false;
		bool image_base = false;
		int64_t value = 0;
		int64_t common = 0;
		int32_t user = -1;
		int32_t weak_input = -1;
		int32_t weak_symbol = -1;
		bool comdat = false;
		bool wanted = false;

	};

	struct link_piece {

		int32_t input = -1;
		int32_t section = -1;
		int32_t made = LINK_MADE_NONE;
		int32_t output = LINK_OUT_DATA;
		int32_t priority = 1;
		stock::text order;
		int64_t size = 0;
		int32_t align = 1;
		bool zero = false;
		int64_t rva = 0;
		int32_t sequence = 0;

	};

	struct link_import {

		stock::text dll;
		stock::text name;
		uint16_t hint = 0;
		bool by_ordinal = false;
		bool code = true;
		bool thread = false;
		int32_t library = -1;
		int64_t slot = 0;
		int64_t thunk = -1;
		int64_t name_at = 0;

	};

	struct link_library {

		stock::text name;
		stock::list < int32_t > imports;
		int64_t lookup = 0;
		int64_t addresses = 0;
		int64_t name_at = 0;

	};

	enum class link_shared_kind : uint8_t {

		DATA,
		CODE,
		THREAD

	};

	struct link_shared {

		stock::text name;
		stock::table < stock::text, link_shared_kind > names;
		stock::table < stock::text, bool > asked;

	};

	struct link_frame {

		int32_t input = -1;
		int32_t section = -1;
		int32_t covers = -1;
		int32_t begins = -1;
		int64_t shared_at = 0;
		int64_t shared_to = 0;
		int64_t at = 0;
		int64_t size = 0;
		int64_t to = 0;
		bool first = false;

	};

	struct link_filled {

		int64_t place = 0;
		int64_t added = 0;
		int32_t import = -1;

	};

	struct link_export {

		stock::text name;
		stock::text target;
		int32_t global = -1;
		int32_t ordinal = 0;
		bool data = false;
		bool nameless = false;
		bool hidden = false;
		int64_t name_at = 0;

	};

	struct link_function_entry {

		uint32_t begin = 0;
		uint32_t end = 0;
		uint32_t unwind = 0;

	};

	struct link_output {

		stock::text name;
		uint32_t flags = 0;
		stock::list < int32_t > pieces;
		stock::list < uint8_t > bytes;
		int64_t rva = 0;
		int64_t virtual_size = 0;
		int64_t raw_size = 0;
		int64_t file_at = 0;
		int32_t number = 0;

	};

	struct link_state {

		link_options options;
		problems* report = nullptr;
		int32_t errors = 0;
		stock::list < link_input* > inputs;
		stock::list < archive_file* > archives;
		stock::list < link_shared* > shared;
		stock::list < link_global > globals;
		stock::table < stock::text, int32_t > named;
		stock::list < link_import > imports;
		stock::table < stock::text, int32_t > imported;
		stock::list < link_library > libraries;
		stock::list < link_export > exports;
		stock::list < stock::text > alternate_from;
		stock::list < stock::text > alternate_to;
		stock::list < stock::text > default_libraries;
		stock::list < stock::text > opened_libraries;
		stock::list < stock::text > includes;
		stock::list < link_piece > pieces;
		link_output outputs [ LINK_OUT_COUNT ];
		stock::list < int64_t > fixups;
		stock::list < link_filled > filled;
		stock::list < link_frame > frames;
		stock::list < int64_t > unwound_by;
		int32_t made [ LINK_MADE_COUNT ] = { -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1 };
		int64_t directories [ LINK_DIRECTORY_COUNT * 2 ] = { };
		int64_t headers = 0;
		int64_t image_size = 0;
		int64_t entry = 0;
		int64_t end = 0;
		uint64_t base = 0;

	};

	bool link_image ( const stock::list < coff_object >& objects, const link_options& options, stock::list < uint8_t >& out, problems& report );

	bool link_files ( const stock::list < stock::text >& paths, const link_options& options, stock::list < uint8_t >& out, problems& report );

	void link_release ( link_state& s );

	bool link_run ( link_state& s, stock::list < uint8_t >& out );

	void link_problem ( link_state& s, const stock::writer& message );

	bool link_add_object ( link_state& s, coff_object&& object, const stock::text& from );

	bool link_add_file ( link_state& s, const stock::text& path );

	bool link_is_arm_linux ( const link_state& s );

	bool link_add_script ( link_state& s, const stock::list < uint8_t >& bytes, const stock::text& path );

	bool link_add_archive ( link_state& s, stock::list < uint8_t >& bytes, const stock::text& path );

	bool link_add_shared ( link_state& s, const stock::list < uint8_t >& bytes, const stock::text& path );

	void link_take_shared ( link_state& s, int32_t global );

	bool link_find_library ( link_state& s, const stock::text& name, stock::text& found );

	void link_directives ( link_state& s, const stock::text& text );

	void link_export_asked ( link_state& s );

	void link_export_spec ( link_state& s, const stock::text& spec );

	int32_t link_global_of ( link_state& s, const stock::text& name );

	bool link_defined ( const link_global& one );

	void link_symbols ( link_state& s, int32_t input );

	void link_comdats ( link_state& s, int32_t input );

	bool link_open_defaults ( link_state& s );

	bool link_starts_globals ( const link_state& s );

	bool link_shares ( const link_state& s, const stock::text& name );

	void link_open_system ( link_state& s );

	void link_choose_start ( link_state& s );

	bool link_needs_runtime ( const link_state& s );

	bool link_supplies ( const coff_object& object, const stock::text& name );

	bool link_missing ( const link_state& s, const link_global& one );

	bool link_needs_system_runtime ( const link_state& s );

	bool link_pull ( link_state& s );

	bool link_load_member ( link_state& s, int32_t archive, int32_t member );

	int32_t link_add_import ( link_state& s, const import_entry& entry );

	void link_finish_symbols ( link_state& s );

	bool link_section_symbol ( const coff_object& object, int32_t section, int32_t& symbol );

	stock::text link_lower ( const stock::text& from );

}