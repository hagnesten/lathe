#include "tests/build_tests/build_tests.h"
#include "code/build/tools/tools.h"
#include "os/files/files/files.h"
#include "os/files/folders/folders.h"
#include "os/process/console/console.h"
#include "os/process/machine/machine.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

void tests::build_skipped ( const char* test, const char* why ) {

	skip_now ( why );

}

void tests::build_tools_skipped ( const char* test ) {

	stock::writer why;

	why.add ( code::tool_file ( TOOLS_CLANG ) ).add ( " and " ).add ( code::tool_file ( code::tool_linker ( ) ) );
	why.add ( os::system_now ( ) == os::system_kind::WINDOWS ? " are not installed" : " were not found on PATH" );
	build_skipped ( test, why.take ( ).get ( ) );

}

bool tests::build_write ( const stock::text& root, const char* relative, const char* content ) {

	stock::text path = stock::path_join ( root, relative );

	os::folder_create ( stock::path_parent ( path ) );

	return os::file_save ( path, content, stock::length ( content ) ) == os::file_error::NONE;

}

void tests::tools_are_found_on_path ( check& report ) {

	stock::text root;

	if ( !report.expect ( os::folder_temp_make ( "lathe-tools-path", root ) == os::file_error::NONE, "a test folder is made" ) )
		return;

	stock::text clang = code::tool_file ( TOOLS_CLANG );
	stock::text linker = code::tool_file ( code::tool_linker ( ) );
	bool made = build_write ( root, stock::path_join ( "only clang", clang ).get ( ), "" );

	made = build_write ( root, stock::path_join ( "both", clang ).get ( ), "" ) && made;
	made = build_write ( root, stock::path_join ( "both", linker ).get ( ), "" ) && made;
	report.expect ( made, "the made-up folders are written" );

	code::tool_places places;
	code::toolset set;
	stock::writer path;

	path.add ( root ).add ( "/missing" ).letter ( os::path_list_separator ( ) ).add ( root ).add ( "/only clang" ).letter ( os::path_list_separator ( ) ).letter ( os::path_list_separator ( ) ).add ( root ).add ( "/both" );
	places.path = path.take ( );
	report.expect ( code::tools_find ( places, set ) && set.source == code::tool_source::PATH, "the tools are found on PATH" );
	report.same ( set.folder, stock::path_join ( root, "both" ).get ( ), "in the first folder that holds both" );
	report.expect ( set.clang.ends ( clang.get ( ) ) && set.lld.ends ( linker.get ( ) ), "named as this system names them" );
	report.expect ( set.looked.count ( ) == 3 && set.looked [ 1 ].clang && !set.looked [ 1 ].lld, "every folder is listed, the one with only clang as such" );
	os::file_remove ( stock::path_join ( root, stock::path_join ( "both", linker ).get ( ) ) );
	report.expect ( !code::tools_find ( places, set ), "nothing is found when the linker is missing" );
	report.expect ( os::folder_remove_tree ( root ) == os::file_error::NONE, "the test folder is removed" );

}

void tests::tools_search_follows_the_order ( check& report ) {

	stock::text root;

	if ( os::system_now ( ) != os::system_kind::WINDOWS ) {

		report.skip ( "the search through Visual Studio and LLVM installs is the Windows search; tools_are_found_on_path covers this system" );

		return;

	}

	if ( !report.expect ( os::folder_temp_make ( "lathe-tools", root ) == os::file_error::NONE, "a test folder is made" ) )
		return;

	stock::writer state;
	stock::text windows_root = root;

	for ( int32_t i = 0; i < windows_root.size ( ); i++ )
		if ( windows_root.letters [ i ] == '/' )
			windows_root.letters [ i ] = '\\';

	state.add ( "{\"icon\":{\"fileName\":\"product.svg\"},\"installationPath\" : \"" );

	for ( int32_t i = 0; i < windows_root.size ( ); i++ ) {

		if ( windows_root [ i ] == '\\' )
			state.letter ( '\\' );

		state.letter ( windows_root [ i ] );

	}

	state.add ( "\\\\studio\\\\Custom\",\"other\":1}" );

	const char* tools [ ] = { "setting/clang.exe", "setting/lld-link.exe", "env/bin/clang.exe", "env/bin/lld-link.exe", "studio/Custom/VC/Tools/Llvm/x64/bin/clang.exe", "studio/Custom/VC/Tools/Llvm/x64/bin/lld-link.exe", "programs/Microsoft Visual Studio/2022/Community/VC/Tools/Llvm/x64/bin/clang.exe", "programs/Microsoft Visual Studio/2022/Community/VC/Tools/Llvm/x64/bin/lld-link.exe", "programs/LLVM/bin/clang.exe", "programs/LLVM/bin/lld-link.exe", "path one/clang.exe", "path two/clang.exe", "path two/lld-link.exe" };
	bool made = build_write ( root, "data/Microsoft/VisualStudio/Packages/_Instances/abc/state.json", state.get ( ) );

	for ( const char* tool : tools )
		made = build_write ( root, tool, "" ) && made;

	report.expect ( made, "the made-up tree is written" );

	code::tool_places places;
	code::toolset set;
	stock::writer path;

	path.add ( windows_root ).add ( "\\path one;\"" ).add ( root ).add ( "/path two\";;" );
	places.setting = stock::path_join ( root, "setting" );
	places.environment = stock::path_join ( root, "env" );
	places.program_folders.push ( stock::path_join ( root, "programs" ) );
	places.program_data = stock::path_join ( root, "data" );
	places.path = path.take ( );

	report.expect ( code::tools_find ( places, set ), "the setting is found" );
	report.expect ( set.source == code::tool_source::SETTING, "the setting comes first" );
	report.same ( set.folder, stock::path_join ( root, "setting" ).get ( ), "from the setting's folder" );
	report.expect ( !set.looked.empty ( ) && set.looked [ 0 ].source == code::tool_source::SETTING, "the setting is looked in first" );
	report.expect ( set.looked.count ( ) > 8 && set.looked.back ( ).source == code::tool_source::PATH, "every place is listed, PATH last" );

	places.setting = stock::text ( );
	code::tools_find ( places, set );
	report.expect ( set.source == code::tool_source::ENVIRONMENT, "then the environment" );
	report.same ( set.folder, stock::path_join ( root, "env/bin" ).get ( ), "with its bin folder" );

	places.environment = stock::text ( );
	code::tools_find ( places, set );
	report.expect ( set.source == code::tool_source::VISUAL_STUDIO, "then Visual Studio" );
	report.same ( set.folder, stock::path_join ( root, "studio/Custom/VC/Tools/Llvm/x64/bin" ).get ( ), "from the install named in its setup file" );

	os::file_remove ( stock::path_join ( root, "data/Microsoft/VisualStudio/Packages/_Instances/abc/state.json" ) );
	code::tools_find ( places, set );
	report.expect ( set.source == code::tool_source::VISUAL_STUDIO, "Visual Studio is found without a setup file" );
	report.same ( set.folder, stock::path_join ( root, "programs/Microsoft Visual Studio/2022/Community/VC/Tools/Llvm/x64/bin" ).get ( ), "in its well-known folder" );

	os::folder_remove_tree ( stock::path_join ( root, "programs/Microsoft Visual Studio" ) );
	code::tools_find ( places, set );
	report.expect ( set.source == code::tool_source::LLVM, "then an LLVM install" );

	os::folder_remove_tree ( stock::path_join ( root, "programs/LLVM" ) );
	code::tools_find ( places, set );
	report.expect ( set.source == code::tool_source::PATH, "then PATH" );
	report.same ( set.folder, stock::path_join ( root, "path two" ).get ( ), "skipping a folder with clang but no lld" );

	bool half = false;

	for ( const code::tool_look& look : set.looked )
		half = half || ( look.clang && !look.lld && look.folder == stock::path_join ( root, "path one" ) );

	report.expect ( half, "the folder with only clang is reported as such" );

	os::file_remove ( stock::path_join ( root, "path two/lld-link.exe" ) );
	report.expect ( !code::tools_find ( places, set ), "nothing is found when lld is missing everywhere" );

	stock::text told = code::tools_report ( set );

	report.expect ( told.find ( "were not found" ) >= 0, "the report says the tools are missing" );
	report.expect ( told.find ( "C++ Clang Compiler for Windows" ) >= 0, "and what to install" );
	report.expect ( told.find ( "clang but no lld" ) >= 0, "and what each place held" );
	report.expect ( os::folder_remove_tree ( root ) == os::file_error::NONE, "the test folder is removed" );

}

void tests::tools_read_the_visual_studio_setup_file ( check& report ) {

	stock::text found;
	const char* plain = "{\"installationPath\":\"C:\\\\Program Files\\\\Microsoft Visual Studio\\\\2022\\\\Community\"}";
	const char* spaced = "{ \"a\": \"installationPath\", \"installationPath\" :\n \"D:\\/Tools\\\\VS\" }";
	const char* broken [ ] = { "", "{}", "{\"installationPath\"", "{\"installationPath\":", "{\"installationPath\":\"C:\\\\cut", "{\"installationPath\":12}", "{\"installationPath\":\"\"}" };

	report.expect ( code::tools_install_path ( plain, stock::length ( plain ), found ), "a plain setup file is read" );
	report.same ( found, "C:/Program Files/Microsoft Visual Studio/2022/Community", "the install path comes back with forward slashes" );
	report.expect ( code::tools_install_path ( spaced, stock::length ( spaced ), found ), "spaces and escaped slashes are read" );
	report.same ( found, "D:/Tools/VS", "the escaped path is undone" );

	for ( const char* bad : broken )
		report.expect ( !code::tools_install_path ( bad, stock::length ( bad ), found ) && found.empty ( ), "a broken setup file is refused" );

}

void tests::tools_found_here_report_their_versions ( check& report ) {

	code::toolset set;

	if ( !code::tools_find ( code::tool_places_here ( nullptr ), set ) ) {

		build_tools_skipped ( "tools_found_here_report_their_versions" );

		return;

	}

	report.expect ( code::tools_versions ( set ), "clang and lld report their versions" );
	report.expect ( !set.clang_version.empty ( ) && set.clang_version [ 0 ] >= '1' && set.clang_version [ 0 ] <= '9', "the clang version is a number" );
	report.expect ( !set.lld_version.empty ( ) && set.lld_version [ 0 ] >= '1' && set.lld_version [ 0 ] <= '9', "the lld version is a number" );
	report.expect ( code::tools_report ( set ).find ( "Everything needed" ) >= 0, "the report says all is well" );

}

void tests::build_tests ( suite& into ) {

	into.add ( "tools_search_follows_the_order", tools_search_follows_the_order );
	into.add ( "tools_are_found_on_path", tools_are_found_on_path );
	into.add ( "tools_read_the_visual_studio_setup_file", tools_read_the_visual_studio_setup_file );
	into.add ( "tools_found_here_report_their_versions", tools_found_here_report_their_versions );

}