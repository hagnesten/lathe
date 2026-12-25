#include "tests/content_tests/content_tests.h"
#include "tests/assets_tests/assets_tests.h"
#include "tests/build_tests/build_tests.h"
#include "tests/gpu_reference_tests/gpu_reference_tests.h"
#include "tests/hearing_tests/hearing_tests.h"
#include "tests/mixing_tests/mixing_tests.h"
#include "tests/shell_tests/shell_tests.h"
#include "program/preferring/preferring.h"
#include "graphics/offscreen/offscreen.h"
#include "graphics/pictures/pictures.h"
#include "gui/widgets/tile/tile.h"
#include "image/png/png.h"
#include "os/files/files/files.h"
#include "os/time/clock/clock.h"
#include "content/kinds/kinds.h"
#include "workshop/actions/actions.h"
#include "workshop/browsing/browsing.h"
#include "workshop/finding/finding.h"
#include "workshop/project/project.h"
#include "workshop/views/content/content.h"
#include "os/files/folders/folders.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"
#include "net/sessions/rules/rules.h"

bool tests::content_bench ( stock::text& root, stock::text& project_file ) {

	if ( os::folder_temp_make ( "lathe-content", root ) != os::file_error::NONE )
		return false;

	stock::text game = stock::path_join ( root, "Bench" );
	const char* folders [ 5 ] = { "", "project", "module", "art", "sounds" };

	for ( const char* folder : folders )
		os::folder_create ( folder [ 0 ] ? stock::path_join ( game, folder ) : game );

	build_write ( stock::path_join ( game, "project" ), "bench.lathe", "lathe project 1\nname \"Bench\"\nscene \"bench.scene\"\nmodule \"../module\"\n" );
	build_write ( stock::path_join ( game, "project" ), "bench.scene", "lathe scene 1\n" );
	build_write ( stock::path_join ( game, "module" ), "rules.cpp", "int rules;\n" );
	build_write ( stock::path_join ( game, "module" ), "rules.h", "#pragma once\n" );
	build_write ( stock::path_join ( game, "art" ), "hero.png", "not really a picture" );
	build_write ( game, ".hidden", "kept out" );
	build_write ( game, "~lathe-1f-2.tmp", "half written" );
	project_file = stock::path_join ( stock::path_join ( game, "project" ), "bench.lathe" );

	return true;

}

void tests::content_lists_folders_first_with_kinds ( check& report ) {

	stock::text root;
	stock::text project_file;
	stock::text why;

	if ( !report.expect ( content_bench ( root, project_file ), "a game folder is made to list" ) )
		return;

	stock::text game = stock::path_join ( root, "Bench" );
	stock::list < workshop::listing_entry > found;

	report.expect ( workshop::listing_read ( game, found, why ) && found.count ( ) == 4 && found [ 0 ].name == "art" && found [ 3 ].name == "sounds" && found [ 0 ].kind == workshop::listing_kind::FOLDER, "folders come first, by name, and names starting with a dot and files being written are left out" );
	report.expect ( workshop::listing_read ( stock::path_join ( game, "project" ), found, why ) && found.count ( ) == 2 && found [ 0 ].kind == workshop::listing_kind::PROJECT && found [ 1 ].kind == workshop::listing_kind::SCENE && found [ 1 ].size == 14, "files carry their kind and size" );
	report.expect ( workshop::listing_kind_of ( stock::text ( "rules.h" ), false ) == workshop::listing_kind::CODE && workshop::listing_kind_of ( stock::text ( "hero.png" ), false ) == workshop::listing_kind::PICTURE && workshop::listing_kind_of ( stock::text ( "SKY.HDR" ), false ) == workshop::listing_kind::PICTURE && workshop::listing_kind_of ( stock::text ( "run.replay" ), false ) == workshop::listing_kind::REPLAY && workshop::listing_kind_of ( stock::text ( "notes.txt" ), false ) == workshop::listing_kind::OTHER, "a file's kind comes from its ending" );
	report.expect ( workshop::views_content_open_line ( stock::text ( "tapes/last run.replay" ) ) == "play_watch path=\"tapes/last run.replay\"", "opening a recording watches that recording" );
	report.expect ( stock::text ( workshop::listing_kind_name ( workshop::listing_kind::OTHER ) ) == "file" && stock::text ( workshop::listing_kind_name ( workshop::listing_kind::SCENE ) ) == "scene", "and each kind has a name" );
	report.expect ( stock::path_holds ( game, stock::path_join ( game, "art" ) ) && stock::path_holds ( game, game ) && !stock::path_holds ( game, root ) && !stock::path_holds ( game, stock::text ( stock::writer ( ).add ( game ).add ( "Two" ).get ( ) ) ), "a folder is inside the game only below it, not beside it" );
	report.expect ( !workshop::listing_read ( stock::path_join ( game, "gone" ), found, why ) && !why.empty ( ), "a folder that is not there is refused" );
	os::folder_remove_tree ( root );

}

void tests::content_actions_list_and_show ( check& report ) {

	stock::text root;
	stock::text project_file;
	stock::text why;
	workshop::project opened;

	if ( !report.expect ( content_bench ( root, project_file ) && workshop::project_open ( project_file, opened, why ), why.get ( ) ) )
		return;

	stock::text game = stock::path_normalize ( stock::path_join ( root, "Bench" ) );
	workshop::action_registry registry;
	workshop::action_context at;

	workshop::actions_builtin ( registry );
	report.expect ( !workshop::actions_command ( registry, at, "content_list" ).fine, "listing content needs a project" );

	at.game = &opened;

	workshop::action_result top = workshop::actions_command ( registry, at, "content_list" );

	report.expect ( top.fine && top.message.starts ( "4 folders and 0 files in " ) && top.value.starts ( "folder\t0\tart\n" ), top.message.get ( ) );

	stock::text module = stock::path_join ( game, "module" );
	workshop::action_result files = workshop::actions_command ( registry, at, stock::text ( stock::writer ( ).add ( "content_list folder=\"" ).add ( module ).letter ( '"' ).get ( ) ).get ( ) );

	report.expect ( files.fine && files.message.starts ( "0 folders and 2 files in " ) && files.value == "code\t11\trules.cpp\ncode\t13\trules.h\n", files.value.get ( ) );

	workshop::action_result outside = workshop::actions_command ( registry, at, stock::text ( stock::writer ( ).add ( "content_list folder=\"" ).add ( root ).letter ( '"' ).get ( ) ).get ( ) );
	workshop::action_result missing = workshop::actions_command ( registry, at, stock::text ( stock::writer ( ).add ( "content_list folder=\"" ).add ( stock::path_join ( game, "gone" ) ).letter ( '"' ).get ( ) ).get ( ) );

	report.expect ( !outside.fine && outside.message.find ( "not inside the game's folder" ) >= 0 && !missing.fine && missing.message.find ( "is not a folder" ) >= 0, "a folder outside the game, or one that is not there, is refused" );
	report.expect ( !workshop::actions_command ( registry, at, stock::text ( stock::writer ( ).add ( "content_show folder=\"" ).add ( module ).letter ( '"' ).get ( ) ).get ( ) ).fine, "showing content needs the editor's window" );
	os::folder_remove_tree ( root );

}

void tests::content_actions_take_folders_from_the_game ( check& report ) {

	stock::text root;
	stock::text project_file;
	stock::text why;
	workshop::project opened;

	if ( !report.expect ( content_bench ( root, project_file ) && workshop::project_open ( project_file, opened, why ), why.get ( ) ) )
		return;

	stock::text game = stock::path_normalize ( stock::path_join ( root, "Bench" ) );
	workshop::action_registry registry;
	workshop::action_context at;
	stock::text shown;
	workshop::dock_layout layout;

	workshop::actions_builtin ( registry );
	workshop::dock_workspace_2d ( layout );
	at.game = &opened;

	workshop::action_result files = workshop::actions_command ( registry, at, "content_list folder=module" );

	report.expect ( files.fine && files.value == "code\t11\trules.cpp\ncode\t13\trules.h\n" && files.message.ends ( stock::path_join ( game, "module" ).get ( ) ), files.message.get ( ) );

	workshop::action_result back = workshop::actions_command ( registry, at, "content_list folder=module/.." );
	workshop::action_result above = workshop::actions_command ( registry, at, "content_list folder=.." );
	workshop::action_result climbing = workshop::actions_command ( registry, at, "content_list folder=module/../.." );

	report.expect ( back.fine && back.message.starts ( "4 folders and 0 files in " ), "a folder named from the game's folder may step back up inside it" );
	report.expect ( !above.fine && above.message.find ( "not inside the game's folder" ) >= 0 && !climbing.fine, "but not out of it" );

	at.content = &shown;
	at.layout = &layout;

	workshop::action_result show = workshop::actions_command ( registry, at, "content_show folder=art" );

	report.expect ( show.fine && shown == stock::path_join ( game, "art" ), "content_show takes a folder named from the game's folder too" );
	os::folder_remove_tree ( root );

}

void tests::content_view_browses_the_game_folder ( check& report ) {

	stock::text root;
	stock::text project_file;
	stock::text why;
	workshop::project opened;

	if ( !report.expect ( content_bench ( root, project_file ) && workshop::project_open ( project_file, opened, why ), why.get ( ) ) )
		return;

	shell_bench bench;
	workshop::shell& made = bench.made;
	workshop::action_context& at = bench.at;
	stock::text game = stock::path_normalize ( stock::path_join ( root, "Bench" ) );

	shell_bench_start ( bench );
	at.game = &opened;
	shell_bench_open ( bench );
	shell_frame_point ( made, 0.0f, 0.0f, false );
	shell_frame_point ( made, 0.0f, 0.0f, false );

	assets_settle ( made );
	shell_frame_point ( made, 0.0f, 0.0f, false );

	gui::node module;
	int32_t tiles = 0;

	for ( const gui::node& one : made.ui.nodes ) {

		if ( one.kind != gui::node_kind::TEXT || one.parent == NODES_NONE || made.ui.nodes [ one.parent ].kind != gui::node_kind::TILE )
			continue;

		tiles++;

		if ( one.words == "module" )
			module = made.ui.nodes [ one.parent ];

	}

	if ( !report.expect ( tiles == 4 && module.kind == gui::node_kind::TILE && made.content.folder == game && shell_node ( made, gui::node_kind::TEXT, "4 items" ), "the Content view opens on the game's folder, a tile for each entry" ) )
		return;

	float x = module.x + module.width * 0.5f;
	float y = module.y + module.height * 0.5f;

	shell_frame_point ( made, x, y, false );
	shell_frame_point ( made, x, y, true );
	shell_frame_point ( made, x, y, false );
	shell_frame_point ( made, x, y, false );
	report.expect ( made.content.picked == stock::path_join ( game, "module" ) && shell_node ( made, gui::node_kind::TEXT, "folder" ) && made.content.folder == game, "a click picks an entry and shows what it is" );

	gui::pointer_state twice;

	twice.x = x;
	twice.y = y;
	twice.inside = true;
	twice.down = true;
	twice.twice = true;
	workshop::shell_frame ( made, 1280.0f, 720.0f, twice );
	shell_frame_point ( made, x, y, false );
	shell_frame_point ( made, x, y, false );
	report.expect ( made.content.folder == stock::path_join ( game, "module" ) && made.log.back ( ).starts ( "content_show folder=" ) && shell_node ( made, gui::node_kind::TEXT, "rules.cpp" ), "a double click on a folder opens it, through content_show" );
	report.expect ( shell_node ( made, gui::node_kind::SELECTABLE, "Bench" ) && shell_node ( made, gui::node_kind::TEXT, "module" ), "the path above it leads back up" );

	shell_click ( made, gui::node_kind::SELECTABLE, "Bench" );
	shell_frame_point ( made, 0.0f, 0.0f, false );
	report.expect ( made.content.folder == game, "and a click on a folder in the path goes there" );

	workshop::shell_act ( made, stock::text ( stock::writer ( ).add ( "content_show folder=\"" ).add ( stock::path_join ( game, "art" ) ).letter ( '"' ).get ( ) ).get ( ) );
	shell_frame_point ( made, 0.0f, 0.0f, false );
	shell_frame_point ( made, 0.0f, 0.0f, false );
	stock::list < stock::text > steps;

	steps.push ( stock::path_join ( game, "art/icons" ) );
	steps.push ( stock::path_join ( game, "art" ) );
	steps.push ( game );
	report.expect ( workshop::views_content_crumbs_shown ( made, steps, 1000.0f ) == 3 && workshop::views_content_crumbs_shown ( made, steps, 1.0f ) == 1, "a narrow view keeps the folder shown and leaves out the ones furthest up" );
	report.expect ( made.content.folder == stock::path_join ( game, "art" ) && workshop::dock_is_shown ( made.layout, static_cast < int32_t > ( workshop::dock_view::CONTENT ) ) && shell_node ( made, gui::node_kind::TEXT, "hero.png" ), "content_show opens a folder in the view from the console or an agent" );
	os::folder_remove_tree ( root );

}

const gui::node* tests::content_tile ( const workshop::shell& made, const char* start ) {

	for ( const gui::node& one : made.ui.nodes ) {

		if ( one.kind != gui::node_kind::TEXT || one.parent == NODES_NONE )
			continue;

		const gui::node& tile = made.ui.nodes [ one.parent ];

		if ( tile.kind == gui::node_kind::TILE && ( one.words.starts ( start ) || tile.tip.starts ( start ) ) )
			return &tile;

	}

	return nullptr;

}

bool tests::content_open_tile ( workshop::shell& made, const char* start ) {

	for ( int32_t frame = 0; frame <= CONTENT_REFRESH; frame++ )
		shell_frame_point ( made, 0.0f, 0.0f, false );

	assets_settle ( made );
	shell_frame_point ( made, 0.0f, 0.0f, false );

	const gui::node* tile = content_tile ( made, start );
	gui::pointer_state twice;

	for ( int32_t turn = 0; tile && turn < 50 && tile->y + tile->height * 0.5f >= tile->clip_bottom - 1.0f; turn++ ) {

		twice.x = tile->x + tile->width * 0.5f;
		twice.y = tile->clip_bottom - 4.0f;
		twice.inside = true;
		twice.wheel = -1.0f;
		workshop::shell_frame ( made, 1280.0f, 720.0f, twice );
		twice.wheel = 0.0f;
		workshop::shell_frame ( made, 1280.0f, 720.0f, twice );
		tile = content_tile ( made, start );

	}

	if ( !tile )
		return false;

	twice.x = tile->x + tile->width * 0.5f;
	twice.y = tile->y + tile->height * 0.5f;
	twice.inside = true;
	shell_frame_point ( made, twice.x, twice.y, false );
	shell_frame_point ( made, twice.x, twice.y, false );
	twice.down = true;
	twice.twice = true;
	workshop::shell_frame ( made, 1280.0f, 720.0f, twice );
	shell_frame_point ( made, twice.x, twice.y, false );

	return true;

}

void tests::content_double_click_names_the_file ( check& report ) {

	const content_opening openings [ ] = {
		{ "scene", "scene_open path=" }, { "cpp", "code_edit file=" }, { "h", "code_edit file=" }, { "shade", "code_edit file=" }, { "steps", "code_edit file=" }, { "replay", "play_watch path=" },
		{ "gltf", "entity_create_model path=" }, { "glb", "entity_create_model path=" }, { "obj", "entity_create_model path=" }, { "fbx", "entity_create_model path=" }, { "outfit", "entity_create_model path=" },
		{ "dae", "entity_create_model path=" }, { "3ds", "entity_create_model path=" }, { "dxf", "entity_create_model path=" }, { "step", "entity_create_model path=" }, { "stp", "entity_create_model path=" }, { "ifc", "entity_create_model path=" }, { "iges", "entity_create_model path=" }, { "igs", "entity_create_model path=" }, { "stl", "entity_create_model path=" }, { "ply", "entity_create_model path=" },
		{ "usd", "entity_create_model path=" }, { "usda", "entity_create_model path=" }, { "usdc", "entity_create_model path=" }, { "usdz", "entity_create_model path=" }, { "abc", "entity_create_model path=" },
		{ "gif", "entity_create_sheet path=" }, { "json", "entity_create_sheet path=" }, { "csv", "table_open path=" }, { "tsv", "table_open path=" }, { "ase", "entity_create_sheet path=" }, { "aseprite", "entity_create_sheet path=" }, { "psd", "entity_create_layers path=" }, { "psb", "entity_create_layers path=" },
		{ "tmx", "entity_create_map path=" }, { "tmj", "entity_create_map path=" }, { "ldtk", "entity_create_map path=" },
		{ "wav", "sound_show path=" }, { "ogg", "sound_show path=" }, { "oga", "sound_show path=" }, { "flac", "sound_show path=" }, { "mp3", "sound_show path=" }, { "aif", "sound_show path=" }, { "aiff", "sound_show path=" }, { "aifc", "sound_show path=" },
		{ "tone", "tone_show path=" }, { "sounds", "sound_try path=" }, { "mid", "sound_try path=" }, { "midi", "sound_try path=" }, { "mod", "sound_try path=" }, { "s3m", "sound_try path=" }, { "xm", "sound_try path=" }, { "it", "sound_try path=" },
		{ "lathe", "project_open path=" }, { "png", "content_look path=" }, { "jpg", "content_look path=" }, { "dds", "content_look path=" }, { "tiff", "content_look path=" }, { "ttf", "content_look path=" }, { "otf", "content_look path=" }, { "ttc", "content_look path=" }, { "film", "content_look path=" }, { "webm", "content_look path=" }, { "mp4", "content_look path=" }, { "y4m", "content_look path=" },
		{ "machine", "machine_edit path=" }, { "rig", "rig_edit path=" }, { "rove", "rove_edit path=" }, { "turned", "turned_open path=" },
		{ "txt", "code_edit file=" }, { "md", "code_edit file=" }, { "mtl", "code_edit file=" }, { "cube", "code_edit file=" }, { "strings", "code_edit file=" }, { "style", "code_edit file=" }, { "actions", "code_edit file=" }, { "ragdoll", "code_edit file=" }, { "stances", "code_edit file=" }, { "ldtkl", "code_edit file=" }, { "ies", "code_edit file=" }, { "game", "code_edit file=" }, { "tiles", "code_edit file=" }, { "grains", "code_edit file=" }, { "cels", "code_edit file=" }, { "cells", "code_edit file=" },
		{ "material", "material_open path=" }, { "wires", "graph_open path=" }, { "tree", "tree_open path=" }
	};
	const char* closed [ ] = { "workspace", "pattern", "score", "mixer", "body", "motions", "take" };
	workshop::action_registry registry;
	int32_t opening = 0;

	workshop::actions_builtin ( registry );

	for ( const content_opening& one : openings ) {

		stock::text path = stock::writer ( ).add ( "my files/one two." ).add ( one.ending ).take ( );
		stock::text line = workshop::views_content_open_line ( path );
		stock::text wanted = stock::writer ( ).add ( one.line ).letter ( '"' ).add ( path ).letter ( '"' ).take ( );
		stock::text name = wanted.part ( 0, wanted.find ( " " ) );
		const workshop::action_definition* action = workshop::actions_find ( registry, name.get ( ) );
		stock::text argument = wanted.part ( name.size ( ) + 1, wanted.find ( "=" ) - name.size ( ) - 1 );
		bool taken = false;

		for ( int32_t i = 0; action && i < action->arguments.count ( ); i++ )
			taken = taken || action->arguments [ i ].name == argument;

		report.expect ( line == wanted && taken, stock::writer ( ).add ( "a double click runs " ).add ( line.empty ( ) ? path : line ).take ( ).get ( ) );

	}

	for ( const content::kind_ending& one : content::kinds_endings )
		opening += !workshop::views_content_open_line ( stock::writer ( ).add ( "one." ).add ( one.ending ).take ( ) ).empty ( );

	report.same ( opening, KINDS_ENDINGS - 1, "every file the game takes opens with one, but for takes, which play on the entity they were recorded from" );

	for ( const char* ending : closed )
		report.expect ( workshop::views_content_open_line ( stock::writer ( ).add ( "one." ).add ( ending ).take ( ) ).empty ( ), stock::writer ( ).add ( "a ." ).add ( ending ).add ( " file is only picked" ).take ( ).get ( ) );

}

void tests::content_double_click_watches_a_recording ( check& report ) {

	stock::text root;
	stock::text project_file;
	stock::text why;
	workshop::project opened;

	if ( !report.expect ( content_bench ( root, project_file ) && workshop::project_open ( project_file, opened, why ), why.get ( ) ) )
		return;

	shell_bench bench;
	workshop::shell& made = bench.made;
	stock::text tape = stock::path_normalize ( stock::path_join ( root, "Bench/a b.replay" ) );
	stock::text save = workshop::action_line ( "play_record_save" ).text ( "out", tape ).take ( );
	stock::text watch = workshop::action_line ( "play_watch" ).text ( "path", tape ).take ( );
	const char* steps [ 6 ] = { "play_start paused=true", "play_record", "play_step ticks=5", save.get ( ), "play_stop", "view_show view=content" };

	shell_bench_start ( bench );
	bench.at.game = &opened;
	workshop::journal_add ( bench.doc, workshop::journal_create ( bench.doc ), "position" );
	shell_bench_open ( bench );

	for ( const char* step : steps ) {

		workshop::shell_act ( made, step );
		report.expect ( !made.status_wrong, made.log.back ( ).get ( ) );

	}

	if ( !report.expect ( content_open_tile ( made, "a b." ), "the Content view shows a tile for the recording" ) )
		return;

	report.expect ( made.play.watch.on && made.play.playing && made.log.back ( ).starts ( watch.get ( ) ), made.log.back ( ).get ( ) );
	workshop::shell_act ( made, "play_stop" );
	os::folder_remove_tree ( root );

}

void tests::content_double_click_opens_a_sound ( check& report ) {

	mixing_bench made;

	if ( !mixing_bench_open ( report, made, "lathe mixer 1\n" ) )
		return;

	stock::text folder = stock::path_join ( made.root, "my noises" );

	os::folder_create ( folder );
	hearing_tone_file ( stock::path_join ( folder, "hum.wav" ) );
	build_write ( made.root, "my noises/steps.sounds", "lathe sounds 1\nsound \"my noises/hum.wav\"\n" );
	build_write ( made.root, "my noises/coin.tone", "lathe tone 1\nnode tone sine\nout tone\n" );

	const char* files [ 3 ] = { "hum.", "steps.", "coin." };
	const char* lines [ 3 ] = { "sound_show path=\"my noises/hum.wav\"", "sound_try path=\"my noises/steps.sounds\"", "tone_show path=\"my noises/coin.tone\"" };

	for ( int32_t i = 0; i < 3; i++ ) {

		workshop::shell_act ( made.made, workshop::action_line ( "content_show" ).text ( "folder", folder ) );
		report.expect ( content_open_tile ( made.made, files [ i ] ), stock::writer ( ).add ( "the Content view shows the tile for " ).add ( lines [ i ] ).take ( ).get ( ) );
		report.expect ( !made.made.status_wrong && made.made.log.back ( ).starts ( lines [ i ] ), made.made.log.back ( ).get ( ) );

	}

	mixing_bench_close ( made );

}

void tests::content_finder_finds_actions_entities_and_files ( check& report ) {

	stock::text root;
	stock::text project_file;
	stock::text why;
	workshop::project opened;

	if ( !report.expect ( content_bench ( root, project_file ) && workshop::project_open ( project_file, opened, why ), why.get ( ) ) )
		return;

	shell_bench bench;
	workshop::shell& made = bench.made;
	workshop::action_context& at = bench.at;
	workshop::action_registry& registry = bench.registry;
	stock::text game = stock::path_normalize ( stock::path_join ( root, "Bench" ) );

	shell_bench_start ( bench );
	at.game = &opened;

	uint64_t rocket = workshop::journal_create ( bench.doc );

	workshop::actions_command ( registry, at, stock::text ( stock::writer ( ).add ( "entity_rename id=@" ).natural ( rocket ).add ( " name=Rocket" ).get ( ) ).get ( ) );

	stock::list < stock::text > files;
	stock::list < workshop::find_hit > hits;

	workshop::finding_files ( game, files );
	report.expect ( files.count ( ) == 5 && files.find ( stock::text ( "module/rules.cpp" ) ) >= 0, "the finder knows every file of the game, by its place in the game's folder, leaving out dotted names" );

	workshop::finding_search ( registry, at, &bench.game, bench.scene, game, files, "rules.cpp", hits );
	report.expect ( !hits.empty ( ) && hits [ 0 ].kind == FINDING_FILE && hits [ 0 ].words == "rules.cpp" && hits [ 0 ].detail == "file  module/rules.cpp", "it finds files by name" );

	workshop::finding_search ( registry, at, &bench.game, bench.scene, game, files, "rock", hits );
	report.expect ( hits.count ( ) == 1 && hits [ 0 ].kind == FINDING_ENTITY && hits [ 0 ].id == rocket, "entities by name" );

	workshop::finding_search ( registry, at, &bench.game, bench.scene, game, files, "undo", hits );
	report.expect ( !hits.empty ( ) && hits [ 0 ].kind == FINDING_ACTION && hits [ 0 ].words == "Undo" && hits [ 0 ].detail == "action  Ctrl+Z" && hits [ 0 ].line == "edit_undo", "and actions by name, title or keyword, with their shortcuts" );

	workshop::finding_search ( registry, at, &bench.game, bench.scene, game, files, "tick rate", hits );

	bool setting = false;

	for ( const workshop::find_hit& hit : hits )
		setting = setting || ( hit.words == "Tick rate" && hit.detail == "setting  Project" && hit.line == "settings_show page=project" );

	report.expect ( setting, "and settings, which open the Settings view at their page" );

	const char* titles [ ] = { "HDR", "Code colors", "Mixer", "Sub-tick input", "Changes a tick", "Random seed", "Posed joints", net::rules_settings [ 0 ].title, net::rules_worded [ 0 ].title };

	for ( const char* title : titles ) {

		bool found = false;

		workshop::finding_search ( registry, at, &bench.game, bench.scene, game, files, title, hits );

		for ( const workshop::find_hit& hit : hits )
			found = found || ( hit.rank == FINDING_SAME && hit.words == title && hit.line.starts ( "settings_show " ) );

		report.expect ( found, stock::writer ( ).add ( title ).add ( " is found as a setting" ).get ( ) );

	}

	workshop::finding_search ( registry, at, &bench.game, bench.scene, game, files, "e", hits );

	bool sorted = hits.count ( ) == FINDING_MOST;

	for ( int32_t i = 1; i < hits.count ( ); i++ )
		sorted = sorted && hits [ i - 1 ].rank <= hits [ i ].rank;

	report.expect ( sorted && hits [ 0 ].rank == FINDING_STARTS, "the same name comes first, then names that start with the words, hold them, and keywords" );

	shell_bench_open ( bench );
	shell_frame_point ( made, 0.0f, 0.0f, false );
	report.expect ( workshop::shell_shortcut ( made, "Ctrl+K" ) && made.finder.open, "Ctrl+K opens the finder, through finder_open" );

	shell_frame_point ( made, 0.0f, 0.0f, false );
	report.expect ( made.finder.shown && shell_hinted ( made, "Find actions" ) && made.ui.focus == shell_hinted ( made, "Find actions" )->id && shell_node ( made, gui::node_kind::TEXT, "Type to find" ), "over the editor, its field ready to type in" );

	made.ui.keys.typed = stock::text ( "Rock" );
	shell_frame_point ( made, 0.0f, 0.0f, false );
	shell_frame_point ( made, 0.0f, 0.0f, false );
	report.expect ( shell_menu_item ( made, "Rocket" ) && shell_menu_item ( made, "Rocket" )->hint.starts ( "entity  @" ), "what is found is listed as it is typed" );

	made.ui.keys.enter = true;
	shell_frame_point ( made, 0.0f, 0.0f, false );
	report.expect ( !made.finder.open && made.selected == rocket && made.status == "Selected Rocket", "Enter picks the first: an entity is selected" );

	workshop::shell_shortcut ( made, "Ctrl+K" );
	shell_frame_point ( made, 0.0f, 0.0f, false );
	made.ui.keys.typed = stock::text ( "hero" );
	shell_frame_point ( made, 0.0f, 0.0f, false );
	shell_frame_point ( made, 0.0f, 0.0f, false );

	if ( !report.expect ( shell_menu_item ( made, "hero.png" ) != nullptr, "files are found as their names are typed" ) )
		return;

	shell_click ( made, gui::node_kind::MENU_ITEM, "hero.png" );
	shell_frame_point ( made, 0.0f, 0.0f, false );
	report.expect ( !made.finder.open && made.content.picked == stock::path_join ( game, "art/hero.png" ) && made.content.folder == stock::path_join ( game, "art" ) && workshop::dock_is_shown ( made.layout, static_cast < int32_t > ( workshop::dock_view::CONTENT ) ), "a file is shown in the Content view, picked, even when the finder opens again right after a pick" );

	workshop::shell_shortcut ( made, "Ctrl+K" );
	shell_frame_point ( made, 0.0f, 0.0f, false );
	made.ui.keys.escape = true;
	shell_frame_point ( made, 0.0f, 0.0f, false );
	report.expect ( !made.finder.open, "and Escape closes it" );
	os::folder_remove_tree ( root );

}

void tests::content_tiles_change_their_size ( check& report ) {

	stock::text root;
	stock::text project_file;
	stock::text why;
	workshop::project opened;

	if ( !report.expect ( content_bench ( root, project_file ) && workshop::project_open ( project_file, opened, why ), why.get ( ) ) )
		return;

	shell_bench bench;
	workshop::shell& made = bench.made;
	const char* names [ BROWSING_TILES ] = { "small", "medium", "large" };
	const float sides [ BROWSING_TILES ] = { 44.0f, 72.0f, 112.0f };

	shell_bench_start ( bench );
	bench.at.game = &opened;
	shell_bench_open ( bench );
	report.expect ( made.content.tile_size == BROWSING_TILES_USUAL, "tiles are medium until another size is picked" );

	for ( int32_t i = 0; i < BROWSING_TILES; i++ ) {

		stock::text line = stock::writer ( ).add ( "content_tiles size=" ).add ( names [ i ] ).take ( );

		report.expect ( workshop::actions_command ( bench.registry, bench.at, line.get ( ) ).fine && made.content.tile_size == i, line.get ( ) );
		shell_frame_point ( made, 0.0f, 0.0f, false );
		shell_frame_point ( made, 0.0f, 0.0f, false );

		const gui::node* tile = content_tile ( made, "module" );

		if ( !report.expect ( tile != nullptr, "the folder has a tile" ) )
			continue;

		int32_t at = static_cast < int32_t > ( tile - made.ui.nodes.data ( ) );
		const gui::node& mark = made.ui.nodes [ gui::tile_icon ( made.ui, at ) ];

		report.expect ( mark.width == sides [ i ] && mark.height == sides [ i ] && mark.icon_size == TILE_ICON, "a tile keeps room for a picture of the picked size, its icon stays as it is" );
		report.expect ( stock::abs ( mark.x + mark.width * 0.5f - tile->x - tile->width * 0.5f ) <= 0.5f && mark.width < tile->width, "in the middle of the tile" );

		stock::writer said;
		int32_t notes = shell_audit_notes ( made, 1920.0f, 1080.0f, said );

		notes += shell_audit_notes ( made, 1100.0f, 700.0f, said );

		const gui::node* first = content_tile ( made, "art" );
		const gui::node* second = content_tile ( made, "module" );

		if ( i <= BROWSING_TILES_USUAL )
			report.expect ( first && second && first->y == second->y && second->x > first->x, "small and medium tiles stand side by side at 1100 by 700 too" );

		report.expect ( notes == 0, notes == 0 ? "nothing in the view is cut off, at 1920 by 1080 or at 1100 by 700" : said.get ( ) );

		stock::text file = stock::path_join ( root, PREFERRING_FILE );
		program::preference_values read;

		program::preferring_keep ( file, program::preferring_of ( made ) );
		program::preferring_read ( file, read );
		report.expect ( read.tile_size == i && read == program::preferring_of ( made ), "the size is kept with the editor's settings" );

	}

	report.expect ( !workshop::actions_command ( bench.registry, bench.at, "content_tiles size=huge" ).fine && made.content.tile_size == BROWSING_TILES - 1, "a size there is not is refused" );
	os::folder_remove_tree ( root );

}

bool tests::content_stripes_fill ( graphics::canvas& paint, gpu::commands list, void* given ) {

	const content_stripes& stripes = *static_cast < const content_stripes* > ( given );
	const float larger [ 6 ] = { stripes.scale, 0.0f, 0.0f, stripes.scale, 0.0f, 0.0f };

	graphics::canvas_transform_push ( paint, larger );
	graphics::canvas_picture ( paint, stripes.path, 0.0f, 0.0f, stripes.side, stripes.side );
	graphics::canvas_transform_pop ( paint );

	return true;

}

void tests::content_pictures_are_made_at_their_size ( check& report ) {

	stock::text root;
	gpu::device on = reference_device_open ( report );

	if ( !gpu::device_valid ( on ) || !report.expect ( os::folder_temp_make ( "lathe-tiles", root ) == os::file_error::NONE, "a folder is made for the picture" ) )
		return;

	const float clear [ 4 ] = { 1.0f, 0.0f, 0.0f, 1.0f };
	image::picture drawn;
	stock::list < uint8_t > bytes;
	content_stripes stripes;

	drawn.create ( CONTENT_STRIPES_SIDE, CONTENT_STRIPES_SIDE, image::layout::RGBA8 );
	stripes.path = stock::path_normalize ( stock::path_join ( root, "stripes.png" ) );
	stripes.side = 72.0f;

	for ( int32_t i = 0; i < CONTENT_STRIPES_SIDE * CONTENT_STRIPES_SIDE; i++ ) {

		uint8_t shade = i % CONTENT_STRIPES_SIDE / 4 % 2 == 0 ? 255 : 0;

		for ( int32_t c = 0; c < 4; c++ )
			drawn.pixels [ i * 4 + c ] = c == 3 ? 255 : shade;

	}

	image::png_write ( drawn, bytes );
	os::file_replace ( stripes.path, bytes );

	for ( int32_t twice = 1; twice <= 2; twice++ ) {

		int32_t side = 72 * twice;
		int32_t wrong = 0;
		stock::list < uint8_t > pixels;
		stock::text why;

		stripes.scale = static_cast < float > ( twice );

		if ( !report.expect ( graphics::offscreen_draw ( on, side, side, clear, content_stripes_fill, &stripes, pixels, why ), why.get ( ) ) )
			continue;

		for ( int32_t i = 0; i < side * side; i++ )
			wrong += stock::abs ( pixels [ i * 4 ] - ( i % side / twice % 2 == 0 ? 255 : 0 ) ) > 2 || stock::abs ( pixels [ i * 4 + 1 ] - pixels [ i * 4 ] ) > 2 ? 1 : 0;

		report.same ( wrong, 0, twice == 1 ? "a picture four times too large is drawn with every stripe one clean pixel wide" : "and on a screen of twice the scale it is made larger, not stretched" );

	}

	graphics::picture_cache cache;
	int32_t part = 0;

	cache.background = true;

	const int32_t sizes [ 3 ] = { 44, 72, 168 };

	for ( int32_t side : sizes ) {

		stock::text key = graphics::pictures_sized_key ( stripes.path, side );
		int64_t late = os::clock_now ( ) + 20000000000ll;
		int32_t at = graphics::pictures_find_shown ( cache, on, stripes.path, side );

		report.expect ( part == 0 ? at < 0 : at >= 0, part == 0 ? "the first is not there at once" : "while a new size is made, the one before it is shown" );

		while ( cache.slots [ *cache.places.find ( key ) ].loading && os::clock_now ( ) < late ) {

			assets_pictures_frame ( cache, on );
			os::clock_rest ( 1000000 );

		}

		at = graphics::pictures_find_shown ( cache, on, stripes.path, side );
		report.expect ( at >= 0 && cache.slots [ at ].width == side && cache.slots [ at ].height == side, "each size has a picture of its own" );
		part++;

	}

	report.same ( graphics::pictures_reload ( cache, on, stripes.path ), 3, "a changed file is made anew in every size" );
	graphics::pictures_stop ( cache, on );
	gpu::device_close ( on );
	os::folder_remove_tree ( root );

}

void tests::content_tests ( suite& into ) {

	into.add ( "content_lists_folders_first_with_kinds", content_lists_folders_first_with_kinds );
	into.add ( "content_actions_list_and_show", content_actions_list_and_show );
	into.add ( "content_actions_take_folders_from_the_game", content_actions_take_folders_from_the_game );
	into.add ( "content_view_browses_the_game_folder", content_view_browses_the_game_folder );
	into.add ( "content_double_click_names_the_file", content_double_click_names_the_file );
	into.add ( "content_double_click_watches_a_recording", content_double_click_watches_a_recording );
	into.add ( "content_double_click_opens_a_sound", content_double_click_opens_a_sound );
	into.add ( "content_finder_finds_actions_entities_and_files", content_finder_finds_actions_entities_and_files );
	into.add ( "content_tiles_change_their_size", content_tiles_change_their_size );
	into.add ( "content_pictures_are_made_at_their_size", content_pictures_are_made_at_their_size );

}