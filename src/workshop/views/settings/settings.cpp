#include "workshop/views/inking/inking.h"
#include "workshop/toolbar/toolbar.h"
#include "workshop/views/livery/livery.h"
#include "workshop/views/settings/settings.h"
#include "workshop/phrasing/phrasing.h"
#include "content/depot/courier/courier.h"
#include "workshop/arranging/arranging.h"
#include "workshop/configuring/configuring.h"
#include "workshop/editors/editors.h"
#include "workshop/pacing/pacing.h"
#include "workshop/profiling/profiling.h"
#include "workshop/display/display.h"
#include "workshop/introducing/introducing.h"
#include "workshop/makers/makers.h"
#include "play/session/session.h"
#include "gpu/surfaces/surfaces.h"
#include "gui/widgets/boxes/boxes.h"
#include "gui/widgets/label/label.h"
#include "gui/widgets/button/button.h"
#include "gui/widgets/field/field.h"
#include "gui/widgets/check/check.h"
#include "gui/widgets/tab/tab.h"
#include "gui/widgets/floating/floating.h"
#include "gui/widgets/scroller/scroller.h"
#include "stock/math/scalar/scalar.h"
#include "stock/strings/writer/writer.h"

void workshop::views_settings ( shell& made ) {

	gui::context& ui = made.ui;
	int32_t box = gui::panel ( ui, "settings", gui::tone::PANEL, made.look.space, made.look.space );
	stock::text wanted;

	gui::grow ( ui, box, 1.0f );
	gui::row ( ui, "settings pages", 2.0f );

	if ( gui::tab ( ui, "editor page", "Editor", made.settings_page == SETTINGS_EDITOR, false ) )
		made.settings_page = SETTINGS_EDITOR;

	if ( gui::tab ( ui, "code page", "Code", made.settings_page == SETTINGS_CODE, false ) )
		made.settings_page = SETTINGS_CODE;

	if ( gui::tab ( ui, "project page", "Project", made.settings_page == SETTINGS_PROJECT, false ) )
		made.settings_page = SETTINGS_PROJECT;

	if ( gui::tab ( ui, "physics page", "Physics", made.settings_page == SETTINGS_PHYSICS, false ) )
		made.settings_page = SETTINGS_PHYSICS;

	gui::end ( ui );

	int32_t list = gui::scroller ( ui, made.settings_page == SETTINGS_PROJECT ? "project rows" : "editor rows", made.look.space, made.look.space_small );
	const gui::node* before = gui::nodes_before ( ui, ui.nodes [ list ].id );

	gui::grow ( ui, list, 1.0f );
	made.settings_room = before ? before->width : 0.0f;

	if ( made.settings_page == SETTINGS_PROJECT )
		views_settings_project ( made, wanted );
	else if ( made.settings_page == SETTINGS_PHYSICS )
		views_settings_physics ( made, wanted );
	else if ( made.settings_page == SETTINGS_CODE )
		views_inking ( made, wanted );
	else
		views_settings_editor ( made, wanted );

	views_settings_seek ( made, list );
	gui::end ( ui );
	gui::end ( ui );

	if ( !wanted.empty ( ) )
		shell_act ( made, wanted.get ( ) );

}

void workshop::views_settings_seek ( shell& made, int32_t list ) {

	gui::context& ui = made.ui;
	const gui::node* room = gui::nodes_before ( ui, ui.nodes [ list ].id );

	if ( made.settings_row.empty ( ) || !room )
		return;

	for ( int32_t i = list + 1; i < ui.nodes.count ( ); i++ ) {

		const gui::node* before = gui::nodes_before ( ui, ui.nodes [ i ].id );

		if ( !before || ui.nodes [ i ].kind != gui::node_kind::TEXT || !ui.nodes [ i ].words.starts ( made.settings_row.get ( ) ) )
			continue;

		ui.nodes [ list ].scroll = stock::max ( room->scroll + before->y - room->y - made.look.space, 0.0f );
		made.settings_row = stock::text ( );

		return;

	}

	shell_say ( made, stock::writer ( ).add ( "No setting on this page starts with " ).add ( made.settings_row ).get ( ) );
	made.settings_row = stock::text ( );

}

float workshop::views_settings_label_width ( const shell& made ) {

	if ( made.settings_room <= 0.0f )
		return SETTINGS_LABEL_WIDTH;

	return stock::clamp ( made.settings_room * SETTINGS_LABEL_SHARE, SETTINGS_LABEL_LEAST, SETTINGS_LABEL_WIDTH );

}

float workshop::views_settings_control_width ( const shell& made ) {

	if ( made.settings_room <= 0.0f )
		return SETTINGS_CONTROL_WIDTH;

	return stock::clamp ( made.settings_room - views_settings_label_width ( made ) - made.look.space * 3.0f, SETTINGS_CONTROL_LEAST, SETTINGS_CONTROL_WIDTH );

}

int32_t workshop::views_settings_row ( shell& made, const char* key, const char* name, const char* note ) {

	gui::context& ui = made.ui;
	int32_t row = gui::row ( ui, key, made.look.space );
	int32_t words = gui::column ( ui, "words", 2.0f );

	gui::align ( ui, row, gui::node_align::CENTER );
	gui::size ( ui, words, views_settings_label_width ( made ), 0.0f );

	int32_t called = gui::label ( ui, name, gui::tone::TEXT );

	ui.nodes [ called ].cut_end = true;

	if ( note [ 0 ] )
		gui::label ( ui, gui::floating_wrap ( ui, stock::text ( note ), views_settings_label_width ( made ) ).get ( ), gui::tone::TEXT_DIM );

	gui::end ( ui );

	return row;

}

void workshop::views_settings_head ( shell& made, const char* name ) {

	gui::context& ui = made.ui;
	int32_t row = gui::row ( ui, name, made.look.space, made.look.space_small );

	gui::align ( ui, row, gui::node_align::CENTER );
	ui.nodes [ row ].fill = gui::tone::RAISED;
	ui.nodes [ row ].radius = made.look.radius;
	ui.nodes [ row ].want_height = made.look.control_height;
	gui::label ( ui, name, gui::tone::TEXT );
	gui::end ( ui );

}

void workshop::views_settings_language ( shell& made, stock::text& wanted ) {

	gui::context& ui = made.ui;
	stock::list < stock::text > options;
	stock::list < stock::text > codes;
	const stock::text& name = made.phrases.table.name;
	const stock::text& code = made.phrases.table.code;
	int32_t picked = -1;

	if ( !made.editor_languages_seen ) {

		stock::list < stock::text > folders;

		made.editor_languages.clear ( );
		phrasing_folders ( folders );
		phrasing_languages ( folders, made.editor_languages );
		made.editor_languages_seen = true;

	}

	options.push ( stock::text ( "English" ) );
	codes.push ( stock::text ( PHRASING_ENGLISH ) );

	for ( const gui::language_table& one : made.editor_languages ) {

		options.push ( one.name );
		codes.push ( one.code );

	}

	views_settings_row ( made, "language row", "Language", "From phrase files in the languages folder" );

	int32_t at = ui.nodes.count ( );

	if ( gui::choice ( ui, "language", name.empty ( ) ? "English" : name.get ( ), options, picked ) && picked >= 0 && picked < options.count ( ) )
		wanted = action_line ( "editor_language" ).text ( "language", codes [ picked ].get ( ) ).take ( );

	gui::choice_flags ( ui, at, code.empty ( ) ? PHRASING_ENGLISH : code.get ( ), codes );
	ui.nodes [ at ].want_width = views_settings_control_width ( made );
	gui::end ( ui );

}

void workshop::views_settings_editor ( shell& made, stock::text& wanted ) {

	gui::context& ui = made.ui;
	stock::list < stock::text > options;
	int32_t picked = -1;
	const char* themes [ 3 ] = { "system", "dark", "light" };
	const char* theme_words [ 3 ] = { "Follow Windows", "Dark", "Light" };
	const int32_t sizes [ 7 ] = { 50, 75, 90, 100, 125, 150, 200 };

	views_settings_row ( made, "theme row", "Theme", "Dark, light, or as Windows is set" );
	options.clear ( );

	for ( const char* one : theme_words )
		options.push ( stock::text ( one ) );

	int32_t at = ui.nodes.count ( );

	if ( gui::choice ( ui, "theme", theme_words [ stock::clamp ( made.theme_mode, 0, 2 ) ], options, picked ) && picked >= 0 && picked < 3 )
		wanted = action_line ( "theme_use" ).text ( "theme", themes [ picked ] ).take ( );

	ui.nodes [ at ].want_width = views_settings_control_width ( made );
	gui::end ( ui );

	views_settings_language ( made, wanted );
	views_settings_row ( made, "size row", "Interface size", "Ctrl and the wheel change it too" );
	options.clear ( );

	int32_t now = static_cast < int32_t > ( stock::round ( made.zoom * 100.0f ) );
	stock::writer shown;

	shown.number ( now ).add ( " percent" );

	for ( int32_t one : sizes )
		options.push ( stock::text ( stock::writer ( ).number ( one ).add ( " percent" ).get ( ) ) );

	at = ui.nodes.count ( );
	picked = -1;

	if ( gui::choice ( ui, "size", shown.get ( ), options, picked ) && picked >= 0 && picked < 7 )
		wanted = action_line ( "zoom_set" ).number ( "percent", sizes [ picked ] ).take ( );

	ui.nodes [ at ].want_width = views_settings_control_width ( made );
	gui::end ( ui );

	views_settings_row ( made, "tiles row", "Tile size", "How large pictures are in the Content view" );
	options.clear ( );

	for ( int32_t i = 0; i < BROWSING_TILES; i++ )
		options.push ( stock::text ( browsing_tile_title ( i ) ) );

	at = ui.nodes.count ( );
	picked = -1;

	if ( gui::choice ( ui, "tiles", browsing_tile_title ( made.content.tile_size ), options, picked ) && picked >= 0 && picked < BROWSING_TILES )
		wanted = action_line ( "content_tiles" ).text ( "size", browsing_tile_name ( picked ) ).take ( );

	ui.nodes [ at ].want_width = views_settings_control_width ( made );
	gui::end ( ui );

	views_settings_row ( made, "rate row", "Frame rate", "How many frames a second the editor draws" );
	options.clear ( );

	for ( int32_t i = 0; i < PACING_RATES; i++ )
		options.push ( pacing_rate_label ( pacing_rate_value ( i ) ) );

	at = ui.nodes.count ( );
	picked = -1;

	if ( gui::choice ( ui, "rate", pacing_rate_label ( made.frame_cap ).get ( ), options, picked ) && picked >= 0 && picked < PACING_RATES )
		wanted = action_line ( "game_frame_rate" ).text ( "fps", pacing_rate_name ( pacing_rate_value ( picked ) ) ).take ( );

	ui.nodes [ at ].want_width = views_settings_control_width ( made );
	gui::end ( ui );

	stock::text hdr_note = display_hdr_said ( made.hdr_facts, made.hdr_known, made.hdr_range, made.hdr_shown );

	views_settings_row ( made, "hdr row", "HDR", hdr_note.get ( ) );
	options.clear ( );

	for ( int32_t i = 0; i < DISPLAY_RANGES; i++ )
		options.push ( stock::text ( display_range_word ( i ) ) );

	at = ui.nodes.count ( );
	picked = -1;

	if ( gui::choice ( ui, "hdr", display_range_word ( made.hdr_range ), options, picked ) && picked >= 0 && picked < DISPLAY_RANGES )
		wanted = action_line ( "display_hdr" ).text ( "range", gpu::color_range_name ( static_cast < gpu::color_range > ( picked ) ) ).take ( );

	ui.nodes [ at ].want_width = views_settings_control_width ( made );
	gui::end ( ui );

	views_settings_row ( made, "stats row", "Show stats", "Frames a second and frame times over the Game view" );

	if ( gui::check ( ui, "stats", made.stats_shown ) )
		wanted = stock::text ( made.stats_shown ? "game_stats shown=off" : "game_stats shown=on" );

	gui::end ( ui );

	views_settings_row ( made, "check row", "Check code while typing", "Marks mistakes before a save, with clang" );

	if ( gui::check ( ui, "checking", !made.check_off ) )
		wanted = stock::text ( made.check_off ? "code_checking checking=on" : "code_checking checking=off" );

	gui::end ( ui );

	views_settings_row ( made, "code editor row", "Code editor", "What Open in code editor starts" );
	options.clear ( );

	for ( int32_t i = 0; i < EDITORS_COUNT; i++ )
		options.push ( stock::text ( editors_title ( i ) ) );

	at = ui.nodes.count ( );
	picked = -1;

	if ( gui::choice ( ui, "code editor", editors_title ( made.code_editor ), options, picked ) && picked >= 0 && picked < EDITORS_COUNT )
		wanted = action_line ( "code_editor_use" ).text ( "editor", editors_name ( picked ) ).take ( );

	ui.nodes [ at ].want_width = views_settings_control_width ( made );
	gui::end ( ui );

	for ( int32_t i = 0; i < MAKERS_KINDS; i++ )
		views_settings_maker ( made, i, wanted );

	views_livery ( made, wanted );

	float most = made.settings_room > 0.0f ? made.settings_room - made.look.space * 2.0f : SETTINGS_LABEL_WIDTH * 2.0f;

	gui::label ( ui, gui::floating_wrap ( ui, stock::text ( "These are kept in Lathe's settings folder and apply to every project." ), most ).get ( ), gui::tone::TEXT_DIM );

}

void workshop::views_settings_maker ( shell& made, int32_t which, stock::text& wanted ) {

	gui::context& ui = made.ui;
	const maker_facts& one = makers_facts [ which ];
	stock::text typed;
	stock::text now = made.at && which < made.at->makers.count ( ) ? made.at->makers [ which ] : stock::text ( );

	views_settings_row ( made, one.name, one.title, one.note );

	int32_t at = ui.nodes.count ( );

	if ( gui::field_kept ( gui::text_field ( ui, one.name, now.get ( ), typed ) ) && !( typed == now ) )
		wanted = action_line ( "program_set" ).text ( "kind", one.name ).text ( "path", typed ).take ( );

	gui::field_hint ( ui, at, "The system's program" );
	gui::grow ( ui, at, 1.0f );

	int32_t pick = ui.nodes.count ( );

	if ( gui::button ( ui, "Browse..." ) )
		made.settings_browse = stock::writer ( ).add ( MAKERS_BROWSE ).add ( one.name ).take ( );

	gui::tip ( ui, pick, "Pick it with the system's file dialog" );
	gui::end ( ui );

}

void workshop::views_settings_systems ( shell& made, const project& game, stock::text& wanted ) {

	gui::context& ui = made.ui;
	const world::world* authored = shell_world ( made );
	world::schedule known;

	if ( made.play.playing )
		play::play_systems_known ( *made.play.in, &made.play.plan, known );
	else if ( authored )
		play::play_systems_known ( *authored, made.authoring_plan, known );

	if ( known.systems.empty ( ) )
		return;

	views_settings_head ( made, "Systems" );
	float most = made.settings_room > 0.0f ? made.settings_room - made.look.space * 2.0f : SETTINGS_LABEL_WIDTH * 2.0f;

	gui::label ( ui, gui::floating_wrap ( ui, stock::text ( "Run a system once every few ticks, or turn it off. Kept in the project; used at once while playing." ), most ).get ( ), gui::tone::TEXT_DIM );

	for ( const world::system_record& one : known.systems ) {

		const play::system_rule* rule = play::timing_rule_find ( game.time, one.name );
		int32_t every = rule ? rule->every : 1;
		bool on = !( rule && rule->off );
		stock::writer key;
		stock::writer note;
		stock::writer shown;
		stock::text typed;

		key.add ( "system " ).add ( one.name );
		note.add ( "Runs in the " ).add ( world::phase_name ( one.when ) ).add ( " phase" ).add ( every > 1 ? stock::text ( stock::writer ( ).add ( ", once in " ).number ( every ).add ( " ticks" ).get ( ) ).get ( ) : "" ).add ( one.ahead ? ", and before each picture" : "" ).add ( one.always ? ", paused or not" : "" );

		if ( !one.scene_file.empty ( ) )
			note.add ( ", while " ).add ( one.scene_file ).add ( " is open" );

		shown.number ( every );
		views_settings_row ( made, key.get ( ), one.name.get ( ), note.get ( ) );

		int32_t at = ui.nodes.count ( );

		if ( gui::field_kept ( gui::text_field ( ui, "every", shown.get ( ), typed ) ) && !( typed == stock::text ( shown.get ( ) ) ) )
			wanted = action_line ( "system_set" ).text ( "name", one.name ).text ( "every", typed ).text ( "on", on ? "on" : "off" ).take ( );

		ui.nodes [ at ].want_width = SETTINGS_EVERY_WIDTH;
		gui::tip ( ui, at, "Ticks between runs; 1 runs it every tick" );

		if ( gui::check ( ui, "on", on ) )
			wanted = action_line ( "system_set" ).text ( "name", one.name ).number ( "every", every ).text ( "on", on ? "off" : "on" ).take ( );

		gui::end ( ui );

	}

}

void workshop::views_settings_physics ( shell& made, stock::text& wanted ) {

	gui::context& ui = made.ui;

	if ( !made.at || !made.at->game ) {

		gui::label ( ui, "Open a project to change its physics layers", gui::tone::TEXT_DIM );

		return;

	}

	const project& game = *made.at->game;
	stock::list < int32_t > shown;
	int32_t unused = MEETING_NONE;

	for ( int32_t i = 0; i < SHAPES_LAYERS; i++ ) {

		if ( i == 0 || play::meeting_used ( game.layers, i ) )
			shown.push ( i );
		else if ( unused == MEETING_NONE )
			unused = i;

	}

	views_settings_head ( made, "Layers" );

	float most = made.settings_room > 0.0f ? made.settings_room - made.look.space * 2.0f : SETTINGS_LABEL_WIDTH * 2.0f;

	gui::label ( ui, gui::floating_wrap ( ui, stock::text ( "Colliders on two layers touch where their box is checked. Cameras choose what they draw by the same names. Kept in the project; used at once while playing." ), most ).get ( ), gui::tone::TEXT_DIM );

	int32_t head = gui::row ( ui, "layer numbers", made.look.space_small );

	gui::align ( ui, head, gui::node_align::CENTER );
	gui::size ( ui, gui::label ( ui, "", gui::tone::TEXT_DIM ), SETTINGS_LAYER_NUMBER + SETTINGS_LAYER_NAME + made.look.space_small, 0.0f );

	for ( int32_t c = 0; c < shown.count ( ); c++ ) {

		int32_t number = gui::label ( ui, stock::writer ( ).number ( shown [ c ] ).get ( ), gui::tone::TEXT_DIM, c + 1 );

		gui::size ( ui, number, SETTINGS_LAYER_CELL, 0.0f );
		ui.nodes [ number ].inset = SETTINGS_LAYER_INSET;
		gui::tip ( ui, number, play::meeting_label ( game.layers, shown [ c ] ).get ( ) );

	}

	gui::end ( ui );

	for ( int32_t i = 0; i < shown.count ( ); i++ ) {

		int32_t layer = shown [ i ];
		stock::text name = play::meeting_label ( game.layers, layer );
		stock::text typed;
		int32_t row = gui::row ( ui, "layer", made.look.space_small, 0.0f, i );

		gui::align ( ui, row, gui::node_align::CENTER );
		gui::size ( ui, gui::label ( ui, stock::writer ( ).number ( layer ).get ( ), gui::tone::TEXT_DIM ), SETTINGS_LAYER_NUMBER, 0.0f );

		int32_t field = ui.nodes.count ( );

		if ( gui::field_kept ( gui::text_field ( ui, "name", game.layers.names [ layer ].get ( ), typed ) ) && !( typed == game.layers.names [ layer ] ) )
			wanted = stock::text ( stock::writer ( ).add ( "layer_name layer=" ).number ( layer ).add ( " name=" ).add ( actions_quoted ( typed ) ).get ( ) );

		ui.nodes [ field ].want_width = SETTINGS_LAYER_NAME;
		gui::field_hint ( ui, field, name.get ( ) );

		for ( int32_t c = 0; c <= i; c++ ) {

			int32_t other = shown [ c ];
			bool touch = ( ( game.layers.apart [ layer ] >> other ) & 1u ) == 0;
			int32_t cell = gui::row ( ui, "cell", 0.0f, 0.0f, c );

			gui::size ( ui, cell, SETTINGS_LAYER_CELL, 0.0f );

			int32_t box = ui.nodes.count ( );

			if ( gui::check ( ui, "touch", touch ) )
				wanted = stock::text ( stock::writer ( ).add ( "layer_touch a=" ).number ( layer ).add ( " b=" ).number ( other ).add ( touch ? " on=off" : " on=on" ).get ( ) );

			gui::tip ( ui, box, stock::writer ( ).add ( name ).add ( " and " ).add ( play::meeting_label ( game.layers, other ) ).add ( touch ? " touch" : " pass through each other" ).get ( ) );
			gui::end ( ui );

		}

		gui::end ( ui );

	}

	gui::row ( ui, "layer add" );

	if ( unused != MEETING_NONE && gui::button ( ui, "Add layer" ) )
		wanted = stock::text ( stock::writer ( ).add ( "layer_name layer=" ).number ( unused ).add ( " name=" ).add ( actions_quoted ( play::meeting_label ( game.layers, unused ) ) ).get ( ) );

	gui::end ( ui );

}

void workshop::views_settings_text ( shell& made, const char* key, const char* name, const char* note, const stock::text& value, const char* field, bool browse, stock::text& wanted ) {

	gui::context& ui = made.ui;
	stock::text typed;

	views_settings_row ( made, key, name, note );

	int32_t at = ui.nodes.count ( );

	if ( gui::field_kept ( gui::text_field ( ui, field, value.get ( ), typed ) ) && !( typed == value ) )
		wanted = action_line ( "project_set" ).text ( "field", field ).text ( "value", typed ).take ( );

	gui::grow ( ui, at, 1.0f );

	if ( browse ) {

		int32_t pick = ui.nodes.count ( );

		if ( gui::button ( ui, "Browse..." ) )
			made.settings_browse = stock::text ( field );

		gui::tip ( ui, pick, "Pick it with the system's file dialog" );

	}

	gui::end ( ui );

}

void workshop::views_settings_checks ( shell& made, const project& game, stock::text& wanted ) {

	gui::context& ui = made.ui;
	const char* shown [ CHECKING_LEVELS ] = { "Off", "Say so", "Stop a ship" };
	stock::list < stock::text > levels;

	for ( const char* one : shown )
		levels.push ( stock::text ( one ) );

	views_settings_head ( made, "File checks" );

	for ( int32_t i = 0; i < CHECKING_RULES; i++ ) {

		const content::check_facts& one = content::checking_facts [ i ];
		int32_t picked = -1;

		views_settings_row ( made, one.name, one.title, one.tip );

		int32_t at = ui.nodes.count ( );

		if ( gui::choice ( ui, one.title, shown [ static_cast < int32_t > ( game.checks.of [ i ] ) ], levels, picked ) && picked >= 0 && picked < CHECKING_LEVELS )
			wanted = stock::writer ( ).add ( "project_set field=" CONFIGURING_CHECK ).add ( one.name ).add ( " value=" ).add ( content::checking_levels [ picked ] ).take ( );

		gui::grow ( ui, at, 1.0f );
		gui::end ( ui );

	}

}

void workshop::views_settings_budgets ( shell& made, const project& game, stock::text& wanted ) {

	views_settings_head ( made, "Memory budgets" );

	for ( int32_t t = 0; t < BUDGETS_TAGS; t++ ) {

		stock::memory_tag tag = static_cast < stock::memory_tag > ( t );
		const char* name = stock::memory_tag_name ( tag );
		stock::writer key;
		stock::writer note;
		stock::writer field;
		stock::writer most;

		if ( tag == stock::memory_tag::TESTS )
			continue;

		key.add ( "budget " ).add ( name );
		field.add ( BUDGETS_FIELD ).add ( name );
		most.number ( game.budgets.megabytes [ t ] );
		note.add ( "Megabytes, 0 for no limit; " );
		profiling_bytes ( note, stock::memory_used ( tag ).bytes );
		note.add ( " now" );
		views_settings_text ( made, key.get ( ), name, note.get ( ), stock::text ( most.get ( ) ), field.get ( ), false, wanted );

	}

}

void workshop::views_settings_word ( shell& made, stock::text& wanted ) {

	gui::context& ui = made.ui;
	stock::text typed;

	views_settings_row ( made, "cache word row", "Cache word", "The word the cache server was started with, kept on this PC only" );

	int32_t at = ui.nodes.count ( );

	if ( gui::field_kept ( gui::text_field ( ui, "cache word", "", typed ) ) && !typed.empty ( ) )
		wanted = action_line ( "cache_word" ).text ( "word", typed ).take ( );

	gui::field_hint ( ui, at, "The server's word" );
	gui::grow ( ui, at, 1.0f );
	gui::end ( ui );

}

void workshop::views_settings_intros ( shell& made, const project& game, stock::text& wanted ) {

	gui::context& ui = made.ui;

	views_settings_head ( made, "Intro films" );

	for ( int32_t i = 0; i < game.intros.count ( ); i++ )
		views_settings_intro ( made, game.intros [ i ], i, wanted );

	if ( game.intros.count ( ) < INTROS_MOST )
		views_settings_intro ( made, content::intro_film ( ), -1, wanted );

	if ( game.intros.empty ( ) )
		return;

	views_settings_row ( made, "intro play row", "Try them", "Plays the scene with its intro films first" );

	if ( gui::button ( ui, "Play" ) )
		wanted = stock::text ( "play_start intro=true" );

	gui::end ( ui );

}

void workshop::views_settings_intro ( shell& made, const content::intro_film& film, int32_t place, stock::text& wanted ) {

	gui::context& ui = made.ui;
	stock::text typed;
	bool fresh = place < 0;
	stock::text title = fresh ? stock::text ( "Add a film" ) : stock::writer ( ).add ( "Film " ).number ( place + 1 ).take ( );
	stock::text key = stock::writer ( ).add ( "intro row " ).number ( place ).take ( );
	action_line line ( "intro_set" );

	views_settings_row ( made, key.get ( ), title.get ( ), fresh ? "A shipped game plays it before its first scene" : "Ticked, any key or click goes on" );

	int32_t at = ui.nodes.count ( );

	if ( gui::field_kept ( gui::text_field ( ui, "film", film.path.get ( ), typed ) ) && !typed.empty ( ) && !( typed == film.path ) )
		wanted = line.text ( "path", typed ).truth ( "hold", film.held ).number ( "at", place + 1 ).take ( );

	gui::field_hint ( ui, at, "A film in the game's folder" );
	gui::grow ( ui, at, 1.0f );

	int32_t pick = ui.nodes.count ( );

	if ( gui::button ( ui, "Browse..." ) )
		made.settings_browse = stock::writer ( ).add ( INTRODUCING_BROWSE ).number ( place + 1 ).take ( );

	gui::tip ( ui, pick, "Pick it with the system's file dialog" );

	if ( !fresh ) {

		int32_t skips = ui.nodes.count ( );

		if ( gui::check ( ui, "skips", !film.held ) )
			wanted = line.text ( "path", film.path ).truth ( "hold", !film.held ).number ( "at", place + 1 ).take ( );

		gui::tip ( ui, skips, "Any key, button or click goes on to what comes next" );

		int32_t away = ui.nodes.count ( );

		if ( shell_icon_tool ( made, "Take this film out", "intro_drop", gui::glyph::CLOSE, gui::tone::NONE ) )
			wanted = action_line ( "intro_drop" ).number ( "at", place + 1 ).take ( );

		ui.nodes [ away ].want_width = made.look.control_height;
		ui.nodes [ away ].want_height = made.look.control_height;

	}

	gui::end ( ui );

}

void workshop::views_settings_project ( shell& made, stock::text& wanted ) {

	gui::context& ui = made.ui;

	if ( !made.at || !made.at->game ) {

		gui::label ( ui, "Open a project to change its settings", gui::tone::TEXT_DIM );

		return;

	}

	const project& game = *made.at->game;
	stock::writer width;
	stock::writer height;
	stock::list < stock::text > options;
	int32_t picked = -1;

	width.number ( game.width );
	height.number ( game.height );
	views_settings_text ( made, "name row", "Name", "The shipped program is named after it", game.name, "name", false, wanted );
	views_settings_text ( made, "scene row", "Scene", "The scene the game starts in", game.scene, "scene", true, wanted );
	views_settings_text ( made, "module row", "Code", "The folder of the game's C++ code", game.module, "module", true, wanted );
	views_settings_text ( made, "actions row", "Controls", "The action file that maps keys and pads to actions", game.actions, "actions", true, wanted );
	views_settings_text ( made, "mixer row", "Mixer", "The file with its buses, effects and moods", game.mixer, "mixer", true, wanted );
	views_settings_text ( made, "width row", "Window width", "The shipped game's starting size, in pixels", stock::text ( width.get ( ) ), "width", false, wanted );
	views_settings_text ( made, "height row", "Window height", "", stock::text ( height.get ( ) ), "height", false, wanted );
	views_settings_row ( made, "screen row", "Starts in", "Full screen or a window; F11 switches in the game" );
	options.push ( stock::text ( "Full screen" ) );
	options.push ( stock::text ( "Window" ) );

	int32_t at = ui.nodes.count ( );

	if ( gui::choice ( ui, "screen", options [ game.windowed ? 1 : 0 ].get ( ), options, picked ) && picked >= 0 && picked < 2 )
		wanted = action_line ( "project_set" ).text ( "field", "screen" ).text ( "value", picked == 1 ? CONFIGURING_WINDOW : CONFIGURING_FULL ).take ( );

	gui::grow ( ui, at, 1.0f );
	gui::end ( ui );
	views_settings_text ( made, "console row", "Console key", "Opens the shipped game's console, as F1; empty for none", game.console, "console", false, wanted );
	views_settings_row ( made, "compiler row", "Compiler", "clang, or Lathe's own C++ compiler" );
	options.clear ( );
	options.push ( stock::text ( "clang" ) );
	options.push ( stock::text ( "lathe" ) );
	picked = -1;
	at = ui.nodes.count ( );

	if ( gui::choice ( ui, "compiler", game.compiler == code::build_compiler::LATHE ? "lathe" : "clang", options, picked ) && picked >= 0 && picked < 2 )
		wanted = action_line ( "project_set" ).text ( "field", "compiler" ).text ( "value", options [ picked ] ).take ( );

	gui::grow ( ui, at, 1.0f );
	gui::end ( ui );
	views_settings_row ( made, "guard row", "Check while playing", "Tells of bad indexes, empty pointers and sums that do not fit, in the editor only; needs clang" );
	options.clear ( );
	options.push ( stock::text ( "off" ) );
	options.push ( stock::text ( "on" ) );
	picked = -1;
	at = ui.nodes.count ( );

	if ( gui::choice ( ui, "guard", options [ game.guarded ? 1 : 0 ].get ( ), options, picked ) && picked >= 0 && picked < 2 )
		wanted = action_line ( "project_set" ).text ( "field", "guard" ).text ( "value", options [ picked ] ).take ( );

	gui::grow ( ui, at, 1.0f );
	gui::end ( ui );

	int32_t way = -1;

	views_settings_row ( made, "sketches row", "Sketches in the shipped game", "What systems draw with lathe::sketch: left out, in it but hidden until the console shows them, or shown" );
	options.clear ( );
	options.push ( stock::text ( "Left out" ) );
	options.push ( stock::text ( "Hidden" ) );
	options.push ( stock::text ( "Shown" ) );
	at = ui.nodes.count ( );

	if ( gui::choice ( ui, "sketches", options [ static_cast < int32_t > ( game.sketches ) ].get ( ), options, way ) && way >= 0 && way < SKETCHES_SHIPPED )
		wanted = action_line ( "project_set" ).text ( "field", SKETCHES_WORD ).text ( "value", play::sketches_ways [ way ] ).take ( );

	gui::grow ( ui, at, 1.0f );
	gui::end ( ui );

	int32_t care = -1;

	views_settings_row ( made, "pictures row", "Pictures", "How carefully they are packed for the graphics card" );
	options.clear ( );

	for ( const char* one : graphics::pack_care_names )
		options.push ( stock::text ( one ) );

	at = ui.nodes.count ( );

	if ( gui::choice ( ui, "pictures", graphics::pack_care_names [ static_cast < int32_t > ( game.pictures ) ], options, care ) && care >= 0 && care < options.count ( ) )
		wanted = stock::text ( stock::writer ( ).add ( "project_set field=pictures value=" ).add ( options [ care ] ).get ( ) );

	gui::grow ( ui, at, 1.0f );
	gui::end ( ui );

	stock::writer rate;
	stock::writer catch_up;
	stock::writer speed;
	stock::writer changes;
	stock::writer keep;
	stock::writer seed;
	stock::writer joints;
	stock::writer budget;
	stock::writer heft;
	stock::writer stencils;

	if ( game.time.seed == TIMING_SEED_NEW )
		seed.add ( "new" );
	else
		seed.number ( game.time.seed );

	joints.number ( game.time.posed_joints );
	budget.number ( game.time.culling.pictures );
	heft.number ( game.time.culling.models );
	stencils.number ( game.time.stencils );
	changes.number ( game.time.moments.most );
	rate.number ( game.time.rate );
	catch_up.number ( game.time.catch_up );
	speed.fixed ( game.time.speed, 2 );
	keep.fixed ( game.time.keep, 1 );
	views_settings_text ( made, "tick rate row", "Tick rate", "Ticks a second, in the editor and shipped", stock::text ( rate.get ( ) ), "tick_rate", false, wanted );
	views_settings_text ( made, "catch up row", "Catch-up", "Most ticks one late frame runs", stock::text ( catch_up.get ( ) ), "catch_up", false, wanted );
	views_settings_text ( made, "frames row", "Frames a second", "screen, unlimited or a number, in the shipped game", pacing_rate_name ( game.time.frames ), "frames", false, wanted );
	views_settings_text ( made, "speed row", "Speed", "Against the clock; 0.5 is slow motion", stock::text ( speed.get ( ) ), "speed", false, wanted );
	views_settings_row ( made, "smooth row", "Smooth drawing", "Draw between the last two ticks" );

	if ( gui::check ( ui, "smooth", game.time.smooth ) )
		wanted = stock::text ( game.time.smooth ? "project_set field=smooth value=off" : "project_set field=smooth value=on" );

	gui::end ( ui );
	views_settings_row ( made, "sub tick row", "Sub-tick input", "Keep the moment inside a tick at which input changed" );

	if ( gui::check ( ui, "sub tick", game.time.moments.on ) )
		wanted = stock::text ( game.time.moments.on ? "project_set field=sub_tick value=off" : "project_set field=sub_tick value=on" );

	gui::end ( ui );
	views_settings_row ( made, "by sound row", "Tick by the sound", "Keep time with the sound device" );

	if ( gui::check ( ui, "by sound", game.time.by_sound ) )
		wanted = stock::text ( game.time.by_sound ? "project_set field=by_sound value=off" : "project_set field=by_sound value=on" );

	gui::end ( ui );
	views_settings_text ( made, "changes row", "Changes a tick", "Most input changes one tick keeps, 1 to 32", stock::text ( changes.get ( ) ), "changes", false, wanted );
	views_settings_text ( made, "seed row", "Random seed", "A number, or new for another each start", stock::text ( seed.get ( ) ), "seed", false, wanted );
	views_settings_text ( made, "posed joints row", "Posed joints", "Most joints posed a tick; 0 is no limit", stock::text ( joints.get ( ) ), "posed_joints", false, wanted );
	views_settings_text ( made, "picture budget row", "Picture budget", "Most MB material pictures take; 0 is no limit", stock::text ( budget.get ( ) ), "picture_budget", false, wanted );
	views_settings_text ( made, "model budget row", "Model budget", "Most MB models take; 0 is no limit", stock::text ( heft.get ( ) ), "model_budget", false, wanted );
	views_settings_text ( made, "stencils row", "Stencils", "Most stencils one 2D view draws, 0 to 256", stock::text ( stencils.get ( ) ), "stencils", false, wanted );
	views_settings_row ( made, "picture pages row", "Shared pages", "Keep small pictures together for fewer draw calls" );

	if ( gui::check ( ui, "picture pages", game.time.picture_pages ) )
		wanted = stock::text ( game.time.picture_pages ? "project_set field=picture_pages value=off" : "project_set field=picture_pages value=on" );

	gui::end ( ui );
	views_settings_row ( made, "tight sprites row", "Tight sprites", "Leave the clear parts around a sprite undrawn" );

	if ( gui::check ( ui, "tight sprites", game.time.tight_sprites ) )
		wanted = stock::text ( game.time.tight_sprites ? "project_set field=tight_sprites value=off" : "project_set field=tight_sprites value=on" );

	gui::end ( ui );

	for ( int32_t i = 0; i < static_cast < int32_t > ( graphics::cull_rule::COUNT ); i++ ) {

		const graphics::cull_row& one = graphics::cull_rows [ i ];

		views_settings_row ( made, one.name, one.title, one.tip );

		if ( gui::check ( ui, one.title, !game.time.culling.off [ i ] ) )
			wanted = action_line ( "project_set" ).text ( "field", one.name ).text ( "value", game.time.culling.off [ i ] ? "on" : "off" ).take ( );

		gui::end ( ui );

	}

	views_settings_text ( made, "keep row", "Keep assets", "Seconds a dropped asset stays loaded", stock::text ( keep.get ( ) ), "keep", false, wanted );
	views_settings_intros ( made, game, wanted );
	views_settings_head ( made, "Shared files" );

	stock::text answers = content::speaking_is ( game.cache ) ? content::courier_words ( game.cache ) : stock::text ( );

	views_settings_text ( made, "cache row", "Shared cache", answers.empty ( ) ? "A folder the team shares, or a cache server as lathe:// and its address" : answers.get ( ), game.cache, "cache", true, wanted );

	if ( content::speaking_is ( game.cache ) )
		views_settings_word ( made, wanted );

	views_settings_text ( made, "vault row", "Vault", "A folder that large files are kept in, outside version control", game.vault, "vault", true, wanted );
	views_settings_head ( made, "Network" );

	for ( const net::rule_setting& one : net::rules_settings ) {

		stock::writer shown;

		if ( net::rules_switch ( one ) ) {

			views_settings_row ( made, one.field, one.title, one.note );

			if ( gui::check ( ui, one.field, game.online.*one.value > 0.0 ) )
				wanted = stock::writer ( ).add ( "project_set field=" ).add ( one.field ).add ( game.online.*one.value > 0.0 ? " value=0" : " value=1" ).take ( );

			gui::end ( ui );

			continue;

		}

		if ( one.whole )
			shown.number ( static_cast < int64_t > ( game.online.*one.value ) );
		else
			shown.fixed ( game.online.*one.value, 1 );

		views_settings_text ( made, one.field, one.title, one.note, shown.take ( ), one.field, false, wanted );

	}

	for ( const net::rule_words& one : net::rules_worded )
		views_settings_text ( made, one.title, one.title, one.note, game.online.*one.value, one.field, false, wanted );

	views_settings_checks ( made, game, wanted );
	views_settings_budgets ( made, game, wanted );
	views_settings_systems ( made, game, wanted );

	stock::text kept ( stock::writer ( ).add ( "Kept in " ).add ( game.file ).add ( ", with paths from its folder. A new scene, code folder or way to pack pictures is used when the project opens again, simulation and network settings from the next Play." ).get ( ) );
	float most = made.settings_room > 0.0f ? made.settings_room - made.look.space * 2.0f : SETTINGS_LABEL_WIDTH * 2.0f;

	gui::label ( ui, gui::floating_wrap ( ui, kept, most ).get ( ), gui::tone::TEXT_DIM );

}