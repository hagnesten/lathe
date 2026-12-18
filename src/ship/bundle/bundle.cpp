#include "ship/bundle/bundle.h"
#include "ship/player/player.h"
#include "code/build/driver/driver.h"
#include "os/files/files/files.h"
#include "os/files/folders/folders.h"
#include "os/process/subsystem/subsystem.h"
#include "stock/formats/lines/lines.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

bool ship::ship_make ( const ship_request& asked, const code::toolset& tools, ship_result& result ) {

	result = ship_result ( );

	if ( !manifest_file_name ( asked.name ) )
		return ship_fail ( result, "a game's name must be a plain file name: ", asked.name );

	if ( asked.scene_text.empty ( ) && ( !os::file_exists ( asked.scene ) || os::file_is_folder ( asked.scene ) ) )
		return ship_fail ( result, "there is no scene file ", asked.scene );

	if ( !os::file_is_folder ( asked.module ) )
		return ship_fail ( result, "there is no module folder ", asked.module );

	if ( !asked.actions.empty ( ) && !os::file_exists ( asked.actions ) )
		return ship_fail ( result, "there is no action file ", asked.actions );

	if ( !os::file_exists ( asked.program ) )
		return ship_fail ( result, "there is no player program ", asked.program );

	code::build_request wanted;
	code::build_result made;

	wanted.name = stock::text ( "game" );
	wanted.folder = asked.build;
	wanted.sdk = asked.sdk;
	wanted.optimize = true;
	wanted.debug_info = false;

	if ( !code::build_gather_folder ( asked.module, wanted ) || wanted.sources.empty ( ) )
		return ship_fail ( result, "the module folder has no game code: ", asked.module );

	if ( !code::build_module ( tools, wanted, made ) ) {

		result.report = made.report;

		return ship_fail ( result, "the module did not build in ", asked.module );

	}

	if ( !os::file_is_folder ( asked.out ) && !code::build_make_folder ( asked.out ) )
		return ship_fail ( result, "cannot make the folder ", asked.out );

	game_manifest game;
	stock::writer program_name;

	program_name.add ( asked.name ).add ( ".exe" );
	game.name = asked.name;
	game.scene = stock::path_name ( asked.scene );
	game.module = stock::text ( BUNDLE_MODULE );
	game.actions = asked.actions.empty ( ) ? stock::text ( ) : stock::path_name ( asked.actions );
	game.width = asked.width;
	game.height = asked.height;

	if ( !manifest_file_name ( game.scene ) || ( !asked.actions.empty ( ) && !manifest_file_name ( game.actions ) ) )
		return ship_fail ( result, "the scene and action files need plain names: ", asked.scene );

	if ( !ship_copy ( made.library, asked.out, game.module, result ) || !ship_copy ( asked.program, asked.out, stock::text ( program_name.get ( ), program_name.size ( ) ), result ) )
		return false;

	stock::text marked;

	if ( !os::subsystem_set ( stock::path_join ( asked.out, stock::text ( program_name.get ( ), program_name.size ( ) ) ), true, marked ) )
		return ship_fail ( result, "cannot make the game a windowed program: ", marked );

	if ( asked.scene_text.empty ( ) ) {

		if ( !ship_copy ( asked.scene, asked.out, game.scene, result ) )
			return false;

	} else {

		stock::text written = stock::path_join ( asked.out, game.scene );

		if ( os::file_replace ( written, asked.scene_text.get ( ), asked.scene_text.size ( ) ) != os::file_error::NONE )
			return ship_fail ( result, "cannot write ", written );

		result.files.push ( written );

	}

	if ( !asked.actions.empty ( ) && !ship_copy ( asked.actions, asked.out, game.actions, result ) )
		return false;

	stock::lines_writer written;
	stock::writer manifest_name;

	manifest_write ( game, written );
	manifest_name.add ( asked.name ).add ( MANIFEST_EXTENSION );
	result.game = stock::path_join ( asked.out, stock::text ( manifest_name.get ( ), manifest_name.size ( ) ) );

	if ( os::file_replace ( result.game, written.out.get ( ), written.out.size ( ) ) != os::file_error::NONE )
		return ship_fail ( result, "cannot write ", result.game );

	result.files.push ( result.game );

	player_state trial;
	stock::text why;

	if ( !player_open ( trial, result.game, why ) || !player_ticks ( trial, BUNDLE_CHECK_TICKS, nullptr ) )
		return ship_fail ( result, "the shipped game does not run: ", why.empty ( ) ? trial.play.problem : why );

	result.hash = player_hash ( trial );
	result.fine = true;

	return true;

}

bool ship::ship_fail ( ship_result& result, const char* what, const stock::text& detail ) {

	result.fine = false;
	result.problem = stock::text ( stock::writer ( ).add ( what ).add ( detail ).get ( ) );

	return false;

}

bool ship::ship_copy ( const stock::text& from, const stock::text& folder, const stock::text& name, ship_result& result ) {

	stock::text to = stock::path_join ( folder, name );

	if ( os::file_copy ( from, to, true ) != os::file_error::NONE )
		return ship_fail ( result, "cannot copy into ", to );

	result.files.push ( to );

	return true;

}