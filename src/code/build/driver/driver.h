#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "code/build/tools/tools.h"
#include "code/reflect/problems/problems.h"
#include "code/reflect/model/model.h"
#include "code/reflect/source/source.h"

#if defined ( __aarch64__ )
#define BUILD_LINUX_TARGET "--target=aarch64-unknown-linux-gnu"
#else
#define BUILD_LINUX_TARGET "--target=x86_64-unknown-linux-gnu"
#endif

#define BUILD_WAIT 300000000000ll
#define BUILD_AT_ONCE 8
#define BUILD_GENERATED ".generated.cpp"
#define BUILD_ACROSS_FILES "-flto"
#define BUILD_GUARDS "-fsanitize=array-bounds,integer-divide-by-zero,null,shift,signed-integer-overflow"

namespace code {

	struct build_request {

		stock::text name;
		stock::list < stock::text > sources;
		stock::list < stock::text > includes;
		stock::list < stock::text > links;
		stock::list < stock::text > ships;
		stock::list < source_define > defines;
		stock::text outside;
		stock::text folder;
		stock::text sdk;
		stock::text launch;
		bool optimize = false;
		bool debug_info = true;
		bool fresh = false;
		bool guarded = false;
		bool tests = true;
		bool libraries = false;
		build_compiler compiler = build_compiler::CLANG;

	};

	struct build_unit {

		stock::text source;
		stock::text object;
		stock::text depends;
		stock::text stamp;
		stock::text said;
		uint64_t command = 0;
		bool compiled = false;
		bool failed = false;

	};

	struct build_result {

		bool fine = false;
		stock::text library;
		stock::text symbols;
		problems report;
		model reflected;
		stock::list < build_unit > units;
		stock::list < stock::text > ships;
		int32_t compiled = 0;
		int32_t reused = 0;
		bool linked = false;
		stock::text log;

	};

	bool build_module ( const toolset& tools, const build_request& asked, build_result& out );

	bool build_module_inhouse ( const build_request& asked, const stock::list < int32_t >& waiting, build_result& out );

	bool build_generate ( const build_request& asked, build_result& out, stock::text& generated );

	void build_compile_arguments ( const build_request& asked, const build_unit& unit, stock::list < stock::text >& out );

	void build_places_hidden ( const build_request& asked, const build_unit& unit, stock::list < stock::text >& out );

	void build_link_arguments ( const build_request& asked, const build_result& made, stock::list < stock::text >& out );

	uint64_t build_arguments_hash ( const stock::text& program, const stock::list < stock::text >& arguments );

	bool build_up_to_date ( const stock::text& target, const stock::text& stamp, uint64_t command, const stock::list < stock::text >& inputs );

	bool build_stamp_read ( const stock::text& stamp, uint64_t& command );

	bool build_stamp_write ( const stock::text& stamp, uint64_t command );

	bool build_write_if_changed ( const stock::text& path, const char* letters, int32_t size );

	stock::text build_object_name ( const stock::text& folder, const stock::text& source );

	bool build_gather_folder ( const stock::text& folder, build_request& into );

	stock::text build_absolute ( const stock::text& path );

	bool build_sdk_folder ( stock::text& out );

	void build_log_command ( const stock::text& program, const stock::list < stock::text >& arguments, stock::text& log );

}