#include "ship/controls/controls.h"
#include "os/files/files/files.h"
#include "os/files/folders/folders.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

bool ship::controls_path ( const char* program, stock::text& out ) {

	stock::text settings;

	if ( os::folder_settings ( program, settings ) != os::file_error::NONE )
		return false;

	out = stock::path_join ( settings, CONTROLS_FILE );

	return true;

}

bool ship::controls_load ( play::play_state& play, const stock::text& path, stock::text& why ) {

	stock::list < uint8_t > bytes;
	stock::text problem;

	if ( !play.controlled || !os::file_exists ( path ) )
		return true;

	if ( os::file_load ( path, bytes ) == os::file_error::NONE && input::remapping_read ( play.desk, reinterpret_cast < const char* > ( bytes.data ( ) ), bytes.count ( ), problem ) )
		return true;

	why = stock::writer ( ).add ( path ).add ( problem.empty ( ) ? " cannot be read" : ", " ).add ( problem ).take ( );

	return false;

}

bool ship::controls_keep ( player_state& state, const stock::text& path ) {

	play::play_state& shown = match::online_shown ( state.online );
	stock::lines_writer out;

	if ( !shown.controlled || !shown.desk.changed )
		return true;

	shown.desk.changed = false;

	if ( &shown != &state.play )
		state.play.controls = shown.controls;

	input::remapping_changes ( shown.desk, out );

	return path.empty ( ) || ( os::folder_ready ( stock::path_parent ( path ) ) && os::file_replace ( path, out.out.get ( ), out.out.size ( ) ) == os::file_error::NONE );

}