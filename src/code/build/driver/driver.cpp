#include "code/build/driver/driver.h"
#include "code/build/bringing/bringing.h"
#include "code/build/depends/depends.h"
#include "code/build/diagnostics/diagnostics.h"
#include "code/build/projects/projects.h"
#include "code/build/inhouse/inhouse.h"
#include "code/build/outside/outside.h"
#include "code/reflect/gather/gather.h"
#include "code/reflect/emit/emit.h"
#include "os/files/files/files.h"
#include "os/files/folders/folders.h"
#include "os/process/spawn/spawn.h"
#include "os/process/machine/machine.h"
#include "stock/codecs/hashing/hashing.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/essentials/basics/basics.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

bool code::build_module ( const toolset& tools, const build_request& given, build_result& out ) {

	build_request asked = given;

	out = build_result ( );
	asked.folder = build_absolute ( given.folder );
	asked.sdk = build_absolute ( given.sdk );

	for ( stock::text& source : asked.sources )
		source = build_absolute ( source );

	for ( stock::text& folder : asked.includes )
		folder = build_absolute ( folder );

	bool own = asked.compiler == build_compiler::LATHE;

	if ( !own && !tools.found ( ) ) {

		out.report.add ( problem_level::ERROR, "", 0, 0, "clang and lld were not found; lathe doctor shows where they were looked for, and --compiler lathe builds without them" );

		return false;

	}

	if ( asked.name.empty ( ) || asked.folder.empty ( ) || asked.sdk.empty ( ) ) {

		out.report.add ( problem_level::ERROR, "", 0, 0, "a module build needs a name, a folder and the SDK" );

		return false;

	}

	if ( !os::folder_ready ( asked.folder ) ) {

		out.report.add ( problem_level::ERROR, asked.folder.get ( ), 0, 0, "cannot make the build folder" );

		return false;

	}

	stock::text generated;

	if ( !outside_apply ( asked, out.report ) || !outside_place ( asked, out ) )
		return false;

	if ( !build_generate ( asked, out, generated ) )
		return false;

	for ( const stock::text& source : asked.sources ) {

		if ( gather_is_header ( source ) )
			continue;

		build_unit unit;

		unit.source = gather_forward_slashes ( source );
		out.units.push ( stock::move ( unit ) );

	}

	build_unit last;

	last.source = generated;
	out.units.push ( stock::move ( last ) );

	stock::list < int32_t > waiting;

	out.library = stock::path_join ( asked.folder, stock::text ( stock::writer ( ).add ( asked.name ).add ( os::library_suffix ( ) ).get ( ) ) );

	if ( os::system_now ( ) == os::system_kind::WINDOWS && !own )
		out.symbols = stock::path_join ( asked.folder, stock::text ( stock::writer ( ).add ( asked.name ).add ( ".pdb" ).get ( ) ) );

	for ( int32_t i = 0; i < out.units.count ( ); i++ ) {

		build_unit& unit = out.units [ i ];
		stock::list < stock::text > arguments;
		stock::list < stock::text > inputs;
		stock::list < uint8_t > bytes;

		unit.object = build_object_name ( asked.folder, unit.source );
		unit.depends = stock::text ( stock::writer ( ).add ( unit.object ).add ( ".d" ).get ( ) );
		unit.stamp = stock::text ( stock::writer ( ).add ( unit.object ).add ( ".stamp" ).get ( ) );
		unit.said = stock::text ( stock::writer ( ).add ( unit.object ).add ( ".said" ).get ( ) );

		if ( own )
			inhouse_compile_arguments ( asked, arguments );
		else
			build_compile_arguments ( asked, unit, arguments );

		unit.command = build_arguments_hash ( own ? stock::text ( INHOUSE_COMPILER ) : tools.clang, arguments );

		bool known = os::file_load ( unit.depends, bytes ) == os::file_error::NONE && depends_read ( reinterpret_cast < const char* > ( bytes.data ( ) ), bytes.count ( ), inputs );

		if ( known && !asked.fresh && build_up_to_date ( unit.object, unit.stamp, unit.command, inputs ) ) {

			stock::list < uint8_t > kept;

			if ( os::file_load ( unit.said, kept ) == os::file_error::NONE )
				diagnostics_read ( reinterpret_cast < const char* > ( kept.data ( ) ), kept.count ( ), out.report );

			out.reused++;

			continue;

		}

		waiting.push ( i );

	}

	if ( tools.found ( ) )
		projects_write ( tools, asked, out );

	if ( own )
		return build_module_inhouse ( asked, waiting, out );

	for ( int32_t first = 0; first < waiting.count ( ); first += BUILD_AT_ONCE ) {

		int32_t amount = stock::min ( BUILD_AT_ONCE, waiting.count ( ) - first );
		os::spawn_hub hub;
		os::process children [ BUILD_AT_ONCE ];

		for ( int32_t k = 0; k < amount; k++ ) {

			build_unit& unit = out.units [ waiting [ first + k ] ];
			os::spawn_settings settings;

			os::file_remove ( unit.stamp );
			settings.program = tools.clang;
			build_compile_arguments ( asked, unit, settings.arguments );
			build_log_command ( settings.program, settings.arguments, out.log );

			if ( !children [ k ].start ( settings, &hub ) ) {

				unit.failed = true;
				out.report.add ( problem_level::ERROR, unit.source.get ( ), 0, 0, "clang could not be started" );

			}

		}

		for ( int32_t k = 0; k < amount; k++ ) {

			build_unit& unit = out.units [ waiting [ first + k ] ];

			if ( unit.failed )
				continue;

			if ( !children [ k ].wait ( BUILD_WAIT ) ) {

				children [ k ].kill ( );
				unit.failed = true;
				out.report.add ( problem_level::ERROR, unit.source.get ( ), 0, 0, "clang took too long and was stopped" );

				continue;

			}

			stock::text said = children [ k ].error_text ( );
			stock::text printed = children [ k ].output_text ( );

			diagnostics_read ( said.get ( ), said.size ( ), out.report );
			diagnostics_read ( printed.get ( ), printed.size ( ), out.report );

			stock::text both ( stock::writer ( ).add ( said ).add ( printed ).get ( ) );

			if ( both.empty ( ) )
				os::file_remove ( unit.said );
			else
				os::file_replace ( unit.said, both.get ( ), both.size ( ) );

			unit.compiled = true;
			out.compiled++;

			if ( children [ k ].exit_code ( ) != 0 ) {

				unit.failed = true;

				if ( out.report.errors == 0 )
					out.report.add ( problem_level::ERROR, unit.source.get ( ), 0, 0, "clang failed without saying why" );

				continue;

			}

			build_stamp_write ( unit.stamp, unit.command );

		}

	}

	for ( const build_unit& unit : out.units )
		if ( unit.failed )
			return false;

	stock::list < stock::text > arguments;
	stock::list < stock::text > inputs;

	build_link_arguments ( asked, out, arguments );

	for ( const build_unit& unit : out.units )
		inputs.push ( unit.object );

	for ( const stock::text& one : asked.links )
		inputs.push ( one );

	uint64_t command = build_arguments_hash ( tools.lld, arguments );
	stock::text stamp ( stock::writer ( ).add ( out.library ).add ( ".stamp" ).get ( ) );

	if ( !asked.fresh && build_up_to_date ( out.library, stamp, command, inputs ) ) {

		out.fine = true;

		return true;

	}

	os::spawn_hub hub;
	os::process linker;
	os::spawn_settings settings;

	os::file_remove ( stamp );
	settings.program = tools.lld;
	settings.arguments = arguments;
	build_log_command ( settings.program, settings.arguments, out.log );

	if ( !linker.start ( settings, &hub ) ) {

		out.report.add ( problem_level::ERROR, out.library.get ( ), 0, 0, "lld could not be started" );

		return false;

	}

	if ( !linker.wait ( BUILD_WAIT ) ) {

		linker.kill ( );
		out.report.add ( problem_level::ERROR, out.library.get ( ), 0, 0, "lld took too long and was stopped" );

		return false;

	}

	stock::text said = linker.error_text ( );
	stock::text printed = linker.output_text ( );

	diagnostics_read ( said.get ( ), said.size ( ), out.report );
	diagnostics_read ( printed.get ( ), printed.size ( ), out.report );

	if ( linker.exit_code ( ) != 0 ) {

		if ( out.report.errors == 0 )
			out.report.add ( problem_level::ERROR, out.library.get ( ), 0, 0, "lld failed without saying why" );

		return false;

	}

	build_stamp_write ( stamp, command );
	out.linked = true;
	out.fine = true;

	return true;

}

bool code::build_module_inhouse ( const build_request& asked, const stock::list < int32_t >& waiting, build_result& out ) {

	bool fine = true;

	for ( int32_t index : waiting )
		fine = inhouse_compile ( asked, out.units [ index ], out ) && fine;

	if ( !fine )
		return false;

	stock::list < stock::text > arguments;
	stock::list < stock::text > inputs;

	inhouse_link_arguments ( asked, out, arguments );

	for ( const build_unit& unit : out.units )
		inputs.push ( unit.object );

	for ( const stock::text& one : asked.links )
		inputs.push ( one );

	uint64_t command = build_arguments_hash ( stock::text ( INHOUSE_LINKER ), arguments );
	stock::text stamp ( stock::writer ( ).add ( out.library ).add ( ".stamp" ).get ( ) );

	if ( !asked.fresh && build_up_to_date ( out.library, stamp, command, inputs ) ) {

		out.fine = true;

		return true;

	}

	os::file_remove ( stamp );
	build_log_command ( stock::text ( INHOUSE_LINKER ), arguments, out.log );

	if ( !inhouse_link ( asked, out, out.report ) )
		return false;

	build_stamp_write ( stamp, command );
	out.linked = true;
	out.fine = true;

	return true;

}

bool code::build_generate ( const build_request& asked, build_result& out, stock::text& generated ) {

	if ( !gather_module ( asked.name.get ( ), asked.sources, out.reflected, out.report, &asked.defines ) )
		return false;

	if ( !asked.tests )
		out.reflected.trials.clear ( );

	stock::writer text;

	emit_module ( out.reflected, text, asked.guarded && asked.compiler == build_compiler::CLANG );
	generated = gather_forward_slashes ( stock::path_join ( asked.folder, stock::text ( stock::writer ( ).add ( asked.name ).add ( BUILD_GENERATED ).get ( ) ) ) );

	if ( !build_write_if_changed ( generated, text.get ( ), text.size ( ) ) ) {

		out.report.add ( problem_level::ERROR, generated.get ( ), 0, 0, "cannot write the generated code" );

		return false;

	}

	return true;

}

void code::build_compile_arguments ( const build_request& asked, const build_unit& unit, stock::list < stock::text >& out ) {

	const char* fixed [ 17 ] = { "--target=x86_64-pc-windows-msvc", "-std=c++20", "-ffreestanding", "-fno-exceptions", "-fno-rtti", "-fno-threadsafe-statics", "-fno-stack-protector", "-mno-stack-arg-probe", "-ffp-contract=off", "-fno-math-errno", "-nostdinc", "-fno-color-diagnostics", "-fno-caret-diagnostics", "-Wall", "-Wno-unknown-attributes", "-Wno-unused-command-line-argument", "-DLATHE_MODULE=1" };
	const char* elf [ 19 ] = { BUILD_LINUX_TARGET, "-std=c++20", "-ffreestanding", "-fno-exceptions", "-fno-rtti", "-fno-threadsafe-statics", "-fno-stack-protector", "-fPIC", "-fdeclspec", "-ffp-contract=off", "-fno-math-errno", "-nostdinc", "-fno-color-diagnostics", "-fno-caret-diagnostics", "-Wall", "-Wno-unknown-attributes", "-Wno-ignored-attributes", "-Wno-unused-command-line-argument", "-DLATHE_MODULE=1" };
	bool windows = os::system_now ( ) == os::system_kind::WINDOWS;

	out.clear ( );

	for ( int32_t i = 0; i < ( windows ? 17 : 19 ); i++ ) {

		stock::text one ( windows ? fixed [ i ] : elf [ i ] );

		if ( !asked.libraries || one != "-nostdinc" )
			out.push ( stock::move ( one ) );

	}

	for ( const source_define& one : asked.defines )
		out.push ( stock::writer ( ).add ( "-D" ).add ( outside_define_words ( one ) ).take ( ) );

	out.push ( stock::text ( "-I" ) );
	out.push ( gather_forward_slashes ( asked.sdk ) );

	for ( const stock::text& folder : asked.includes ) {

		out.push ( stock::text ( "-I" ) );
		out.push ( gather_forward_slashes ( folder ) );

	}

	out.push ( stock::text ( asked.optimize ? "-O2" : "-O0" ) );

	if ( asked.optimize )
		build_places_hidden ( asked, unit, out );

	if ( asked.optimize && !windows )
		out.push ( stock::text ( "-fvisibility=hidden" ) );

	if ( asked.guarded )
		out.push ( stock::text ( BUILD_GUARDS ) );

	if ( asked.debug_info ) {

		out.push ( stock::text ( "-g" ) );

		if ( windows )
			out.push ( stock::text ( "-gcodeview" ) );

	}

	out.push ( stock::text ( "-MD" ) );
	out.push ( stock::text ( "-MF" ) );
	out.push ( unit.depends );
	out.push ( stock::text ( "-c" ) );
	out.push ( unit.source );
	out.push ( stock::text ( "-o" ) );
	out.push ( unit.object );

}

void code::build_places_hidden ( const build_request& asked, const build_unit& unit, stock::list < stock::text >& out ) {

	stock::list < stock::text > folders;

	out.push ( stock::text ( BUILD_ACROSS_FILES ) );
	folders.push ( stock::path_parent ( unit.source ) );

	for ( const stock::text& folder : asked.includes )
		folders.push ( folder );

	for ( const stock::text& folder : folders )
		if ( !folder.empty ( ) )
			out.push ( stock::writer ( ).add ( "-fmacro-prefix-map=" ).add ( gather_forward_slashes ( folder ) ).add ( "/=" ).take ( ) );

}

void code::build_link_arguments ( const build_request& asked, const build_result& made, stock::list < stock::text >& out ) {

	const char* fixed [ 7 ] = { "/nologo", "/dll", "/noentry", "/nodefaultlib", "/machine:x64", "/incremental:no", "/noimplib" };

	out.clear ( );

	if ( os::system_now ( ) != os::system_kind::WINDOWS ) {

		const char* elf [ 6 ] = { "-shared", "-nostdlib", "-z", "noexecstack", "--build-id=none", "--no-undefined" };

		for ( const char* one : elf )
			out.push ( stock::text ( one ) );

		out.push ( stock::text ( "-o" ) );
		out.push ( made.library );

		if ( asked.optimize ) {

			out.push ( stock::text ( "--gc-sections" ) );
			out.push ( stock::text ( "--icf=all" ) );

		}

		if ( !asked.debug_info )
			out.push ( stock::text ( "--strip-all" ) );

		for ( const build_unit& unit : made.units )
			out.push ( unit.object );

		for ( const stock::text& one : asked.links )
			out.push ( one );

		return;

	}

	for ( const char* one : fixed )
		out.push ( stock::text ( one ) );

	out.push ( stock::text ( stock::writer ( ).add ( "/out:" ).add ( made.library ).get ( ) ) );

	if ( asked.debug_info ) {

		out.push ( stock::text ( "/debug" ) );
		out.push ( stock::text ( stock::writer ( ).add ( "/pdb:" ).add ( made.symbols ).get ( ) ) );

	}

	if ( asked.optimize ) {

		out.push ( stock::text ( "/opt:ref" ) );
		out.push ( stock::text ( "/opt:icf" ) );

	}

	for ( const build_unit& unit : made.units )
		out.push ( unit.object );

	for ( const stock::text& one : asked.links )
		out.push ( one );

}

uint64_t code::build_arguments_hash ( const stock::text& program, const stock::list < stock::text >& arguments ) {

	uint64_t hash = stock::hash_bytes ( program.get ( ), program.size ( ), HASH_FIRST );

	for ( const stock::text& one : arguments )
		hash = stock::hash_bytes ( one.get ( ), one.size ( ) + 1, hash );

	return hash;

}

bool code::build_up_to_date ( const stock::text& target, const stock::text& stamp, uint64_t command, const stock::list < stock::text >& inputs ) {

	int64_t built = 0;
	uint64_t before = 0;

	if ( os::file_modified ( target, built ) != os::file_error::NONE || !build_stamp_read ( stamp, before ) || before != command )
		return false;

	for ( const stock::text& input : inputs ) {

		int64_t changed = 0;

		if ( os::file_modified ( input, changed ) != os::file_error::NONE || changed > built )
			return false;

	}

	return true;

}

bool code::build_stamp_read ( const stock::text& stamp, uint64_t& command ) {

	stock::list < uint8_t > bytes;

	if ( os::file_load ( stamp, bytes ) != os::file_error::NONE || bytes.count ( ) != 16 )
		return false;

	command = 0;

	for ( uint8_t letter : bytes ) {

		uint64_t digit = 0;

		if ( letter >= '0' && letter <= '9' )
			digit = letter - '0';
		else if ( letter >= 'a' && letter <= 'f' )
			digit = letter - 'a' + 10;
		else
			return false;

		command = command << 4 | digit;

	}

	return true;

}

bool code::build_stamp_write ( const stock::text& stamp, uint64_t command ) {

	const char* digits = "0123456789abcdef";
	char letters [ 16 ];

	for ( int32_t i = 0; i < 16; i++ )
		letters [ i ] = digits [ ( command >> ( 60 - i * 4 ) ) & 15 ];

	return os::file_replace ( stamp, letters, 16 ) == os::file_error::NONE;

}

bool code::build_write_if_changed ( const stock::text& path, const char* letters, int32_t size ) {

	stock::list < uint8_t > before;

	if ( os::file_load ( path, before ) == os::file_error::NONE && before.count ( ) == size && stock::bytes_equal ( before.data ( ), letters, size ) )
		return true;

	return os::file_replace ( path, letters, size ) == os::file_error::NONE;

}

stock::text code::build_object_name ( const stock::text& folder, const stock::text& source ) {

	stock::writer name;

	name.add ( stock::path_stem ( source ) ).letter ( '-' ).hex ( stock::hash_of ( gather_forward_slashes ( source ) ) & 0xFFFFFFFFull, 8 ).add ( ".o" );

	return stock::path_join ( folder, stock::text ( name.get ( ), name.size ( ) ) );

}

stock::text code::build_absolute ( const stock::text& path ) {

	stock::text here;
	stock::text plain = gather_forward_slashes ( path );

	if ( plain.empty ( ) || stock::path_is_absolute ( plain ) || os::folder_current ( here ) != os::file_error::NONE )
		return gather_forward_slashes ( stock::path_normalize ( plain ) );

	return gather_forward_slashes ( stock::path_normalize ( stock::path_join ( gather_forward_slashes ( here ), plain ) ) );

}

bool code::build_gather_folder ( const stock::text& folder, build_request& into ) {

	stock::list < os::folder_entry > found;
	stock::list < stock::text > picked;

	if ( os::folder_walk ( folder, found ) != os::file_error::NONE )
		return false;

	for ( const os::folder_entry& entry : found )
		if ( !entry.folder && ( entry.name.ends ( ".cpp" ) || gather_is_header ( entry.name ) ) )
			picked.push ( gather_forward_slashes ( stock::path_join ( folder, entry.name ) ) );

	for ( int32_t i = 1; i < picked.count ( ); i++ )
		for ( int32_t j = i; j > 0 && picked [ j ] < picked [ j - 1 ]; j-- )
			stock::swap ( picked [ j ], picked [ j - 1 ] );

	for ( stock::text& one : picked )
		into.sources.push ( stock::move ( one ) );

	stock::text outside = stock::path_join ( folder, stock::text ( OUTSIDE_FILE ) );

	into.includes.push ( folder );

	if ( os::file_exists ( outside ) )
		into.outside = build_absolute ( outside );

	return true;

}

bool code::build_sdk_folder ( stock::text& out ) {

	stock::text program;
	stock::text home;

	if ( os::program_path ( program ) != os::file_error::NONE )
		return false;

	stock::text walk = program;

	for ( int32_t up = 0; up < 8 && !walk.empty ( ); up++ ) {

		walk = stock::path_parent ( walk );

		stock::text sdk = stock::path_join ( walk, stock::text ( "sdk/lathe" ) );

		if ( bringing_fits ( sdk ) ) {

			out = sdk;

			return true;

		}

	}

	return os::folder_settings ( "Lathe", home ) == os::file_error::NONE && bringing_open ( program, home, out );

}

void code::build_log_command ( const stock::text& program, const stock::list < stock::text >& arguments, stock::text& log ) {

	stock::list < char > line;
	stock::writer joined;

	os::spawn_command_line ( program, arguments, line );
	joined.add ( log ).add ( line.data ( ), line.count ( ) ).letter ( '\n' );
	log = stock::text ( joined.get ( ), joined.size ( ) );

}