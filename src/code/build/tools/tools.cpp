#include "code/build/tools/tools.h"
#include "os/files/files/files.h"
#include "os/files/folders/folders.h"
#include "os/process/environment/environment.h"
#include "os/process/spawn/spawn.h"
#include "os/process/console/console.h"
#include "os/process/machine/machine.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

bool code::toolset::found ( ) const {

	return !clang.empty ( ) && !lld.empty ( );

}

const char* code::tool_source_name ( tool_source source ) {

	switch ( source ) {

		case tool_source::SETTING: return "the setting";
		case tool_source::ENVIRONMENT: return "the " TOOLS_ENVIRONMENT " variable";
		case tool_source::VISUAL_STUDIO: return "Visual Studio";
		case tool_source::LLVM: return "an LLVM install";
		case tool_source::PATH: return "PATH";
		default: return "nowhere";

	}

}

const char* code::build_compiler_name ( build_compiler which ) {

	return which == build_compiler::LATHE ? "lathe" : "clang";

}

bool code::build_compiler_named ( const char* name, build_compiler& out ) {

	if ( stock::equal ( name, "lathe" ) ) {

		out = build_compiler::LATHE;

		return true;

	}

	if ( stock::equal ( name, "clang" ) ) {

		out = build_compiler::CLANG;

		return true;

	}

	return false;

}

stock::text code::tool_file ( const char* stem ) {

	return stock::writer ( ).add ( stem ).add ( os::program_suffix ( ) ).take ( );

}

const char* code::tool_linker ( ) {

	return os::system_now ( ) == os::system_kind::WINDOWS ? TOOLS_LLD : TOOLS_LLD_ELF;

}

code::tool_places code::tool_places_here ( const char* setting ) {

	tool_places places;
	stock::text value;

	places.setting = setting ? stock::text ( setting ) : stock::text ( );

	if ( os::environment_get ( TOOLS_ENVIRONMENT, value ) )
		places.environment = value;

	if ( os::environment_get ( "ProgramFiles", value ) )
		places.program_folders.push ( stock::path_normalize ( value ) );

	if ( os::environment_get ( "ProgramFiles(x86)", value ) )
		places.program_folders.push ( stock::path_normalize ( value ) );

	if ( os::environment_get ( "ProgramData", value ) )
		places.program_data = stock::path_normalize ( value );

	if ( os::environment_get ( "PATH", value ) )
		places.path = value;

	return places;

}

bool code::tools_same_folder ( const stock::text& a, const stock::text& b ) {

	if ( a.size ( ) != b.size ( ) )
		return false;

	for ( int32_t i = 0; i < a.size ( ); i++ )
		if ( stock::lower ( a [ i ] ) != stock::lower ( b [ i ] ) )
			return false;

	return true;

}

void code::tools_look ( const stock::text& folder, tool_source source, toolset& into ) {

	if ( folder.empty ( ) )
		return;

	stock::text clean = stock::path_normalize ( folder );

	while ( clean.size ( ) > 3 && clean.ends ( "/" ) )
		clean = clean.part ( 0, clean.size ( ) - 1 );

	for ( const tool_look& done : into.looked )
		if ( tools_same_folder ( done.folder, clean ) )
			return;

	tool_look& look = into.looked.emplace ( );

	look.folder = clean;
	look.source = source;
	stock::text clang = stock::path_join ( clean, tool_file ( TOOLS_CLANG ) );
	stock::text lld = stock::path_join ( clean, tool_file ( tool_linker ( ) ) );

	look.clang = os::file_exists ( clang ) && !os::file_is_folder ( clang );
	look.lld = os::file_exists ( lld ) && !os::file_is_folder ( lld );

	if ( into.found ( ) || !look.clang || !look.lld )
		return;

	into.folder = clean;
	into.source = source;
	into.clang = clang;
	into.lld = lld;

	if ( os::file_exists ( stock::path_join ( clean, tool_file ( TOOLS_CLANG_CL ) ) ) )
		into.clang_cl = stock::path_join ( clean, tool_file ( TOOLS_CLANG_CL ) );

}

bool code::tools_install_path ( const char* json, int32_t size, stock::text& out ) {

	const char* key = "\"installationPath\"";
	int32_t key_size = stock::length ( key );
	stock::text whole ( json, size );
	stock::list < char > made;
	int32_t at = -1;

	out = stock::text ( );

	for ( int32_t from = whole.find ( key ); from >= 0 && at < 0; from = whole.find ( key, from + 1 ) ) {

		int32_t next = from + key_size;

		while ( next < size && ( json [ next ] == ' ' || json [ next ] == '\t' || json [ next ] == '\r' || json [ next ] == '\n' ) )
			next++;

		if ( next >= size || json [ next ] != ':' )
			continue;

		next++;

		while ( next < size && ( json [ next ] == ' ' || json [ next ] == '\t' || json [ next ] == '\r' || json [ next ] == '\n' ) )
			next++;

		if ( next < size && json [ next ] == '"' )
			at = next;

	}

	if ( at < 0 )
		return false;

	for ( at++; at < size && json [ at ] != '"'; at++ ) {

		char letter = json [ at ];

		if ( letter == '\\' && at + 1 < size ) {

			at++;
			letter = json [ at ] == '\\' || json [ at ] == '/' ? '/' : json [ at ];

		}

		made.push ( letter == '\\' ? '/' : letter );

	}

	if ( at >= size || made.empty ( ) )
		return false;

	out = stock::path_normalize ( stock::text ( made.data ( ), made.count ( ) ) );

	return true;

}

void code::tools_visual_studio_root ( const stock::text& root, toolset& into ) {

	tools_look ( stock::path_join ( root, "VC/Tools/Llvm/x64/bin" ), tool_source::VISUAL_STUDIO, into );
	tools_look ( stock::path_join ( root, "VC/Tools/Llvm/bin" ), tool_source::VISUAL_STUDIO, into );

}

void code::tools_visual_studio ( const tool_places& places, toolset& into ) {

	stock::list < os::folder_entry > instances;

	if ( !places.program_data.empty ( ) && os::folder_list ( stock::path_join ( places.program_data, "Microsoft/VisualStudio/Packages/_Instances" ), instances ) == os::file_error::NONE ) {

		for ( const os::folder_entry& instance : instances ) {

			stock::list < uint8_t > state;
			stock::text root;
			stock::text file = stock::path_join ( stock::path_join ( places.program_data, "Microsoft/VisualStudio/Packages/_Instances" ), instance.name );

			if ( !instance.folder || os::file_load ( stock::path_join ( file, "state.json" ), state ) != os::file_error::NONE )
				continue;

			if ( tools_install_path ( reinterpret_cast < const char* > ( state.data ( ) ), state.count ( ), root ) )
				tools_visual_studio_root ( root, into );

		}

	}

	for ( const stock::text& programs : places.program_folders ) {

		stock::text studio = stock::path_join ( programs, "Microsoft Visual Studio" );
		stock::list < os::folder_entry > years;

		if ( os::folder_list ( studio, years ) != os::file_error::NONE )
			continue;

		for ( int32_t i = years.count ( ) - 1; i >= 0; i-- ) {

			stock::list < os::folder_entry > editions;
			stock::text year = stock::path_join ( studio, years [ i ].name );

			if ( !years [ i ].folder || years [ i ].name.empty ( ) || years [ i ].name [ 0 ] < '0' || years [ i ].name [ 0 ] > '9' || os::folder_list ( year, editions ) != os::file_error::NONE )
				continue;

			for ( const os::folder_entry& edition : editions ) {

				stock::text edition_root = stock::path_join ( year, edition.name );

				if ( edition.folder && os::file_is_folder ( stock::path_join ( edition_root, "VC" ) ) )
					tools_visual_studio_root ( edition_root, into );

			}

		}

	}

}

bool code::tools_find ( const tool_places& places, toolset& out ) {

	out = toolset ( );

	if ( !places.setting.empty ( ) ) {

		tools_look ( places.setting, tool_source::SETTING, out );
		tools_look ( stock::path_join ( places.setting, "bin" ), tool_source::SETTING, out );

	}

	if ( !places.environment.empty ( ) ) {

		tools_look ( places.environment, tool_source::ENVIRONMENT, out );
		tools_look ( stock::path_join ( places.environment, "bin" ), tool_source::ENVIRONMENT, out );

	}

	tools_visual_studio ( places, out );

	for ( const stock::text& programs : places.program_folders )
		tools_look ( stock::path_join ( programs, "LLVM/bin" ), tool_source::LLVM, out );

	int32_t at = 0;

	while ( at < places.path.size ( ) ) {

		const char separator [ 2 ] = { os::path_list_separator ( ), 0 };
		int32_t end = places.path.find ( separator, at );

		if ( end < 0 )
			end = places.path.size ( );

		stock::writer part;

		for ( int32_t i = at; i < end; i++ )
			if ( places.path [ i ] != '"' )
				part.letter ( places.path [ i ] );

		if ( !part.empty ( ) )
			tools_look ( part.take ( ), tool_source::PATH, out );

		at = end + 1;

	}

	return out.found ( );

}

stock::text code::tools_version_of ( const stock::text& output, const char* mark ) {

	int32_t at = output.find ( mark );

	if ( at < 0 )
		return stock::text ( );

	at += stock::length ( mark );

	int32_t end = at;

	while ( end < output.size ( ) && output [ end ] != ' ' && output [ end ] != '\r' && output [ end ] != '\n' && output [ end ] != '\t' )
		end++;

	return output.part ( at, end - at );

}

bool code::tools_versions ( toolset& set ) {

	if ( !set.found ( ) )
		return false;

	const stock::text* programs [ 2 ] = { &set.clang, &set.lld };
	stock::text* versions [ 2 ] = { &set.clang_version, &set.lld_version };
	const char* marks [ 2 ] = { "version ", "LLD " };
	os::spawn_hub hub;
	os::process children [ 2 ];

	for ( int32_t i = 0; i < 2; i++ ) {

		os::spawn_settings settings;

		settings.program = *programs [ i ];
		settings.arguments.push ( "--version" );
		children [ i ].start ( settings, &hub );

	}

	bool fine = true;

	for ( int32_t i = 0; i < 2; i++ ) {

		if ( !children [ i ].wait ( TOOLS_VERSION_WAIT ) || children [ i ].exit_code ( ) != 0 ) {

			fine = false;

			continue;

		}

		*versions [ i ] = tools_version_of ( children [ i ].output_text ( ), marks [ i ] );
		fine = fine && !versions [ i ]->empty ( );

	}

	return fine;

}

stock::text code::tools_report ( const toolset& set ) {

	stock::writer out;

	out.add ( "Lathe doctor: tools for game code\n\n" );

	if ( set.found ( ) ) {

		out.add ( "  clang     " ).add ( set.clang_version.empty ( ) ? "unknown version" : set.clang_version.get ( ) ).add ( "  " ).add ( set.clang ).letter ( '\n' );
		out.add ( "  lld       " ).add ( set.lld_version.empty ( ) ? "unknown version" : set.lld_version.get ( ) ).add ( "  " ).add ( set.lld ).letter ( '\n' );

		if ( !set.clang_cl.empty ( ) )
			out.add ( "  clang-cl  " ).add ( set.clang_cl ).letter ( '\n' );

		out.add ( "  found through " ).add ( tool_source_name ( set.source ) ).add ( "\n\n" );

	}

	out.add ( "Looked in, in order:\n" );

	if ( set.looked.empty ( ) )
		out.add ( "  nowhere: no setting, no " TOOLS_ENVIRONMENT ", no Visual Studio, no LLVM install and no PATH\n" );

	for ( const tool_look& look : set.looked ) {

		out.add ( "  " ).add ( look.folder ).add ( "  (" ).add ( tool_source_name ( look.source ) ).add ( "): " );

		if ( look.clang && look.lld )
			out.add ( tools_same_folder ( look.folder, set.folder ) ? "clang and lld, used" : "clang and lld" );
		else if ( look.clang )
			out.add ( "clang but no lld" );
		else if ( look.lld )
			out.add ( "lld but no clang" );
		else
			out.add ( "nothing" );

		out.letter ( '\n' );

	}

	if ( set.found ( ) && !set.clang_version.empty ( ) && !set.lld_version.empty ( ) ) {

		out.add ( "\nEverything needed to build game code is here.\n" );

	} else if ( set.found ( ) ) {

		out.add ( "\nclang and lld were found but did not report their versions; they may be damaged. Repair the install they came from.\n" );

	} else {

		out.add ( "\nclang and lld were not found, so game code cannot be built. Install one of:\n" );

		if ( os::system_now ( ) == os::system_kind::WINDOWS ) {

			out.add ( "  Visual Studio 2022 or later (any edition, Build Tools included) with the component \"C++ Clang Compiler for Windows\"\n" );
			out.add ( "  LLVM for Windows from llvm.org, into its default folder\n" );

		} else {

			out.add ( "  the clang and lld packages of this system, so that clang and ld.lld are on PATH\n" );

		}

		out.add ( "or set " TOOLS_ENVIRONMENT " to a folder that holds " ).add ( tool_file ( TOOLS_CLANG ) ).add ( " and " ).add ( tool_file ( tool_linker ( ) ) ).add ( ".\n" );

	}

	return out.take ( );

}

int32_t code::doctor_run ( const char* setting ) {

	toolset set;

	tools_find ( tool_places_here ( setting ), set );
	tools_versions ( set );

	stock::text report = tools_report ( set );

	os::console_write ( report.get ( ), report.size ( ) );

	return set.found ( ) && !set.clang_version.empty ( ) ? 0 : 1;

}