#include "ship/player/player.h"
#include "ship/meter/meter.h"
#include "animation/skeletal/shelf/shelf.h"
#include "world/snapshots/snapshots.h"
#include "world/binary/binary.h"
#include "world/assets/assets.h"
#include "world/lines/lines.h"
#include "fonts/builtin/pixel/pixel.h"
#include "play/interface/interface.h"
#include "play/readying/readying.h"
#include "content/packs/mounting/mounting.h"
#include "os/files/files/files.h"
#include "os/time/clock/clock.h"
#include "os/files/folders/folders.h"
#include "stock/containers/sorting/sorting.h"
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

	if ( !player_mount ( state.folder, stock::path_stem ( path ), why ) )
		return false;

	if ( !code::load_in_place ( stock::path_join ( state.folder, state.game.module ), state.module, why ) )
		return false;

	state.authored = stock::create < world::world > ( stock::memory_tag::WORLD );
	world::world_start ( *state.authored );
	code::module_host_start ( state.authored_host, *state.authored, state.authored_plan );

	if ( !code::module_register ( state.authored_host, state.module.entry, why ) || !player_load ( state.folder, state.game.scene, bytes, why ) )
		return false;

	stock::list < content::billet_entry > packed;

	content::mounting_entries ( state.folder, packed );

	for ( const content::billet_entry& entry : packed )
		world::assets_learn ( *state.authored, entry.path, content::ids_empty ( entry.id ) ? stock::text ( ) : content::ids_text ( entry.id ) );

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
	state.play.remembering = false;
	state.online.given = &state;
	state.online.dress = player_dress;
	state.online.load = player_scene;
	state.online.game.root = state.folder;
	state.online.alone = &state.play;
	state.online.game.modules.clear ( );
	state.online.game.modules.push ( state.module.entry );
	state.online.game.time = state.game.time;
	state.online.game.layers = state.game.layers;
	state.online.game.rules = state.game.rules;
	state.online.game.presses = input::actions_rules ( state.play.controls );
	world::binary_write ( *state.authored, state.online.game.world );
	state.online.game.authored = state.authored;
	player_dress ( &state, state.play );

	if ( !state.play.stage.sheet_problem.empty ( ) ) {

		why = state.play.stage.sheet_problem;

		return false;

	}

	match::online_listen ( state.online, state.play );
	state.play.time = state.game.time;
	state.play.layers = state.game.layers;

	if ( !play::play_open ( state.play, state.online.game.world.data ( ), state.online.game.world.count ( ), state.online.game.modules, true ) ) {

		why = state.play.problem;

		return false;

	}

	world::assets_share ( *state.authored, *state.play.in );

	return true;

}

void ship::player_dress ( void* given, play::play_state& play ) {

	const player_state& state = *static_cast < const player_state* > ( given );

	play.hearing.root = state.folder;
	play.hearing.mixer_file = state.game.mixer.empty ( ) ? stock::text ( ) : stock::path_join ( state.folder, state.game.mixer );
	play::interface_style_load ( play.stage, state.folder, state.game.style );
	play::interface_strings_load ( play.stage, state.folder, state.game.strings, state.game.language );

}

stock::text ship::player_pack ( const stock::text& folder, const stock::text& name, int32_t number ) {

	stock::writer file;

	file.add ( name );

	if ( number > 0 )
		file.letter ( '.' ).number ( number );

	return stock::path_join ( folder, file.add ( BILLET_ENDING ).take ( ) );

}

bool ship::player_mount ( const stock::text& folder, const stock::text& name, stock::text& why ) {

	stock::list < os::folder_entry > found;
	stock::text extra = stock::path_join ( folder, PLAYER_EXTRA );

	for ( int32_t i = 0; os::file_exists ( player_pack ( folder, name, i ) ); i++ )
		if ( !content::mounting_add ( folder, player_pack ( folder, name, i ), why ) )
			return false;

	if ( os::folder_list ( extra, found ) != os::file_error::NONE )
		return true;

	stock::sort_stable ( found, [ ] ( const os::folder_entry& a, const os::folder_entry& b ) { return a.name < b.name; } );

	for ( const os::folder_entry& one : found )
		if ( !one.folder && one.name.ends ( BILLET_ENDING ) && !content::mounting_add ( folder, stock::path_join ( extra, one.name ), why ) )
			return false;

	return true;

}

bool ship::player_load ( const stock::text& folder, const stock::text& name, stock::list < uint8_t >& bytes, stock::text& why ) {

	stock::text path = stock::path_join ( folder, name );

	if ( os::file_load ( path, bytes ) == os::file_error::NONE )
		return true;

	why = stock::text ( stock::writer ( ).add ( "cannot read " ).add ( path ).get ( ) );

	return false;

}

bool ship::player_scene ( void* given, const stock::text& scene, stock::list < uint8_t >& world, stock::text& why ) {

	const player_state& state = *static_cast < const player_state* > ( given );
	world::world authored;
	world::schedule plan;
	code::module_host host;
	world::scene_set set;
	stock::list < uint8_t > bytes;
	stock::text problem;

	world::world_start ( authored );
	code::module_host_start ( host, authored, plan );

	bool fine = code::module_register ( host, state.module.entry, why ) && player_load ( state.folder, scene, bytes, why );

	if ( fine ) {

		world::scenes_start ( set, 1 );
		fine = world::scenes_load ( authored, set, scene.get ( ), reinterpret_cast < const char* > ( bytes.data ( ) ), bytes.count ( ), problem ) != SCENE_NONE;

		if ( fine )
			world::binary_write ( authored, world );
		else
			why = stock::writer ( ).add ( scene ).add ( ", " ).add ( problem ).take ( );

	}

	code::module_host_stop ( host );

	return fine;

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

	play::play_state& shown = match::online_shown ( state.online );

	state.screen.stage = &shown.stage;
	play::readying_draw ( shown, paint );

	if ( shown.in )
		play::play_draw ( *shown.in, shown.plan, shown.host, state.screen, paint, 0.0f, 0.0f, width, height, time, match::online_smooth ( state.online ) );

	if ( state.online.metered )
		meter_draw ( state.online.playing && state.online.measured.known ? &state.online.measured.facts : nullptr, state.online.seeking, state.trouble, state.presses, state.font, paint, width, height );

}

void ship::player_close ( player_state& state ) {

	match::online_drop ( state.online, os::clock_now ( ) );
	play::play_stop ( state.play );
	state.play.controlled = false;
	code::module_host_stop ( state.authored_host );
	state.authored_plan = world::schedule ( );

	if ( state.authored )
		stock::destroy ( state.authored );

	state.authored = nullptr;
	code::load_release ( state.module );

	if ( !state.folder.empty ( ) )
		content::mounting_drop ( state.folder );

	state.folder = stock::text ( );

}