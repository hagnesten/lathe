#include "program/reopening/reopening.h"
#include "os/files/files/files.h"
#include "os/files/folders/folders.h"
#include "stock/formats/lines/lines.h"
#include "stock/math/scalar/scalar.h"
#include "stock/strings/paths/paths.h"
#include "workshop/arranging/arranging.h"

bool program::window_frame::operator== ( const window_frame& other ) const {

	return x == other.x && y == other.y && width == other.width && height == other.height && maximized == other.maximized;

}

bool program::reopening_file ( stock::text& out ) {

	stock::text settings;

	if ( os::folder_settings ( "Lathe", settings ) != os::file_error::NONE )
		return false;

	out = stock::path_join ( settings, REOPENING_FILE );

	return true;

}

bool program::reopening_read ( const stock::text& path, window_frame& out ) {

	stock::list < uint8_t > bytes;
	stock::lines_document read;
	window_frame found;
	bool placed = false;

	if ( os::file_load ( path, bytes ) != os::file_error::NONE )
		return false;

	stock::lines_read ( reinterpret_cast < const char* > ( bytes.data ( ) ), bytes.count ( ), read );

	for ( int32_t line = 0; line < stock::lines_count ( read ); line++ ) {

		int32_t values [ 4 ] = { };
		int32_t count = 0;

		for ( int32_t i = 0; i < 4; i++ ) {

			const stock::lines_token* value = stock::lines_token_at ( read, line, i + 1 );

			if ( value && value->kind == stock::lines_kind::NUMBER && value->whole && value->integer > -1000000 && value->integer < 1000000 )
				values [ count++ ] = static_cast < int32_t > ( value->integer );

		}

		if ( stock::lines_word_is ( read, line, 0, "place" ) && count == 4 ) {

			found.x = values [ 0 ];
			found.y = values [ 1 ];
			found.width = values [ 2 ];
			found.height = values [ 3 ];
			placed = found.width > 0 && found.height > 0;

		}

		if ( stock::lines_word_is ( read, line, 0, "maximized" ) && count == 1 )
			found.maximized = values [ 0 ] != 0;

	}

	if ( placed )
		out = found;

	return placed;

}

bool program::reopening_keep ( const stock::text& path, const window_frame& frame ) {

	stock::lines_writer lines;
	stock::text folder = stock::path_parent ( path );

	stock::lines_word ( lines, "lathe" );
	stock::lines_word ( lines, "window" );
	stock::lines_integer ( lines, 1 );
	stock::lines_end ( lines );
	stock::lines_word ( lines, "place" );
	stock::lines_integer ( lines, frame.x );
	stock::lines_integer ( lines, frame.y );
	stock::lines_integer ( lines, frame.width );
	stock::lines_integer ( lines, frame.height );
	stock::lines_end ( lines );
	stock::lines_word ( lines, "maximized" );
	stock::lines_integer ( lines, frame.maximized ? 1 : 0 );
	stock::lines_end ( lines );

	if ( !os::file_is_folder ( folder ) && os::folder_create ( folder ) != os::file_error::NONE )
		return false;

	return os::file_replace ( path, lines.out.get ( ), lines.out.size ( ) ) == os::file_error::NONE;

}

program::window_frame program::reopening_fit ( const window_frame& wanted, const stock::list < os::monitor >& monitors ) {

	window_frame made = wanted;
	int32_t nearest = os::monitors_nearest ( monitors, wanted.x, wanted.y, wanted.width, wanted.height );

	if ( nearest < 0 || nearest >= monitors.count ( ) )
		return made;

	const os::monitor& on = monitors [ nearest ];

	made.width = stock::min ( stock::max ( made.width, REOPENING_LEAST_WIDTH ), on.work_width );
	made.height = stock::min ( stock::max ( made.height, REOPENING_LEAST_HEIGHT ), on.work_height );
	made.x = stock::clamp ( made.x, on.work_x, on.work_x + on.work_width - made.width );
	made.y = stock::clamp ( made.y, on.work_y, on.work_y + on.work_height - made.height );

	return made;

}

program::window_frame program::reopening_of ( const os::window& shown, const window_frame& before ) {

	window_frame made = before;

	if ( shown.minimized || shown.fullscreen )
		return made;

	made.maximized = shown.maximized;

	if ( !shown.maximized && shown.width > 0 && shown.height > 0 ) {

		made.x = shown.x;
		made.y = shown.y;
		made.width = shown.width;
		made.height = shown.height;

	}

	return made;

}

void program::reopening_start ( reopening_state& state, const window_frame& frame, const workshop::dock_layout& layout, int64_t now ) {

	state.seen = frame;
	state.kept = frame;
	state.layout_seen = layout;
	state.layout_kept = layout;
	state.changed = now;

}

bool program::reopening_settled ( reopening_state& state, const window_frame& frame, const workshop::dock_layout& layout, bool held, int64_t now ) {

	if ( held || !( frame == state.seen ) || !workshop::dock_same ( layout, state.layout_seen ) ) {

		state.seen = frame;
		state.layout_seen = layout;
		state.changed = now;

		return false;

	}

	if ( state.seen == state.kept && workshop::dock_same ( state.layout_seen, state.layout_kept ) )
		return false;

	return now - state.changed >= REOPENING_SETTLE;

}

bool program::reopening_save ( reopening_state& state, bool layout_too, stock::text& why ) {

	stock::text path;
	bool fine = true;

	if ( !( state.seen == state.kept ) && reopening_file ( path ) && !reopening_keep ( path, state.seen ) ) {

		why = stock::text ( "cannot save where the window is" );
		fine = false;

	}

	if ( layout_too && !workshop::dock_same ( state.layout_seen, state.layout_kept ) && workshop::arranging_last_file ( path ) && !workshop::arranging_keep ( path, state.layout_seen, why ) )
		fine = false;

	state.kept = state.seen;
	state.layout_kept = state.layout_seen;

	return fine;

}