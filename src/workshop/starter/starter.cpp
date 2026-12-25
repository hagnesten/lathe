#include "workshop/starter/starter.h"
#include "workshop/roaming/roaming.h"
#include "ship/manifest/manifest.h"
#include "os/files/files/files.h"
#include "os/files/folders/folders.h"
#include "os/process/environment/environment.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

bool workshop::starter_make ( const stock::text& folder, const stock::text& name, stock::text& project, stock::text& why, const starter_kit* kit ) {

	const starter_kit& from = kit ? *kit : roaming_kit;

	if ( !ship::manifest_file_name ( name ) ) {

		why = stock::text ( "a project's name must be a plain file name" );

		return false;

	}

	stock::text home = stock::path_join ( folder, name );

	if ( os::file_exists ( home ) ) {

		why = stock::writer ( ).add ( home ).add ( " is already there; pick another name" ).take ( );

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

	project = stock::path_join ( project_folder, stock::writer ( ).add ( name ).add ( ".lathe" ).take ( ) );

	return starter_folder ( folder, why ) && starter_folder ( home, why ) && starter_folder ( project_folder, why ) && starter_folder ( module, why ) && starter_folder ( stock::path_join ( module, "parts" ), why ) && starter_folder ( stock::path_join ( module, "rules" ), why )
		&& starter_write ( project, project_file.get ( ), why )
		&& starter_write ( stock::path_join ( project_folder, stock::text ( scene_name.get ( ) ) ), from.scene, why )
		&& starter_write ( stock::path_join ( project_folder, stock::text ( actions_name.get ( ) ) ), from.actions, why )
		&& starter_write ( stock::path_join ( module, "parts/parts.h" ), from.parts, why )
		&& starter_write ( stock::path_join ( module, "rules/rules.h" ), from.header, why )
		&& starter_write ( stock::path_join ( module, "rules/rules.cpp" ), from.rules, why );

}

bool workshop::starter_write ( const stock::text& path, const char* letters, stock::text& why ) {

	if ( os::file_save ( path, letters, stock::length ( letters ) ) == os::file_error::NONE )
		return true;

	why = stock::writer ( ).add ( "cannot write " ).add ( path ).take ( );

	return false;

}

bool workshop::starter_folder ( const stock::text& path, stock::text& why ) {

	if ( os::file_is_folder ( path ) || os::folder_create ( path ) == os::file_error::NONE )
		return true;

	why = stock::writer ( ).add ( "cannot make the folder " ).add ( path ).take ( );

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