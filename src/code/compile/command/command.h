#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "stock/strings/writer/writer.h"
#include "code/reflect/problems/problems.h"
#include "code/compile/front/unit/unit.h"
#include "code/compile/link/coff/coff.h"
#include "os/process/machine/machine.h"

#define COMMAND_TARGET "x86_64-pc-windows-msvc"
#define COMMAND_TARGET_LINUX "x86_64-linux-gnu"
#define COMMAND_TARGET_ARM "aarch64-pc-windows-msvc"
#define COMMAND_TARGET_ARM_LINUX "aarch64-linux-gnu"
#define COMMAND_STACK 1048576
#define COMMAND_MOST_JOBS 64
#define COMMAND_FEATURE_COUNT 42

namespace code {

	enum class source_language : uint8_t {

		BY_NAME,
		C,
		CPP

	};

	enum class warning_care : uint8_t {

		SHOW,
		HIDE,
		REFUSE

	};

	struct command_feature_name {

		const char* name = "";
		const char* macro = "";
		const char* needs = "";

	};

	extern const command_feature_name command_features [ COMMAND_FEATURE_COUNT ];

	struct command_options {

		os::system_kind system = os::system_now ( );
		os::processor_kind processor = os::processor_now ( );
		stock::list < stock::text > sources;
		stock::list < stock::text > objects;
		stock::list < stock::text > libraries;
		stock::list < stock::text > library_folders;
		stock::list < stock::text > folders;
		stock::list < stock::text > system_folders;
		stock::list < stock::text > defines;
		stock::list < stock::text > undefines;
		stock::list < stock::text > includes;
		stock::list < stock::text > modules;
		const char* language = LANGUAGE_CPP_20;
		const char* c_language = LANGUAGE_C_17;
		source_language written = source_language::BY_NAME;
		stock::list < stock::text > exports;
		stock::text output;
		stock::text entry;
		stock::text map;
		stock::text depends;
		stock::text depends_target;

		warning_care warnings = warning_care::SHOW;
		uint64_t stack = COMMAND_STACK;
		int32_t level = 0;
		int32_t jobs = 0;
		bool compile_only = false;
		bool preprocess_only = false;
		bool line_markers = true;
		bool write_depends = false;
		bool system_depends = true;
		bool depend_stand_ins = false;
		bool depends_only = false;
		bool debug = false;
		bool exceptions = false;
		bool hosted = true;
		bool dll = false;
		bool ir = false;
		bool windows = false;
		bool strict = false;
		bool c_strict = false;

	};

	struct command_unit {

		coff_object object;
		problems report;
		stock::writer printed;
		bool fine = false;

	};

	bool command_spread ( const stock::list < stock::text >& given, int32_t first, stock::list < stock::text >& out, stock::writer& why );

	void command_words ( const char* letters, int32_t size, stock::list < stock::text >& out );

	bool command_stack ( const stock::text& value, uint64_t& out );

	bool command_jobs ( const stock::text& value, int32_t& out );

	bool command_ignores ( const stock::text& option );

	bool command_feature ( command_options& out, const stock::text& name, bool wanted );

	bool command_processor ( const stock::text& option, command_options& out );

	bool command_depends ( const stock::text& option, command_options& out );

	void command_define ( command_options& out, const stock::text& name, bool defines );

	const char* command_language ( const stock::text& name );

	bool command_written_in_c ( const command_options& options, const stock::text& path );

	bool command_names_apart ( const command_options& options, stock::writer& why );

	bool command_parse ( const stock::list < stock::text >& given, int32_t first, command_options& out, stock::writer& why );

	int32_t command_run ( const command_options& options, stock::writer& out );

	bool command_target ( const stock::text& name, os::system_kind& system, os::processor_kind& processor );

	bool command_is_source ( const stock::text& path );

	stock::text command_object_name ( const command_options& options, const stock::text& source, bool single );

	stock::text command_output_name ( const command_options& options );

	void command_warnings ( const command_options& options, command_unit& out );

	void command_preprocess ( const command_options& options, const stock::text& source, const translation& t, command_unit& out );

	void command_save ( const stock::text& path, const stock::writer& text, command_unit& out );

	void command_compile ( const command_options& options, const stock::text& source, command_unit& out );

	void command_compile_all ( const command_options& options, stock::list < command_unit >& out );

	const char* command_usage ( );

}