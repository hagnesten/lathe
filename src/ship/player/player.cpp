#include "ship/player/player.h"
#include "graphics/boards/boards.h"
#include "graphics/packs/packs.h"
#include "world/tags/tags.h"
#include "ship/fetching/fetching.h"
#include "ship/meter/meter.h"
#include "animation/skeletal/shelf/shelf.h"
#include "world/snapshots/snapshots.h"
#include "world/binary/binary.h"
#include "world/assets/assets.h"
#include "world/patterns/patterns.h"
#include "world/passage/passage.h"
#include "play/stocking/stocking.h"
#include "world/lines/lines.h"
#include "fonts/builtin/pixel/pixel.h"
#include "play/enrolling/enrolling.h"
#include "play/interface/interface.h"
#include "play/readying/readying.h"
#include "content/holding/holding.h"
#include "content/packs/mounting/mounting.h"
#include "os/files/files/files.h"
#include "os/time/clock/clock.h"
#include "os/files/folders/folders.h"
#include "stock/containers/sorting/sorting.h"
#include "stock/memory/allocator/allocator.h"
#include "play/keeping/keeping.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

ship::player_state::~player_state ( ) {

	player_close ( *this );

}

bool ship::player_open ( player_state& state, const stock::text& path, stock::text& why ) {

	stock::list < uint8_t > bytes;

	player_close ( state );

	if ( os::file_load ( path, bytes ) != os::file_error::NONE ) {

		why = stock::writer ( ).add ( "cannot read " ).add ( path ).take ( );

		return false;

	}

	stock::text problem;

	if ( !manifest_read ( reinterpret_cast < const char* > ( bytes.data ( ) ), bytes.count ( ), state.game, problem ) ) {

		why = stock::writer ( ).add ( path ).add ( ", " ).add ( problem ).take ( );

		return false;

	}

	state.folder = stock::path_parent ( stock::path_normalize ( path ) );

	if ( !player_mount ( state.folder, stock::path_stem ( path ), why ) || !player_extra ( state.folder, why ) )
		return false;

	if ( state.modded ) {

		stock::text settings;

		if ( os::folder_settings ( state.game.name.get ( ), settings ) != os::file_error::NONE )
			settings = stock::text ( );

		mods_look ( state.folder, settings, state.game.name, state.mods );
		mods_mount ( state.folder, state.mods );

	}

	graphics::boards_open ( stock::path_join ( state.folder, PACKS_SHIPPED ) );

	if ( !code::load_in_place ( stock::path_join ( state.folder, state.game.module ), state.module, why ) )
		return false;

	state.authored = stock::create < world::world > ( stock::memory_tag::WORLD );
	world::world_start ( *state.authored );
	code::module_host_start ( state.authored_host, *state.authored, state.authored_plan );

	if ( !code::module_register ( state.authored_host, state.module.entry, why ) )
		return false;

	world::tags_add_all ( state.authored->types, state.game.tags );

	stock::list < content::billet_entry > packed;
	stock::list < uint8_t > fresh;

	state.parts.resize ( state.game.parts.count ( ) );

	if ( !state.game.host.empty ( ) && os::folder_settings ( state.game.name.get ( ), state.parts_own ) == os::file_error::NONE )
		state.parts_own = stock::path_join ( state.parts_own, PARTS_FOLDER );
	player_parts_mount ( state, os::clock_now ( ), fresh, state.trouble );
	content::mounting_entries ( state.folder, packed );
	player_learn ( packed, *state.authored );

	stock::list < play::enroll_note > tables;

	if ( !play::enrolling_load ( *state.authored, state.folder, stock::text ( ), tables ) ) {

		for ( const play::enroll_note& one : tables )
			if ( one.failed && why.empty ( ) )
				why = stock::writer ( ).add ( one.path ).add ( ", " ).add ( one.words ).take ( );

		return false;

	}

	for ( const content::billet_entry& entry : packed )
		if ( play::stocking_takes ( entry.path ) && !player_stock ( state, entry.path, why ) )
			return false;

	if ( !player_load ( state.folder, state.game.scene, bytes, why ) )
		return false;

	world::scenes_start ( state.set, 1 );

	if ( world::scenes_load ( *state.authored, state.set, state.game.scene.get ( ), reinterpret_cast < const char* > ( bytes.data ( ) ), bytes.count ( ), problem ) == SCENE_NONE ) {

		why = stock::writer ( ).add ( state.game.scene ).add ( ", " ).add ( problem ).take ( );

		return false;

	}

	world::passage_first ( *state.authored, state.game.scene_path.empty ( ) ? state.game.scene : state.game.scene_path );

	if ( !state.game.actions.empty ( ) ) {

		if ( !player_load ( state.folder, state.game.actions, bytes, why ) )
			return false;

		if ( !play::play_controls ( state.play, reinterpret_cast < const char* > ( bytes.data ( ) ), bytes.count ( ), problem ) ) {

			why = stock::writer ( ).add ( state.game.actions ).add ( ", " ).add ( problem ).take ( );

			return false;

		}

	}

	if ( !fonts::pixel_font_open ( state.font_bytes, state.font ) ) {

		why = stock::text ( "the pixel font could not be built" );

		return false;

	}

	prompting_start ( state.prompt, state.game.console );
	state.screen.font = &state.font;
	state.play.remembering = false;
	state.play.sketches.on = state.game.sketches != play::sketch_shipped::OUT;
	state.play.sketches.choice.off = state.game.sketches == play::sketch_shipped::HIDDEN;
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
	world::patterns_share ( *state.authored, *state.play.in );

	return true;

}

void ship::player_dress ( void* given, play::play_state& play ) {

	const player_state& state = *static_cast < const player_state* > ( given );

	play.hearing.root = state.folder;
	play.host.output.packer = state.game.server ? nullptr : given;
	play.host.output.part_ask = fetching_ask;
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

stock::text ship::player_part_file ( const player_state& state, const stock::text& part, int32_t number ) {

	stock::text beside = player_pack ( stock::path_join ( state.folder, PARTS_FOLDER ), part, number );

	return state.parts_own.empty ( ) || os::file_exists ( beside ) ? beside : player_pack ( state.parts_own, part, number );

}

bool ship::player_mount ( const stock::text& root, const stock::text& name, stock::text& why, const stock::text& part ) {

	stock::text folder = part.empty ( ) ? root : stock::path_join ( root, PARTS_FOLDER );

	for ( int32_t i = 0; os::file_exists ( player_pack ( folder, name, i ) ); i++ )
		if ( !content::mounting_add ( root, player_pack ( folder, name, i ), why, part ) )
			return false;

	return true;

}

bool ship::player_extra ( const stock::text& folder, stock::text& why ) {

	stock::list < os::folder_entry > found;
	stock::text extra = stock::path_join ( folder, PLAYER_EXTRA );

	if ( os::folder_list ( extra, found ) != os::file_error::NONE )
		return true;

	stock::sort_stable ( found, [ ] ( const os::folder_entry& a, const os::folder_entry& b ) { return a.name < b.name; } );

	for ( const os::folder_entry& one : found )
		if ( !one.folder && one.name.ends ( BILLET_ENDING ) && !content::mounting_add ( folder, stock::path_join ( extra, one.name ), why, stock::text ( ), true ) )
			return false;

	return true;

}

void ship::player_learn ( const stock::list < content::billet_entry >& packed, world::world& into ) {

	for ( const content::billet_entry& entry : packed )
		world::assets_learn ( into, entry.path, content::ids_empty ( entry.id ) ? stock::text ( ) : content::ids_text ( entry.id ) );

}

bool ship::player_parts_mount ( player_state& state, int64_t now, stock::list < uint8_t >& fresh, stock::text& said ) {

	stock::writer lines;
	bool came = false;

	fresh.fill ( state.game.parts.count ( ), 0 );

	if ( state.parts_looked != 0 && now - state.parts_looked < PLAYER_PARTS_EVERY )
		return false;

	state.parts_looked = now;

	for ( int32_t i = 0; i < state.game.parts.count ( ); i++ ) {

		const content::game_part& part = state.game.parts [ i ];
		player_part& there = state.parts [ i ];
		stock::text why;

		while ( os::file_exists ( player_part_file ( state, part.name, there.packs ) ) && content::mounting_add ( state.folder, player_part_file ( state, part.name, there.packs ), why, part.name ) ) {

			there.packs++;
			there.told = false;
			fresh [ i ] = 1;
			came = true;

		}

		if ( why.empty ( ) || there.told )
			continue;

		there.told = true;
		lines.add ( lines.empty ( ) ? "" : "; " ).add ( "the part " ).add ( part.name ).add ( " cannot be used: " ).add ( why );

	}

	said = lines.take ( );

	return came;

}

void ship::player_parts ( player_state& state, int64_t now, stock::list < stock::text >& came, stock::text& said ) {

	stock::list < content::billet_entry > packed;
	stock::list < uint8_t > fresh;

	stock::text apart;
	stock::writer lines;

	fetching_step ( state, lines );

	bool arrived = player_parts_mount ( state, now, fresh, apart );

	said = lines.add ( lines.empty ( ) || apart.empty ( ) ? "" : "; " ).add ( apart ).take ( );

	if ( !arrived )
		return;

	world::world* shown = match::online_shown ( state.online ).in;
	bool stocked = false;

	content::mounting_entries ( state.folder, packed );
	player_learn ( packed, *state.authored );

	if ( state.play.in )
		player_learn ( packed, *state.play.in );

	if ( shown && shown != state.play.in )
		player_learn ( packed, *shown );

	for ( const content::billet_entry& entry : packed ) {

		int32_t part = content::parts_of ( state.game.parts, entry.path );

		if ( part < 0 || !fresh [ part ] )
			continue;

		came.push ( entry.path );
		stocked = ( play::stocking_takes ( entry.path ) && player_stock ( state, entry.path, said ) ) || stocked;

	}

	if ( stocked && state.play.in )
		world::patterns_share ( *state.authored, *state.play.in );

	if ( stocked && shown && shown != state.play.in )
		world::patterns_share ( *state.authored, *shown );

}
bool ship::player_stock ( player_state& state, const stock::text& name, stock::text& why ) {

	stock::list < uint8_t > bytes;

	if ( !player_load ( state.folder, name, bytes, why ) )
		return false;

	play::stocking_offer ( *state.authored, name, stock::text ( reinterpret_cast < const char* > ( bytes.data ( ) ), bytes.count ( ) ) );

	return true;

}

bool ship::player_load ( const stock::text& folder, const stock::text& name, stock::list < uint8_t >& bytes, stock::text& why ) {

	stock::text path = stock::path_join ( folder, name );

	if ( content::mounting_load ( path, bytes ) == os::file_error::NONE )
		return true;

	why = stock::writer ( ).add ( "cannot read " ).add ( path ).take ( );

	return false;

}

bool ship::player_scene ( void* given, const stock::text& scene, stock::list < uint8_t >& world, stock::text& why ) {

	const player_state& state = *static_cast < const player_state* > ( given );
	stock::list < uint8_t > bytes;

	return player_load ( state.folder, scene, bytes, why ) && player_scene_read ( state, scene, reinterpret_cast < const char* > ( bytes.data ( ) ), bytes.count ( ), world, why );

}

bool ship::player_scene_read ( const player_state& state, const stock::text& scene, const char* letters, int32_t size, stock::list < uint8_t >& world, stock::text& why ) {

	world::world authored;
	world::schedule plan;
	code::module_host host;
	world::scene_set set;
	stock::text problem;

	world::world_start ( authored );
	code::module_host_start ( host, authored, plan );

	bool fine = code::module_register ( host, state.module.entry, why );

	if ( fine ) {

		world::scenes_start ( set, 1 );
		fine = world::scenes_load ( authored, set, scene.get ( ), letters, size, problem ) != SCENE_NONE;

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
	play::keeping_frame ( );

	play::play_state& shown = match::online_shown ( state.online );

	state.screen.stage = &shown.stage;
	play::storing_settle ( shown );
	play::minding_settle ( shown );
	play::readying_draw ( shown, paint );

	if ( play::prelude_running ( shown.prelude ) )
		play::prelude_draw ( shown.prelude, paint, 0.0f, 0.0f, width, height );
	else if ( shown.in )
		play::play_draw ( *shown.in, shown.plan, shown.host, state.screen, paint, 0.0f, 0.0f, width, height, time, match::online_smooth ( state.online ) );

	if ( state.online.metered )
		meter_draw ( state.online.playing && state.online.measured.known ? &state.online.measured.facts : nullptr, state.online.seeking, state.trouble, state.presses, state.font, paint, width, height );

	prompting_draw ( state.prompt, shown, state.font, paint, width, height );

}

void ship::player_close ( player_state& state ) {

	match::online_drop ( state.online, os::clock_now ( ) );
	play::play_stop ( state.play );
	content::holding_stop ( );
	fetching_close ( state );
	state.play.controlled = false;
	code::module_host_stop ( state.authored_host );
	state.authored_plan = world::schedule ( );

	if ( state.authored )
		stock::destroy ( state.authored );

	state.authored = nullptr;
	code::load_release ( state.module );

	if ( !state.folder.empty ( ) ) {

		graphics::boards_close ( stock::path_join ( state.folder, PACKS_SHIPPED ) );
		content::mounting_drop ( state.folder );

	}

	state.folder = stock::text ( );
	state.parts_looked = 0;

}