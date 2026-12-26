#include "code/compile/command/command.h"
#include "code/compile/units/units.h"
#include "code/compile/front/predefined/predefined.h"
#include "code/compile/front/translate/translate.h"
#include "code/compile/link/elf_shared/elf_shared.h"
#include "code/compile/link/linker/linker.h"
#include "code/compile/listing/depends/depends.h"
#include "code/compile/listing/preprocessed/preprocessed.h"
#include "code/compile/link/objects/objects.h"
#include "code/compile/link/pdb/database/database.h"
#include "code/compile/runtime/runtime.h"
#include "code/compile/start/start.h"
#include "code/compile/link/system/system.h"
#include "code/reflect/gather/gather.h"
#include "jobs/loops/loops.h"
#include "os/files/folders/folders.h"
#include "os/files/files/files.h"
#include "stock/memory/allocator/allocator.h"
#include "stock/numbers/parsing/parsing.h"
#include "stock/strings/paths/paths.h"

const char* code::command_usage ( ) {

	return "usage: lathe cc <files...> [-o file] [-c] [-O0|-O1|-O2|-O3] [-g] [--target " COMMAND_TARGET "|" COMMAND_TARGET_LINUX "\n"
		"                |" COMMAND_TARGET_ARM "|" COMMAND_TARGET_ARM_LINUX "]\n"
		"                [-I folder] [-D name[=value]] [-U name] [-E] [-MD] [-w] [--dll] [--export name] [--entry name] [--windows]\n"
		"                [--stack bytes] [--map file] [-L folder] [-l library] [--jobs count] [--ir] [-std=c++23|-std=c17] [-x c|c++]\n"
		"                [-fmodule-file=name=file] [@file]\n"
		"  .cpp and .c files are compiled; objects and libraries are linked with them.\n"
		"  Without -c the result is linked into an executable, or a shared library with --dll.\n";

}

bool code::command_target ( const stock::text& name, os::system_kind& system, os::processor_kind& processor ) {

	bool arm = name.starts ( "aarch64-" ) || name.starts ( "arm64-" );
	int32_t cut = name.find ( "-" ) + 1;
	stock::text rest = name.part ( cut, name.size ( ) - cut );
	bool windows = rest == "pc-windows-msvc" || rest == "windows" || rest == "windows-msvc" || rest == "pc-windows";
	bool linux = rest == "linux-gnu" || rest == "linux" || rest == "pc-linux-gnu" || rest == "unknown-linux-gnu";

	system = linux ? os::system_kind::LINUX : os::system_kind::WINDOWS;
	processor = arm ? os::processor_kind::ARM64 : os::processor_kind::X64;

	return ( arm || name.starts ( "x86_64-" ) ) && ( windows || linux );

}

bool code::command_is_source ( const stock::text& path ) {

	stock::text extension = link_lower ( stock::path_extension ( path ) );

	return extension == "cpp" || extension == "cc" || extension == "cxx" || extension == "c" || extension == "ixx" || extension == "cppm";

}

bool code::command_spread ( const stock::list < stock::text >& given, int32_t first, stock::list < stock::text >& out, stock::writer& why ) {

	for ( int32_t i = first; i < given.count ( ); i++ ) {

		if ( !given [ i ].starts ( "@" ) ) {

			out.push ( given [ i ] );

			continue;

		}

		stock::text path = given [ i ].part ( 1, given [ i ].size ( ) - 1 );
		stock::list < uint8_t > bytes;

		if ( os::file_load ( path, bytes ) != os::file_error::NONE ) {

			why.add ( "cannot read the options in " ).add ( path );

			return false;

		}

		command_words ( reinterpret_cast < const char* > ( bytes.data ( ) ), bytes.count ( ), out );

	}

	return true;

}

void code::command_words ( const char* letters, int32_t size, stock::list < stock::text >& out ) {

	stock::writer word;
	bool inside = false;
	bool quoted = false;

	for ( int32_t i = 0; i <= size; i++ ) {

		char one = i < size ? letters [ i ] : '\n';
		bool space = one == ' ' || one == '\t' || one == '\r' || one == '\n';

		if ( i < size && ( quoted || !space ) ) {

			inside = true;

			if ( one == '"' )
				quoted = !quoted;
			else
				word.letter ( one );

		} else if ( inside ) {

			out.push ( word.take ( ) );
			word.clear ( );
			inside = false;

		}

	}

}

constinit const code::command_feature_name code::command_features [ COMMAND_FEATURE_COUNT ] = {

	{ "sse", "__SSE__" }, { "sse2", "__SSE2__" }, { "fxsr", "__FXSR__" }, { "cx16", "__GCC_HAVE_SYNC_COMPARE_AND_SWAP_16" },
	{ "sse3", "__SSE3__" }, { "ssse3", "__SSSE3__", "sse3" }, { "sse4.1", "__SSE4_1__", "ssse3" }, { "sse4.2", "__SSE4_2__", "sse4.1" }, { "sse4.2", "__CRC32__" },
	{ "sse4", "__SSE4_1__", "sse4.2" }, { "popcnt", "__POPCNT__" }, { "sse4.2", "__POPCNT__" }, { "crc32", "__CRC32__" },
	{ "avx", "__AVX__", "sse4.2" }, { "xsave", "__XSAVE__" }, { "avx2", "__AVX2__", "avx" }, { "fma", "__FMA__", "avx" }, { "f16c", "__F16C__", "avx" },
	{ "aes", "__AES__" }, { "pclmul", "__PCLMUL__" }, { "sha", "__SHA__" }, { "bmi", "__BMI__" }, { "bmi2", "__BMI2__" }, { "lzcnt", "__LZCNT__" },
	{ "movbe", "__MOVBE__" }, { "adx", "__ADX__" }, { "rdrnd", "__RDRND__" }, { "rdseed", "__RDSEED__" }, { "fsgsbase", "__FSGSBASE__" }, { "prfchw", "__PRFCHW__" },
	{ "x86-64-v2", "__LAHF_SAHF__", "sse4.2" }, { "x86-64-v2", "__GCC_HAVE_SYNC_COMPARE_AND_SWAP_16" },
	{ "x86-64-v3", "__LZCNT__", "x86-64-v2" }, { "x86-64-v3", "__BMI__", "bmi2" }, { "x86-64-v3", "__MOVBE__", "avx2" }, { "x86-64-v3", "__FMA__", "f16c" },
	{ "nehalem", "__LAHF_SAHF__", "x86-64-v2" }, { "haswell", "__FSGSBASE__", "x86-64-v3" }, { "haswell", "__RDRND__", "aes" }, { "haswell", "__PCLMUL__" },
	{ "skylake", "__ADX__", "haswell" }, { "skylake", "__RDSEED__" }

};

bool code::command_stack ( const stock::text& value, uint64_t& out ) {

	stock::scanned read = stock::scan_natural ( value.get ( ), value.size ( ), out );

	return read.fine && read.used == value.size ( ) && out > 0;

}

bool code::command_jobs ( const stock::text& value, int32_t& out ) {

	uint64_t count = 0;
	stock::scanned read = stock::scan_natural ( value.get ( ), value.size ( ), count );

	out = static_cast < int32_t > ( count );

	return read.fine && read.used == value.size ( ) && count > 0 && count <= COMMAND_MOST_JOBS;

}

const char* code::command_language ( const stock::text& name ) {

	stock::text year = name.starts ( "gnu" ) ? name.part ( 3, name.size ( ) - 3 ) : name.starts ( "c" ) ? name.part ( 1, name.size ( ) - 1 ) : name;

	if ( year == "++20" || year == "++2a" )
		return LANGUAGE_CPP_20;

	if ( year == "++23" || year == "++2b" )
		return LANGUAGE_CPP_23;

	if ( year == "++26" || year == "++2c" )
		return LANGUAGE_CPP_26;

	if ( year == "99" )
		return LANGUAGE_C_99;

	if ( year == "11" )
		return LANGUAGE_C_11;

	if ( year == "17" || year == "18" )
		return LANGUAGE_C_17;

	return year == "23" || year == "2x" ? LANGUAGE_C_23 : nullptr;

}

bool code::command_ignores ( const stock::text& option ) {

	const char* const known [ ] = {
		"-pipe", "-pedantic", "-pthread", "-m64", "-fPIC", "-fpic", "-fPIE", "-fpie", "-fno-strict-aliasing", "-fwrapv", "-fno-math-errno", "-ffp-contract=off", "-fno-fast-math",
		"-fno-omit-frame-pointer", "-fomit-frame-pointer", "-fno-common", "-fvisibility=default", "-fcolor-diagnostics", "-fno-color-diagnostics", "-ffunction-sections", "-fdata-sections",
		"-fno-stack-protector", "-fno-plt", "-fasynchronous-unwind-tables", "-fno-asynchronous-unwind-tables", "-funwind-tables", "-funroll-loops", "-fno-unroll-loops", "-ftree-vectorize",
		"-fno-tree-vectorize", "-ftree-slp-vectorize", "-fno-builtin", "-fno-inline", "-finline-functions", "-fno-semantic-interposition", "-fno-threadsafe-statics", "-ffast-math", "-fno-trapping-math",
		"-static-libgcc", "-static-libstdc++", "-pie", "-no-pie", "-fno-pie", "-fno-pic", "-fno-lto"
	};

	if ( option.starts ( "-mtune=" ) || option.starts ( "-fdiagnostics-" ) || option.starts ( "-fmessage-length=" ) || option.starts ( "-ftemplate-depth=" ) )
		return true;

	for ( const char* one : known )
		if ( option == one )
			return true;

	return option.starts ( "-W" ) && !option.starts ( "-Wl," ) && !option.starts ( "-Wa," ) && !option.starts ( "-Wp," );

}

bool code::command_feature ( command_options& out, const stock::text& name, bool wanted ) {

	bool known = false;

	for ( const command_feature_name& one : command_features ) {

		if ( name != one.name )
			continue;

		known = true;
		command_define ( out, one.macro, wanted );

		if ( wanted && one.needs [ 0 ] != 0 )
			command_feature ( out, one.needs, true );

	}

	for ( const command_feature_name& one : command_features )
		if ( !wanted && known && name == one.needs )
			command_feature ( out, one.name, false );

	return known;

}

bool code::command_processor ( const stock::text& option, command_options& out ) {

	if ( option.starts ( "-march=armv8" ) )
		return true;

	if ( option.starts ( "-march=" ) )
		return option == "-march=x86-64" || command_feature ( out, option.part ( 7, option.size ( ) - 7 ), true );

	bool against = option.starts ( "-mno-" );
	int32_t start = against ? 5 : 2;

	return option.starts ( "-m" ) && !option.starts ( "-mx86" ) && command_feature ( out, option.part ( start, option.size ( ) - start ), !against );

}

bool code::command_depends ( const stock::text& option, command_options& out ) {

	bool alone = option == "-M" || option == "-MM";

	if ( option == "-MP" ) {

		out.depend_stand_ins = true;

		return true;

	}

	if ( !alone && option != "-MD" && option != "-MMD" )
		return false;

	out.write_depends = true;
	out.system_depends = option == "-M" || option == "-MD";
	out.preprocess_only = out.preprocess_only || alone;
	out.depends_only = alone;

	return true;

}

void code::command_define ( command_options& out, const stock::text& name, bool defines ) {

	if ( defines ) {

		out.defines.push ( name );

		return;

	}

	for ( int32_t i = out.defines.count ( ) - 1; i >= 0; i-- )
		if ( out.defines [ i ] == name || out.defines [ i ].starts ( stock::writer ( ).add ( name ).letter ( '=' ).take ( ).get ( ) ) )
			out.defines.remove ( i );

	out.undefines.push ( name );

}

bool code::command_written_in_c ( const command_options& options, const stock::text& path ) {

	return options.written == source_language::BY_NAME ? stock::path_extension ( path ) == "c" : options.written == source_language::C;

}

bool code::command_names_apart ( const command_options& options, stock::writer& why ) {

	stock::list < stock::text > names;

	for ( const stock::text& source : options.sources ) {

		stock::text name = link_lower ( command_object_name ( options, source, false ) );
		int32_t same = names.find ( name );

		if ( same >= 0 ) {

			why.add ( options.sources [ same ] ).add ( " and " ).add ( source ).add ( " would both be written to " ).add ( name );

			return false;

		}

		names.push ( name );

	}

	return true;

}

bool code::command_parse ( const stock::list < stock::text >& given, int32_t first, command_options& out, stock::writer& why ) {

	stock::list < stock::text > arguments;
	stock::text target;

	out = command_options ( );

	if ( !command_spread ( given, first, arguments, why ) )
		return false;

	for ( int32_t i = 0; i < arguments.count ( ); i++ ) {

		const stock::text& one = arguments [ i ];
		bool more = i + 1 < arguments.count ( );

		if ( one == "-o" || one == "-I" || one == "-D" || one == "-L" || one == "-l" || one == "-x" || one == "-U" || one == "-include" || one == "-isystem" || one == "-MF" || one == "-MT" || one == "--target" || one == "--entry" || one == "--export" || one == "--stack" || one == "--map" || one == "--jobs" ) {

			if ( !more ) {

				why.add ( one ).add ( " needs a value after it" );

				return false;

			}

			const stock::text& value = arguments [ ++i ];

			if ( one == "-o" )
				out.output = value;
			else if ( one == "-I" )
				out.folders.push ( value );
			else if ( one == "-D" || one == "-U" )
				command_define ( out, value, one == "-D" );
			else if ( one == "-isystem" )
				out.system_folders.push ( value );
			else if ( one == "-include" )
				out.includes.push ( value );
			else if ( one == "-MF" )
				out.depends = value;
			else if ( one == "-MT" )
				out.depends_target = value;
			else if ( one == "-L" )
				out.library_folders.push ( value );
			else if ( one == "-l" )
				out.libraries.push ( value );
			else if ( one == "-x" ) {

				if ( value != "c" && value != "c++" ) {

					why.add ( "-x takes c or c++, not " ).add ( value );

					return false;

				}

				out.written = value == "c" ? source_language::C : source_language::CPP;

			} else if ( one == "--target" )
				target = value;
			else if ( one == "--map" )
				out.map = value;
			else if ( one == "--entry" )
				out.entry = value;
			else if ( one == "--export" )
				out.exports.push ( value );
			else if ( one == "--jobs" ) {

				if ( !command_jobs ( value, out.jobs ) ) {

					why.add ( "--jobs needs a number from 1 to " ).number ( COMMAND_MOST_JOBS ).add ( ", not " ).add ( value );

					return false;

				}

			} else if ( !command_stack ( value, out.stack ) ) {

				why.add ( "--stack needs a number of bytes, not " ).add ( value );

				return false;

			}

			continue;

		}

		if ( one.size ( ) > 2 && ( one.starts ( "-I" ) || one.starts ( "-D" ) || one.starts ( "-U" ) || one.starts ( "-L" ) || one.starts ( "-l" ) ) ) {

			stock::text value = one.part ( 2, one.size ( ) - 2 );
			char kind = one [ 1 ];

			if ( kind == 'I' )
				out.folders.push ( value );
			else if ( kind == 'D' || kind == 'U' )
				command_define ( out, value, kind == 'D' );
			else if ( kind == 'L' )
				out.library_folders.push ( value );
			else
				out.libraries.push ( value );

			continue;

		}

		if ( one.starts ( "--target=" ) ) {

			target = one.part ( 9, one.size ( ) - 9 );

			continue;

		}

		if ( one.starts ( "-fmodule-file=" ) ) {

			stock::text value = one.part ( 14, one.size ( ) - 14 );

			if ( value.find ( "=" ) <= 0 ) {

				why.add ( "-fmodule-file= takes a module and the file of its interface, as in -fmodule-file=shapes=source/shapes.ixx" );

				return false;

			}

			out.modules.push ( value );

			continue;

		}

		if ( one.starts ( "-std=" ) ) {

			const char* version = command_language ( one.part ( 5, one.size ( ) - 5 ) );

			if ( !version ) {

				why.add ( "-std= takes c++20, c++23, c++26, c99, c11, c17 or c23, not " ).add ( one.part ( 5, one.size ( ) - 5 ) );

				return false;

			}

			bool in_c = predefined_c_year ( version ) > 0;

			( in_c ? out.c_language : out.language ) = version;
			( in_c ? out.c_strict : out.strict ) = !one.starts ( "-std=gnu" );

			continue;

		}

		if ( one.size ( ) == 3 && one.starts ( "-O" ) && one [ 2 ] >= '0' && one [ 2 ] <= '3' ) {

			out.level = one [ 2 ] - '0';

			continue;

		}

		if ( one == "-O" || one == "-Og" || one == "-Os" || one == "-Oz" || one == "-Ofast" ) {

			out.level = one == "-O" || one == "-Og" ? 1 : 2;

			continue;

		}

		if ( one == "-c" ) {

			out.compile_only = true;

		} else if ( one == "-g" || one == "-g1" || one == "-g2" || one == "-g3" || one == "-ggdb" || one == "-g0" || one.starts ( "-gdwarf" ) ) {

			out.debug = one != "-g0";

		} else if ( one == "-fexceptions" || one == "-fno-exceptions" ) {

			out.exceptions = one == "-fexceptions";

		} else if ( one == "-ffreestanding" ) {

			out.hosted = false;

		} else if ( one == "-E" ) {

			out.preprocess_only = true;

		} else if ( one == "-P" ) {

			out.line_markers = false;

		} else if ( one == "-w" ) {

			out.warnings = warning_care::HIDE;

		} else if ( one == "-Werror" ) {

			out.warnings = warning_care::REFUSE;

		} else if ( one == "-shared" || one == "--dll" ) {

			out.dll = true;

		} else if ( one == "--ir" ) {

			out.ir = true;

		} else if ( one == "--windows" ) {

			out.windows = true;

		} else if ( command_depends ( one, out ) || command_ignores ( one ) || command_processor ( one, out ) ) {

			continue;

		} else if ( one.starts ( "-" ) ) {

			why.add ( "unknown option " ).add ( one );

			return false;

		} else if ( command_is_source ( one ) ) {

			out.sources.push ( one );

		} else {

			out.objects.push ( one );

		}

	}

	if ( !target.empty ( ) && !command_target ( target, out.system, out.processor ) ) {

		why.add ( "the target " ).add ( target ).add ( " is not one Lathe's compiler writes yet; it writes " COMMAND_TARGET " and " COMMAND_TARGET_LINUX );

		return false;

	}

	if ( out.sources.empty ( ) && out.objects.empty ( ) ) {

		why.add ( "no input files" );

		return false;

	}

	if ( ( out.compile_only || out.preprocess_only ) && out.sources.count ( ) > 1 && !out.output.empty ( ) ) {

		why.add ( out.preprocess_only ? "-o with -E names one file, but " : "-o with -c names one object, but " ).number ( out.sources.count ( ) ).add ( " files were given" );

		return false;

	}

	return !out.compile_only || command_names_apart ( out, why );

}

stock::text code::command_object_name ( const command_options& options, const stock::text& source, bool single ) {

	if ( single && !options.output.empty ( ) )
		return options.output;

	return stock::writer ( ).add ( stock::path_stem ( gather_forward_slashes ( source ) ) ).add ( options.system == os::system_kind::LINUX ? ".o" : ".obj" ).take ( );

}

stock::text code::command_output_name ( const command_options& options ) {

	if ( !options.output.empty ( ) )
		return options.output;

	const stock::text& first = options.sources.empty ( ) ? options.objects [ 0 ] : options.sources [ 0 ];

	return stock::writer ( ).add ( stock::path_stem ( gather_forward_slashes ( first ) ) ).add ( options.system == os::system_kind::LINUX ? ( options.dll ? ".so" : "" ) : options.dll ? ".dll" : ".exe" ).take ( );

}

void code::command_warnings ( const command_options& options, command_unit& out ) {

	if ( options.warnings == warning_care::SHOW || out.report.warnings == 0 )
		return;

	problems kept;

	for ( const problem& one : out.report.items )
		if ( one.level != problem_level::WARNING || options.warnings == warning_care::REFUSE )
			kept.add ( one.level == problem_level::WARNING ? problem_level::ERROR : one.level, one.file.get ( ), one.line, one.column, one.message.get ( ) );

	out.fine = out.fine && options.warnings == warning_care::HIDE;
	out.report = stock::move ( kept );

}

void code::command_save ( const stock::text& path, const stock::writer& text, command_unit& out ) {

	if ( os::file_save ( path, text.get ( ), text.size ( ) ) == os::file_error::NONE )
		return;

	out.report.add ( problem_level::ERROR, path.get ( ), 0, 0, "cannot write this file" );
	out.fine = false;

}

void code::command_preprocess ( const command_options& options, const stock::text& source, const translation& t, command_unit& out ) {

	if ( options.write_depends ) {

		depends_settings settings;
		stock::writer text;
		stock::text object = command_object_name ( options, source, options.compile_only && options.sources.count ( ) == 1 );
		stock::text path = options.depends;

		settings.target = options.depends_target.empty ( ) ? object : options.depends_target;
		settings.own_folders = options.folders.count ( );
		settings.system = options.system_depends;
		settings.stand_ins = options.depend_stand_ins;
		depends_write ( t.source, settings, text );

		if ( path.empty ( ) )
			path = options.depends_only ? options.output : stock::path_join ( stock::path_parent ( object ), stock::writer ( ).add ( stock::path_stem ( object ) ).add ( ".d" ).take ( ) );

		if ( path.empty ( ) )
			out.printed.add ( text.get ( ), text.size ( ) );
		else
			command_save ( path, text, out );

	}

	if ( !options.preprocess_only || options.depends_only )
		return;

	stock::writer text;

	preprocessed_write ( t.source, options.line_markers, text );

	if ( options.output.empty ( ) )
		out.printed.add ( text.get ( ), text.size ( ) );
	else
		command_save ( options.output, text, out );

}

void code::command_compile ( const command_options& options, const stock::text& source, command_unit& out ) {

	unit_settings settings;
	translation* t = stock::create < translation > ( stock::memory_tag::CODE );

	settings.system = options.system;
	settings.processor = options.processor;
	settings.folders = options.folders;

	bool in_c = command_written_in_c ( options, source );
	settings.folders.add ( options.system_folders.data ( ), options.system_folders.count ( ) );

	if ( options.system == os::system_kind::WINDOWS )
		system_include_folders ( settings.folders );
	else if ( os::system_now ( ) == os::system_kind::LINUX )
		system_linux_include_folders ( options.processor, in_c, settings.folders );

	settings.defines = options.defines;
	settings.undefines = options.undefines;
	settings.includes = options.includes;
	settings.modules = options.modules;

	settings.language = in_c ? options.c_language : options.language;
	settings.strict = in_c ? options.c_strict : options.strict;
	settings.optimize = options.level > 0;
	settings.debug = options.debug;
	settings.exceptions = options.exceptions && !in_c;
	settings.hosted = options.hosted;

	if ( options.debug )
		os::folder_current ( settings.folder );

	settings.starts_globals = true;

	if ( options.preprocess_only ) {

		expand_settings expanding;

		translate_settings ( *t, settings, out.report, expanding );
		expanding.follows = false;
		out.fine = expand_path ( source, expanding, t->names, t->source, out.report );

	} else {

		out.fine = translate_file ( source, settings, *t, out.report );

	}

	command_warnings ( options, out );

	if ( out.fine && ( options.preprocess_only || options.write_depends ) )
		command_preprocess ( options, source, *t, out );

	if ( out.fine && options.ir )
		for ( const ir_function& one : t->module.functions )
			ir_write_function ( t->module, one, out.printed );

	out.fine = out.fine && ( options.preprocess_only || units_finish ( *t, source.get ( ), settings, out.object, out.report ) );
	stock::destroy ( t );

	if ( !out.fine || !options.compile_only )
		return;

	stock::list < uint8_t > bytes;
	stock::text name = command_object_name ( options, source, options.sources.count ( ) == 1 );

	objects_write ( out.object, bytes );
	out.object = coff_object ( );

	if ( os::file_replace ( name, bytes ) != os::file_error::NONE ) {

		out.report.add ( problem_level::ERROR, name.get ( ), 0, 0, "cannot write the object file" );
		out.fine = false;

	}

}

void code::command_compile_all ( const command_options& options, stock::list < command_unit >& out ) {

	jobs::pool workers;

	out.resize ( options.sources.count ( ) );

	if ( out.count ( ) == 1 || options.jobs == 1 || !workers.start ( options.jobs ) ) {

		for ( int32_t i = 0; i < out.count ( ); i++ )
			command_compile ( options, options.sources [ i ], out [ i ] );

		return;

	}

	jobs::parallel_for ( workers, out.count ( ), 1, [ & ] ( const jobs::piece& part ) {

		command_compile ( options, options.sources [ static_cast < int32_t > ( part.index ) ], out [ static_cast < int32_t > ( part.index ) ] );

	} );

	workers.stop ( );

}

int32_t code::command_run ( const command_options& options, stock::writer& out ) {

	problems report;
	stock::list < command_unit > units;
	stock::list < coff_object > made;
	bool fine = true;

	command_compile_all ( options, units );

	for ( command_unit& one : units ) {

		out.add ( one.printed.get ( ), one.printed.size ( ) );
		report.join ( one.report );
		fine = fine && one.fine;
		made.push ( stock::move ( one.object ) );

	}

	if ( !fine || options.compile_only || options.preprocess_only ) {

		problems_write ( report, out );

		return fine ? 0 : 1;

	}

	link_options linking;
	stock::list < uint8_t > image;
	stock::list < uint8_t > notes;
	stock::writer map;

	linking.system = options.system;
	linking.processor = options.processor;
	linking.kind = options.dll ? link_kind::DLL : link_kind::EXECUTABLE;
	linking.output = command_output_name ( options );
	linking.subsystem = options.windows ? LINK_SUBSYSTEM_WINDOWS : LINK_SUBSYSTEM_CONSOLE;
	linking.library_folders = options.library_folders;
	linking.libraries = options.libraries;
	linking.exports = options.exports;
	linking.entry = options.entry;
	linking.stack_reserve = options.stack;
	linking.debug = options.debug;
	linking.map = options.map.empty ( ) ? nullptr : &map;

	if ( options.system == os::system_kind::WINDOWS )
		system_library_folders ( options.processor, linking.library_folders );
	else if ( options.processor == os::processor_kind::ARM64 )
		system_linux_library_folders ( options.processor, linking.library_folders );

	if ( options.system == os::system_kind::WINDOWS && options.debug ) {

		linking.notes = &notes;
		linking.notes_path = database_path ( linking.output );

	}

	coff_object start;
	coff_object system_start;
	coff_object runtime;

	if ( linking.entry.empty ( ) )
		fine = start_make ( linking, start, report ) && start_make_through ( linking, system_start, report ) && runtime_make ( linking, runtime, report );

	for ( const stock::text& path : options.objects ) {

		stock::list < uint8_t > bytes;
		stock::writer why;

		if ( os::file_load ( path, bytes ) != os::file_error::NONE ) {

			report.add ( problem_level::ERROR, path.get ( ), 0, 0, "cannot read this file" );
			fine = false;

			continue;

		}

		if ( archive_is ( bytes.data ( ), bytes.count ( ) ) || elf_shared_is ( bytes.data ( ), bytes.count ( ) ) ) {

			linking.libraries.push ( path );

			continue;

		}

		coff_object object;

		if ( !objects_read ( bytes.data ( ), bytes.count ( ), path.get ( ), object, why ) ) {

			report.add ( problem_level::ERROR, path.get ( ), 0, 0, why );
			fine = false;

			continue;

		}

		made.push ( stock::move ( object ) );

	}

	if ( fine )
		fine = link_image ( made, linking, image, report );

	if ( fine && ( os::file_replace ( linking.output, image ) != os::file_error::NONE || os::file_make_runnable ( linking.output ) != os::file_error::NONE ) ) {

		report.add ( problem_level::ERROR, linking.output.get ( ), 0, 0, "cannot write the linked image" );
		fine = false;

	}

	if ( fine && linking.map && os::file_save ( options.map, map.get ( ), map.size ( ) ) != os::file_error::NONE ) {

		report.add ( problem_level::ERROR, options.map.get ( ), 0, 0, "cannot write the map" );
		fine = false;

	}

	if ( fine && linking.notes && os::file_replace ( linking.notes_path, notes ) != os::file_error::NONE ) {

		report.add ( problem_level::ERROR, linking.notes_path.get ( ), 0, 0, "cannot write the debug information" );
		fine = false;

	}

	problems_write ( report, out );

	return fine ? 0 : 1;

}