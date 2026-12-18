#include "workshop/starter/starter.h"
#include "ship/manifest/manifest.h"
#include "os/files/files/files.h"
#include "os/files/folders/folders.h"
#include "os/process/environment/environment.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

bool workshop::starter_make ( const stock::text& folder, const stock::text& name, stock::text& project, stock::text& why ) {

	if ( !ship::manifest_file_name ( name ) ) {

		why = stock::text ( "a project's name must be a plain file name" );

		return false;

	}

	stock::text home = stock::path_join ( folder, name );

	if ( os::file_exists ( home ) ) {

		why = stock::text ( stock::writer ( ).add ( home ).add ( " is already there; pick another name" ).get ( ) );

		return false;

	}

	stock::text project_folder = stock::path_join ( home, "project" );
	stock::text module = stock::path_join ( home, "module" );
	stock::writer project_file;
	stock::writer scene_name;
	stock::writer actions_name;

	scene_name.add ( name ).add ( ".scene" );
	actions_name.add ( name ).add ( ".actions" );
	project_file.add ( "lathe project 1\nname \"" ).add ( name ).add ( "\"\nscene \"" ).add ( scene_name.get ( ) ).add ( "\"\nmodule \"../module\"\nactions \"" ).add ( actions_name.get ( ) ).add ( "\"\nwindow 1280 720" );

	const char* scene =
		"lathe scene 1\n"
		"@1 entity\n"
		"@1 name.value \"Camera\"\n"
		"@1 position.value 0.0 0.0 0.0\n"
		"@1 camera_2d.height 10.0\n"
		"@2 entity\n"
		"@2 name.value \"Floor\"\n"
		"@2 position.value 0.0 0.0 -1.0\n"
		"@2 scale.value 16.0 9.0 1.0\n"
		"@2 shape_2d.kind 0\n"
		"@2 shape_2d.color 0.12 0.13 0.17 1.0\n"
		"@3 entity\n"
		"@3 name.value \"Player\"\n"
		"@3 position.value 0.0 0.0 0.0\n"
		"@3 scale.value 1.0 1.0 1.0\n"
		"@3 shape_2d.kind 1\n"
		"@3 shape_2d.color 0.35 0.7 1.0 1.0\n"
		"@3 game::player.speed 5.0\n";

	const char* actions =
		"lathe actions 1\n"
		"action move stick move\n"
		"bind move keys \"A\" \"D\" \"W\" \"S\"\n"
		"bind move keys \"Left\" \"Right\" \"Up\" \"Down\"\n"
		"bind move stick left_x left_y dead 0.22 flip_y\n"
		"bind move buttons dpad_left dpad_right dpad_up dpad_down\n";

	const char* parts =
		"#pragma once\n"
		"\n"
		"#include \"lathe.h\"\n"
		"\n"
		"namespace game {\n"
		"\n"
		"\tstruct [[lathe::component]] player {\n"
		"\n"
		"\t\tfloat speed = 5.0f;\n"
		"\n"
		"\t};\n"
		"\n"
		"}";

	const char* rules_header =
		"#pragma once\n"
		"\n"
		"#include \"parts/parts.h\"\n"
		"\n"
		"namespace game {\n"
		"\n"
		"\t[[lathe::system ( tick )]]\n"
		"\tvoid rules_move ( lathe::query < lathe::position&, const player& > players, const lathe::input& given, const lathe::tick& now );\n"
		"\n"
		"}";

	const char* rules =
		"#include \"rules/rules.h\"\n"
		"\n"
		"void game::rules_move ( lathe::query < lathe::position&, const player& > players, const lathe::input& given, const lathe::tick& now ) {\n"
		"\n"
		"\tfor ( auto [ at, who ] : players ) {\n"
		"\n"
		"\t\tat.value.x += static_cast < double > ( given.move.x * who.speed ) * now.step;\n"
		"\t\tat.value.y -= static_cast < double > ( given.move.y * who.speed ) * now.step;\n"
		"\n"
		"\t}\n"
		"\n"
		"}";

	project = stock::path_join ( project_folder, stock::text ( stock::writer ( ).add ( name ).add ( ".project" ).get ( ) ) );

	return starter_folder ( folder, why ) && starter_folder ( home, why ) && starter_folder ( project_folder, why ) && starter_folder ( module, why ) && starter_folder ( stock::path_join ( module, "parts" ), why ) && starter_folder ( stock::path_join ( module, "rules" ), why )
		&& starter_write ( project, project_file.get ( ), why )
		&& starter_write ( stock::path_join ( project_folder, stock::text ( scene_name.get ( ) ) ), scene, why )
		&& starter_write ( stock::path_join ( project_folder, stock::text ( actions_name.get ( ) ) ), actions, why )
		&& starter_write ( stock::path_join ( module, "parts/parts.h" ), parts, why )
		&& starter_write ( stock::path_join ( module, "rules/rules.h" ), rules_header, why )
		&& starter_write ( stock::path_join ( module, "rules/rules.cpp" ), rules, why );

}

bool workshop::starter_write ( const stock::text& path, const char* letters, stock::text& why ) {

	if ( os::file_save ( path, letters, stock::length ( letters ) ) == os::file_error::NONE )
		return true;

	why = stock::text ( stock::writer ( ).add ( "cannot write " ).add ( path ).get ( ) );

	return false;

}

bool workshop::starter_folder ( const stock::text& path, stock::text& why ) {

	if ( os::file_is_folder ( path ) || os::folder_create ( path ) == os::file_error::NONE )
		return true;

	why = stock::text ( stock::writer ( ).add ( "cannot make the folder " ).add ( path ).get ( ) );

	return false;

}

bool workshop::starter_default_folder ( stock::text& out ) {

	stock::text home;

	if ( !os::environment_get ( "USERPROFILE", home ) || home.empty ( ) )
		return false;

	stock::writer forward;

	for ( int32_t i = 0; i < home.size ( ); i++ )
		forward.letter ( home [ i ] == '\\' ? '/' : home [ i ] );

	out = stock::path_join ( stock::text ( forward.get ( ), forward.size ( ) ), "Documents/Lathe" );

	return true;

}