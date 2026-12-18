#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "stock/strings/writer/writer.h"
#include "code/reflect/problems/problems.h"
#include "code/compile/link/coff/coff.h"

#define COMMAND_TARGET "x86_64-pc-windows-msvc"

namespace code {

	struct command_options {

		stock::list < stock::text > sources;
		stock::list < stock::text > objects;
		stock::list < stock::text > libraries;
		stock::list < stock::text > library_folders;
		stock::list < stock::text > folders;
		stock::list < stock::text > defines;
		stock::list < stock::text > exports;
		stock::text output;
		stock::text entry;
		stock::text target;
		int32_t level = 0;
		bool compile_only = false;
		bool debug = false;
		bool dll = false;
		bool ir = false;
		bool windows = false;

	};

	bool command_parse ( const stock::list < stock::text >& arguments, int32_t first, command_options& out, stock::writer& why );

	int32_t command_run ( const command_options& options, stock::writer& out );

	bool command_target_known ( const stock::text& target );

	bool command_is_source ( const stock::text& path );

	stock::text command_object_name ( const stock::text& source, const stock::text& output, bool single );

	stock::text command_output_name ( const command_options& options );

	bool command_compile ( const command_options& options, const stock::text& source, coff_object& out, problems& report, stock::writer& printed );

	const char* command_usage ( );

}