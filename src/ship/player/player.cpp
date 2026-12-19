#include "ship/player/player.h"
#include "animation/skeletal/shelf/shelf.h"
#include "world/snapshots/snapshots.h"
#include "world/lines/lines.h"
#include "fonts/builtin/pixel/pixel.h"
#include "play/interface/interface.h"
#include "os/files/files/files.h"
#include "stock/memory/allocator/allocator.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

ship::player_state::~player_state ( ) {

	player_close ( *this );

}

bool ship::player_open ( player_state& state, const stock::text& path, stock::text& why ) {

	stock::list < uint8_t > bytes;

	player_close ( state );

	if ( os::file_load ( path, bytes ) != os::file_error::NONE ) {

		why = stock::text ( stock::writer ( ).add ( "cannot read " ).add ( path ).get ( ) );

		return false;

	}

	stock::text problem;

	if ( !manifest_read ( reinterpret_cast < const char* > ( bytes.data ( ) ), bytes.count ( ), state.game, problem ) ) {

		why = stock::text ( stock::writer ( ).add ( path ).add ( ", " ).add ( problem ).get ( ) );

		return false;

	}

	state.folder = stock::path_parent ( stock::path_normalize ( path ) );

	if ( !code::load_in_place ( stock::path_join ( state.folder, state.game.module ), state.module, why ) )
		return false;

	stock::list < code::module_entry > modules;

	modules.push ( state.module.entry );
	state.authored = stock::create < world::world > ( stock::memory_tag::WORLD );
	world::world_start ( *state.authored );
	code::module_host_start ( state.authored_host, *state.authored, state.authored_plan );

	if ( !code::module_register ( state.authored_host, state.module.entry, why ) || !player_load ( state.folder, state.game.scene, bytes, why ) )
		return false;

	world::scenes_start ( state.set, 1 );

	if ( world::scenes_load ( *state.authored, state.set, state.game.scene.get ( ), reinterpret_cast < const char* > ( bytes.data ( ) ), bytes.count ( ), problem ) == SCENE_NONE ) {

		why = stock::text ( stock::writer ( ).add ( state.game.scene ).add ( ", " ).add ( problem ).get ( ) );

		return false;

	}

	if ( !state.game.actions.empty ( ) ) {

		if ( !player_load ( state.folder, state.game.actions, bytes, why ) )
			return false;

		if ( !play::play_controls ( state.play, reinterpret_cast < const char* > ( bytes.data ( ) ), bytes.count ( ), problem ) ) {

			why = stock::text ( stock::writer ( ).add ( state.game.actions ).add ( ", " ).add ( problem ).get ( ) );

			return false;

		}

	}

	if ( !fonts::pixel_font_open ( state.font_bytes, state.font ) ) {

		why = stock::text ( "the pixel font could not be built" );

		return false;

	}

	state.screen.font = &state.font;
	play::interface_style_load ( state.play.stage, state.folder, state.game.style );
	play::interface_strings_load ( state.play.stage, state.folder, state.game.strings, state.game.language );

	if ( !state.play.stage.sheet_problem.empty ( ) ) {

		why = state.play.stage.sheet_problem;

		return false;

	}

	state.play.remembering = false;
	state.play.hearing.root = state.folder;
	state.play.hearing.mixer_file = state.game.mixer.empty ( ) ? stock::text ( ) : stock::path_join ( state.folder, state.game.mixer );
	state.play.time = state.game.time;

	if ( !play::play_start ( state.play, *state.authored, modules ) ) {

		why = state.play.problem;

		return false;

	}

	return true;

}

bool ship::player_load ( const stock::text& folder, const stock::text& name, stock::list < uint8_t >& bytes, stock::text& why ) {

	stock::text path = stock::path_join ( folder, name );

	if ( os::file_load ( path, bytes ) == os::file_error::NONE )
		return true;

	why = stock::text ( stock::writer ( ).add ( "cannot read " ).add ( path ).get ( ) );

	return false;

}

bool ship::player_ticks ( player_state& state, int32_t ticks, const input::device_frame* now ) {

	for ( int32_t i = 0; i < ticks; i++ )
		if ( !play::play_tick ( state.play, now ) )
			return false;

	return true;

}

uint64_t ship::player_hash ( const player_state& state ) {

	return state.play.in ? world::snapshot_hash ( *state.play.in ) : 0;

}

void ship::player_draw ( player_state& state, graphics::canvas& paint, float width, float height, double time ) {

	paint.content_root = state.folder;
	animation::shelf_root ( state.folder );
	state.screen.stage = &state.play.stage;

	if ( state.play.in )
		play::play_draw ( *state.play.in, state.play.plan, state.play.host, state.screen, paint, 0.0f, 0.0f, width, height, time, &state.play.smooth );

}

void ship::player_close ( player_state& state ) {

	play::play_stop ( state.play );
	state.play.controlled = false;
	code::module_host_stop ( state.authored_host );
	state.authored_plan = world::schedule ( );

	if ( state.authored )
		stock::destroy ( state.authored );

	state.authored = nullptr;
	code::load_release ( state.module );

}