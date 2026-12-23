#include "code/compile/link/system/system.h"
#include "os/files/files/files.h"
#include "os/files/folders/folders.h"
#include "os/process/environment/environment.h"
#include "stock/strings/paths/paths.h"

bool code::system_version_less ( const stock::text& a, const stock::text& b ) {

	int32_t i = 0;
	int32_t j = 0;

	while ( i < a.size ( ) || j < b.size ( ) ) {

		int64_t x = 0;
		int64_t y = 0;

		while ( i < a.size ( ) && a [ i ] >= '0' && a [ i ] <= '9' )
			x = x * 10 + ( a [ i++ ] - '0' );

		while ( j < b.size ( ) && b [ j ] >= '0' && b [ j ] <= '9' )
			y = y * 10 + ( b [ j++ ] - '0' );

		if ( x != y )
			return x < y;

		while ( i < a.size ( ) && ( a [ i ] < '0' || a [ i ] > '9' ) )
			i++;

		while ( j < b.size ( ) && ( b [ j ] < '0' || b [ j ] > '9' ) )
			j++;

	}

	return false;

}

bool code::system_newest_version ( const stock::text& folder, stock::text& out ) {

	stock::list < os::folder_entry > found;
	bool any = false;

	if ( os::folder_list ( folder, found ) != os::file_error::NONE )
		return false;

	for ( const os::folder_entry& one : found ) {

		if ( !one.folder || one.name.empty ( ) || one.name [ 0 ] < '0' || one.name [ 0 ] > '9' )
			continue;

		if ( !any || system_version_less ( out, one.name ) )
			out = one.name;

		any = true;

	}

	return any;

}

bool code::system_windows_kit ( stock::text& root, stock::text& version ) {

	const char* variables [ 2 ] = { "ProgramFiles(x86)", "ProgramFiles" };

	for ( const char* variable : variables ) {

		stock::text programs;

		if ( !os::environment_get ( variable, programs ) )
			continue;

		stock::text kit = stock::path_join ( stock::path_normalize ( programs ), "Windows Kits/10" );

		if ( system_newest_version ( stock::path_join ( kit, "Lib" ), version ) ) {

			root = kit;

			return true;

		}

	}

	return false;

}

bool code::system_windows_tools ( stock::text& root ) {

	const char* variables [ 2 ] = { "ProgramFiles", "ProgramFiles(x86)" };

	if ( os::environment_get ( "VCToolsInstallDir", root ) )
		return true;

	for ( const char* variable : variables ) {

		stock::text programs;
		stock::text year;
		stock::text version;
		stock::list < os::folder_entry > editions;

		if ( !os::environment_get ( variable, programs ) )
			continue;

		stock::text studio = stock::path_join ( stock::path_normalize ( programs ), "Microsoft Visual Studio" );

		if ( !system_newest_version ( studio, year ) || os::folder_list ( stock::path_join ( studio, year ), editions ) != os::file_error::NONE )
			continue;

		for ( const os::folder_entry& one : editions ) {

			stock::text tools = stock::path_join ( stock::path_join ( stock::path_join ( studio, year ), one.name ), "VC/Tools/MSVC" );

			if ( system_newest_version ( tools, version ) ) {

				root = stock::path_join ( tools, version );

				return true;

			}

		}

	}

	return false;

}

void code::system_add_folder ( const stock::text& folder, stock::list < stock::text >& out ) {

	if ( os::file_is_folder ( folder ) )
		out.push ( folder );

}

void code::system_include_folders ( stock::list < stock::text >& out ) {

	stock::text root;
	stock::text version;

	if ( system_windows_tools ( root ) ) {

		system_add_folder ( stock::path_join ( root, "include" ), out );
		system_add_folder ( stock::path_join ( root, "atlmfc/include" ), out );

	}

	if ( !system_windows_kit ( root, version ) )
		return;

	stock::text headers = stock::path_join ( stock::path_join ( root, "Include" ), version );

	system_add_folder ( stock::path_join ( headers, "ucrt" ), out );
	system_add_folder ( stock::path_join ( headers, "um" ), out );
	system_add_folder ( stock::path_join ( headers, "shared" ), out );
	system_add_folder ( stock::path_join ( headers, "winrt" ), out );
	system_add_folder ( stock::path_join ( headers, "cppwinrt" ), out );

}

void code::system_linux_include_folders ( bool in_c, stock::list < stock::text >& out ) {

	const stock::text shared ( "/usr/include/c++" );
	const stock::text places [ 2 ] = { stock::text ( "/usr/lib/gcc/x86_64-linux-gnu" ), stock::text ( "/usr/lib/clang" ) };
	stock::text version;
	bool own = false;

	if ( !in_c && system_newest_version ( shared, version ) ) {

		stock::text whole = stock::path_join ( shared, version );

		system_add_folder ( whole, out );
		system_add_folder ( stock::path_join ( stock::text ( "/usr/include/x86_64-linux-gnu/c++" ), version ), out );
		system_add_folder ( stock::path_join ( whole, "backward" ), out );

	}

	for ( int32_t i = 0; i < 2 && !own; i++ ) {

		int32_t before = out.count ( );

		if ( system_newest_version ( places [ i ], version ) )
			system_add_folder ( stock::path_join ( stock::path_join ( places [ i ], version ), "include" ), out );

		own = out.count ( ) > before;

	}

	system_add_folder ( stock::text ( "/usr/local/include" ), out );
	system_add_folder ( stock::text ( "/usr/include/x86_64-linux-gnu" ), out );
	system_add_folder ( stock::text ( "/usr/include" ), out );

}

void code::system_library_folders ( stock::list < stock::text >& out ) {

	stock::text root;
	stock::text version;

	if ( system_windows_tools ( root ) ) {

		system_add_folder ( stock::path_join ( root, "lib/x64" ), out );
		system_add_folder ( stock::path_join ( root, "atlmfc/lib/x64" ), out );

	}

	if ( !system_windows_kit ( root, version ) )
		return;

	stock::text libraries = stock::path_join ( stock::path_join ( root, "Lib" ), version );

	system_add_folder ( stock::path_join ( libraries, "um/x64" ), out );
	system_add_folder ( stock::path_join ( libraries, "ucrt/x64" ), out );

}