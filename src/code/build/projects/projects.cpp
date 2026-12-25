#include "code/build/projects/projects.h"
#include "code/build/workspaces/workspaces.h"
#include "code/build/outside/outside.h"
#include "code/reflect/gather/gather.h"
#include "os/files/folders/folders.h"
#include "os/files/files/files.h"
#include "os/process/machine/machine.h"
#include "stock/strings/writer/writer.h"
#include "stock/codecs/hashing/hashing.h"
#include "stock/formats/json/json.h"
#include "stock/formats/xml/xml.h"
#include "stock/strings/paths/paths.h"

void code::projects_commands ( const toolset& tools, const build_request& asked, const build_result& made, stock::writer& out ) {

	stock::json_writer to;

	to.pretty = true;
	stock::json_begin_list ( to );

	for ( const build_unit& unit : made.units ) {

		stock::list < stock::text > arguments;

		build_compile_arguments ( asked, unit, arguments );
		stock::json_begin_object ( to );
		stock::json_key ( to, "directory" );
		stock::json_write_text ( to, asked.folder.get ( ) );
		stock::json_key ( to, "file" );
		stock::json_write_text ( to, unit.source.get ( ) );
		stock::json_key ( to, "output" );
		stock::json_write_text ( to, unit.object.get ( ) );
		stock::json_key ( to, "arguments" );
		stock::json_begin_list ( to );
		stock::json_write_text ( to, gather_forward_slashes ( tools.clang ).get ( ) );

		for ( const stock::text& one : arguments )
			stock::json_write_text ( to, one.get ( ) );

		stock::json_end ( to );
		stock::json_end ( to );

	}

	stock::json_end ( to );
	out.add ( to.out.get ( ), to.out.size ( ) );

}

void code::projects_studio ( const build_request& asked, const build_result& made, const stock::text& lathe, stock::writer& out ) {

	stock::xml_writer to;
	stock::writer command;
	stock::writer includes;
	stock::writer defines;

	auto element = [ & ] ( const char* name, const char* value ) {

		stock::xml_begin ( to, name );
		stock::xml_write_text ( to, value );
		stock::xml_end ( to );

	};

	command.letter ( '"' ).add ( projects_backslashes ( lathe ) ).add ( "\" build " ).add ( asked.name );

	for ( const stock::text& source : asked.sources )
		command.add ( " \"" ).add ( projects_backslashes ( source ) ).letter ( '"' );

	command.add ( " --out \"" ).add ( projects_backslashes ( asked.folder ) ).letter ( '"' );
	includes.add ( projects_backslashes ( asked.sdk ) );

	for ( const stock::text& folder : asked.includes )
		includes.letter ( ';' ).add ( projects_backslashes ( folder ) );

	defines.add ( "LATHE_MODULE=1" );

	for ( const source_define& one : asked.defines )
		defines.letter ( ';' ).add ( outside_define_words ( one ) );

	to.pretty = true;
	stock::xml_declaration ( to );
	stock::xml_begin ( to, "Project" );
	stock::xml_write_attribute ( to, "DefaultTargets", "Build" );
	stock::xml_write_attribute ( to, "xmlns", "http://schemas.microsoft.com/developer/msbuild/2003" );
	stock::xml_begin ( to, "ItemGroup" );
	stock::xml_write_attribute ( to, "Label", "ProjectConfigurations" );
	stock::xml_begin ( to, "ProjectConfiguration" );
	stock::xml_write_attribute ( to, "Include", "Debug|x64" );
	element ( "Configuration", "Debug" );
	element ( "Platform", "x64" );
	stock::xml_end ( to );
	stock::xml_end ( to );
	stock::xml_begin ( to, "PropertyGroup" );
	stock::xml_write_attribute ( to, "Label", "Globals" );
	element ( "ProjectGuid", projects_guid ( asked.name ).get ( ) );
	element ( "Keyword", "MakeFileProj" );
	element ( "RootNamespace", asked.name.get ( ) );
	stock::xml_end ( to );
	stock::xml_begin ( to, "Import" );
	stock::xml_write_attribute ( to, "Project", "$(VCTargetsPath)\\Microsoft.Cpp.Default.props" );
	stock::xml_end ( to );
	stock::xml_begin ( to, "PropertyGroup" );
	stock::xml_write_attribute ( to, "Label", "Configuration" );
	element ( "ConfigurationType", "Makefile" );
	element ( "PlatformToolset", "v143" );
	stock::xml_end ( to );
	stock::xml_begin ( to, "Import" );
	stock::xml_write_attribute ( to, "Project", "$(VCTargetsPath)\\Microsoft.Cpp.props" );
	stock::xml_end ( to );
	stock::xml_begin ( to, "PropertyGroup" );
	element ( "NMakeBuildCommandLine", command.get ( ) );
	element ( "NMakeReBuildCommandLine", command.get ( ) );
	element ( "NMakeOutput", projects_backslashes ( made.library ).get ( ) );
	element ( "NMakeIncludeSearchPath", includes.get ( ) );
	element ( "NMakePreprocessorDefinitions", defines.get ( ) );
	element ( "AdditionalOptions", "/std:c++20" );
	element ( "LocalDebuggerCommand", projects_backslashes ( projects_windowed ( lathe ) ).get ( ) );
	element ( "LocalDebuggerCommandArguments", asked.launch.empty ( ) ? "--editor" : asked.launch.get ( ) );
	element ( "DebuggerFlavor", "WindowsLocalDebugger" );
	stock::xml_end ( to );
	stock::xml_begin ( to, "ItemGroup" );

	for ( const stock::text& source : asked.sources ) {

		stock::xml_begin ( to, gather_is_header ( source ) ? "ClInclude" : "ClCompile" );
		stock::xml_write_attribute ( to, "Include", projects_backslashes ( source ).get ( ) );
		stock::xml_end ( to );

	}

	stock::xml_end ( to );
	stock::xml_begin ( to, "Import" );
	stock::xml_write_attribute ( to, "Project", "$(VCTargetsPath)\\Microsoft.Cpp.targets" );
	stock::xml_end ( to );
	stock::xml_end ( to );
	out.add ( to.out.get ( ), to.out.size ( ) );

}

stock::text code::projects_guid ( const stock::text& name ) {

	const char* digits = "0123456789ABCDEF";
	uint64_t high = stock::hash_of ( name );
	uint64_t low = stock::hash_fold ( high, stock::hash_of ( stock::text ( "lathe module project" ) ) );
	stock::writer made;

	made.letter ( '{' );

	for ( int32_t i = 0; i < 32; i++ ) {

		uint64_t word = i < 16 ? high : low;
		int32_t shift = 60 - ( i % 16 ) * 4;

		if ( i == 8 || i == 12 || i == 16 || i == 20 )
			made.letter ( '-' );

		made.letter ( digits [ ( word >> shift ) & 15 ] );

	}

	made.letter ( '}' );

	return stock::text ( made.get ( ), made.size ( ) );

}

stock::text code::projects_windowed ( const stock::text& lathe ) {

	if ( !lathe.ends ( ".com" ) )
		return lathe;

	stock::text windowed = stock::text ( stock::writer ( ).add ( lathe.part ( 0, lathe.size ( ) - 4 ) ).add ( ".exe" ).get ( ) );

	return os::file_exists ( windowed ) ? windowed : lathe;

}

void code::projects_solution ( const build_request& asked, stock::writer& out ) {

	stock::text guid = projects_guid ( asked.name );

	out.add ( "Microsoft Visual Studio Solution File, Format Version 12.00\r\n# Visual Studio Version 17\r\nVisualStudioVersion = 17.0.31903.59\r\nMinimumVisualStudioVersion = 10.0.40219.1\r\n" );
	out.add ( "Project(\"" PROJECTS_CPP_KIND "\") = \"" ).add ( asked.name ).add ( "\", \"" ).add ( asked.name ).add ( ".vcxproj\", \"" ).add ( guid ).add ( "\"\r\nEndProject\r\n" );
	out.add ( "Global\r\n\tGlobalSection(SolutionConfigurationPlatforms) = preSolution\r\n\t\tDebug|x64 = Debug|x64\r\n\tEndGlobalSection\r\n\tGlobalSection(ProjectConfigurationPlatforms) = postSolution\r\n" );
	out.add ( "\t\t" ).add ( guid ).add ( ".Debug|x64.ActiveCfg = Debug|x64\r\n\t\t" ).add ( guid ).add ( ".Debug|x64.Build.0 = Debug|x64\r\n" );
	out.add ( "\tEndGlobalSection\r\nEndGlobal\r\n" );

}

stock::text code::projects_solution_path ( const build_request& asked ) {

	return stock::path_join ( asked.folder, stock::text ( stock::writer ( ).add ( stock::path_name ( asked.folder ) ).add ( ".sln" ).get ( ) ) );

}

stock::text code::projects_backslashes ( const stock::text& path ) {

	stock::writer out;

	for ( int32_t i = 0; i < path.size ( ); i++ )
		out.letter ( path [ i ] == '/' ? '\\' : path [ i ] );

	return stock::text ( out.get ( ), out.size ( ) );

}

bool code::projects_write ( const toolset& tools, const build_request& asked, const build_result& made ) {

	stock::writer commands;
	stock::writer studio;
	stock::writer solution;
	stock::writer workspace;
	stock::text lathe;
	stock::writer project_name;

	projects_commands ( tools, asked, made, commands );
	os::program_path ( lathe );
	projects_studio ( asked, made, lathe, studio );
	projects_solution ( asked, solution );
	workspaces_write ( asked, lathe, projects_windowed ( lathe ), os::system_now ( ) == os::system_kind::WINDOWS, workspace );
	project_name.add ( asked.name ).add ( ".vcxproj" );

	bool fine = build_write_if_changed ( stock::path_join ( asked.folder, PROJECTS_COMMANDS ), commands.get ( ), commands.size ( ) );

	fine = build_write_if_changed ( projects_solution_path ( asked ), solution.get ( ), solution.size ( ) ) && fine;
	fine = build_write_if_changed ( workspaces_path ( asked ), workspace.get ( ), workspace.size ( ) ) && fine;

	return build_write_if_changed ( stock::path_join ( asked.folder, stock::text ( project_name.get ( ) ) ), studio.get ( ), studio.size ( ) ) && fine;

}