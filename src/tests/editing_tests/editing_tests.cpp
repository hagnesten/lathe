#include "tests/editing_tests/editing_tests.h"
#include "tests/build_tests/build_tests.h"
#include "tests/driver_tests/driver_tests.h"
#include "workshop/shell/shell.h"
#include "workshop/views/content/content.h"
#include "tests/shell_tools/shell_tools.h"
#include "workshop/starter/starter.h"
#include "workshop/keying/keying.h"
#include "workshop/views/code/code.h"
#include "world/scenes/scenes.h"
#include "fonts/builtin/pixel/pixel.h"
#include "os/files/folders/folders.h"
#include "os/time/clock/clock.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

double tests::editing_x ( const play::play_state& play, uint64_t id ) {

	if ( !play.in )
		return -1.0;

	world::entity one = world::scenes_find ( *play.in, id );
	double x = -1.0;

	if ( one.valid ( ) && world::world_has ( *play.in, one, play.in->types.position ) )
		stock::bytes_copy ( &x, world::world_read ( *play.in, one, play.in->types.position ), 8 );

	return x;

}

void tests::editing_swaps_new_code_while_playing ( check& report ) {

	code::toolset tools;
	stock::text sdk;
	stock::text root;

	if ( !driver_prepare ( "editing_swaps_new_code_while_playing", tools, sdk, root ) )
		return;

	stock::text module = stock::path_join ( root, "module" );
	stock::text scene = stock::path_join ( root, "level.scene" );
	stock::text objects = stock::path_join ( stock::path_parent ( stock::path_parent ( sdk ) ), "build/modules/editing-test" );

	os::folder_create ( module );
	build_write ( module, "game.h", driver_header ( ) );
	build_write ( module, "game.cpp", driver_code ( false ) );
	build_write ( root, "level.scene", "lathe scene 1\n@9 entity\n@9 position.value 0.0 0.0 0.0\n@9 game::mover.speed 4\n" );

	{

		program::doing_state state;
		stock::writer out;
		stock::list < uint8_t > bytes;
		fonts::face font;
		workshop::shell* made = stock::create < workshop::shell > ( stock::memory_tag::TESTS );
		code::live_watch watch;

		if ( !report.expect ( program::doing_open ( state, scene.get ( ), module.get ( ), "editor", out, "editing-test" ), out.get ( ) ) ) {

			stock::destroy ( made );
			program::doing_close ( state );
			os::folder_remove_tree ( root );

			return;

		}

		fonts::pixel_font_open ( bytes, font );
		workshop::shell_start ( *made, state.at.doc, state.registry, state.at, &font, true );
		code::live_entries ( *state.live, LIVE_NONE, nullptr, made->modules );
		made->authoring_host = &state.live->host;
		made->authoring_plan = &state.plan;
		workshop::shell_act ( *made, "play_start" );
		workshop::shell_play_ticks ( *made, 30 );

		double before = editing_x ( made->play, 9 );

		report.expect ( made->play.playing && before > 1.999 && before < 2.001, "the scene plays with its module's code" );
		report.expect ( program::editing_watch ( state, watch ), "the editor watches the module's folder" );
		build_write ( module, "game.cpp", driver_code ( true ) );

		for ( int32_t i = 0; i < 300 && !made->status.starts ( "built in" ) && !made->status.starts ( "the change did not build" ); i++ ) {

			program::editing_swap ( state, *made, watch );

			if ( !made->status.starts ( "built in" ) )
				os::clock_rest ( 50000000ll );

		}

		report.expect ( made->status.starts ( "built in" ) && made->status.find ( "the game plays on" ) >= 0, made->status.get ( ) );
		report.expect ( made->play.playing && made->play.ticks == 30 && editing_x ( made->play, 9 ) == before, "the game is still at tick 30 with the entity where it was" );

		workshop::shell_play_ticks ( *made, 30 );

		double after = editing_x ( made->play, 9 );

		report.expect ( after > 5.999 && after < 6.001, "and the next ticks run the changed rule, twice as fast" );
		report.expect ( made->errors.problems.errors == 0, "a build that worked leaves no errors in the Code tab" );

		build_write ( module, "game.cpp", "#include \"game.h\"\nnamespace game {\nvoid broken ( ) { return 1; }\n}\n" );

		for ( int32_t i = 0; i < 300 && !made->status.starts ( "the change did not build" ); i++ ) {

			program::editing_swap ( state, *made, watch );

			if ( !made->status.starts ( "the change did not build" ) )
				os::clock_rest ( 50000000ll );

		}

		bool listed = made->errors.problems.errors > 0 && made->errors.picked == 0 && made->errors.problems.items [ 0 ].file.find ( "game.cpp" ) >= 0 && made->errors.problems.items [ 0 ].line == 3;

		report.expect ( made->status.starts ( "the change did not build" ) && listed && made->play.playing && editing_x ( made->play, 9 ) == after, listed ? made->status.get ( ) : "a change that does not build lists its problems in the Code tab, with the game still playing the old code" );
		code::watch_stop ( watch );
		workshop::shell_play ( *made, false );
		stock::destroy ( made );
		program::doing_close ( state );

	}

	if ( os::file_is_folder ( objects ) )
		os::folder_remove_tree ( objects );

	os::folder_remove_tree ( root );

}

void tests::editing_opens_a_project_from_the_start_page ( check& report ) {

	code::toolset tools;
	stock::text sdk;
	stock::text root;
	stock::text path;
	stock::text why;

	if ( !driver_prepare ( "editing_opens_a_project_from_the_start_page", tools, sdk, root ) )
		return;

	stock::text objects = stock::path_join ( stock::path_parent ( stock::path_parent ( sdk ) ), "build/modules/StartPageTest" );

	if ( !report.expect ( workshop::starter_make ( root, stock::text ( "StartPageTest" ), path, why ), why.get ( ) ) ) {

		os::folder_remove_tree ( root );

		return;

	}

	{

		program::doing_state state;
		stock::list < uint8_t > bytes;
		fonts::face font;
		workshop::shell* made = stock::create < workshop::shell > ( stock::memory_tag::TESTS );

		fonts::pixel_font_open ( bytes, font );
		workshop::shell_start ( *made, nullptr, state.registry, state.at, &font, true );
		made->hub = true;
		made->hub_choice = stock::text ( "nowhere/none.project" );
		report.expect ( !program::editing_open_choice ( state, *made ) && made->hub && made->status.starts ( "cannot read the project" ), "a project that cannot be read leaves the start page up and says why" );

		made->hub_choice = path;

		bool opened = program::editing_open_choice ( state, *made );

	report.expect ( opened && !made->hub && made->doc && made->status == "opened StartPageTest", made->status.get ( ) );
	report.expect ( made->at->game && made->at->game->name == "StartPageTest", "its settings are the ones in use" );
	report.expect ( made->modules.count ( ) == 1 && made->play.controlled, "with its game code and controls" );

		if ( opened ) {

			workshop::shell_act ( *made, "play_start" );
			report.expect ( made->play.playing && world::scenes_find ( *made->play.in, 3 ).valid ( ), "and its game plays at once" );
			workshop::shell_play ( *made, false );

			stock::text rules = stock::path_join ( stock::path_parent ( stock::path_parent ( path ) ), "module/rules/rules.cpp" );
			workshop::text_document doc;
			stock::text problem;

			report.expect ( !made->code.check_clang.empty ( ) && workshop::writing_load ( doc, rules, problem ), "the opened project can be checked as it is typed" );
			made->code.docs.push ( doc );
			made->code.active = 0;
			made->code.docs [ 0 ].caret = workshop::text_spot { 0, 0 };
			made->code.docs [ 0 ].anchor = made->code.docs [ 0 ].caret;
			workshop::writing_insert ( made->code.docs [ 0 ], stock::text ( "int broken ( ) { return nothing_here; }\n" ), false );
			workshop::views_code_check ( *made );
			made->code.changed_at = 0;

			int64_t until = os::clock_now ( ) + 30000000000ll;

			while ( made->code.check_version < 0 && os::clock_now ( ) < until )
				workshop::views_code_check ( *made );

			while ( made->code.check.running && os::clock_now ( ) < until ) {

				workshop::views_code_check ( *made );
				os::clock_rest ( 2000000 );

			}

			bool marked = false;

			for ( const code::problem& one : made->errors.problems.items )
				marked = marked || ( one.level == code::problem_level::ERROR && one.line == 1 && one.message.find ( "nothing_here" ) >= 0 && stock::path_normalize ( one.file ) == stock::path_normalize ( rules ) );

			report.expect ( marked && made->errors.problems.errors >= 1, "an error typed but not saved shows up after a pause, without a build" );

			workshop::writing_undo ( made->code.docs [ 0 ] );
			workshop::views_code_check ( *made );
			report.expect ( made->errors.problems.errors == 0, "and goes when the change is undone" );

		}

		stock::destroy ( made );
		program::doing_close ( state );

	}

	if ( os::file_is_folder ( objects ) )
		os::folder_remove_tree ( objects );

	os::folder_remove_tree ( root );

}

void tests::editing_start_page_keeps_workspace_and_shortcuts ( check& report ) {

	code::toolset tools;
	stock::text sdk;
	stock::text root;
	stock::text path;
	stock::text why;

	if ( !driver_prepare ( "editing_start_page_keeps_workspace_and_shortcuts", tools, sdk, root ) )
		return;

	stock::text objects = stock::path_join ( stock::path_parent ( stock::path_parent ( sdk ) ), "build/modules/KeptPageTest" );

	build_write ( root, "shortcuts.lines", "lathe shortcuts 1\nshortcut edit_undo \"Ctrl+Shift+U\"\n" );

	if ( !report.expect ( workshop::starter_make ( root, stock::text ( "KeptPageTest" ), path, why ), why.get ( ) ) ) {

		os::folder_remove_tree ( root );

		return;

	}

	{

		program::doing_state state;
		stock::list < uint8_t > bytes;
		stock::writer out;
		fonts::face font;
		workshop::shell* made = stock::create < workshop::shell > ( stock::memory_tag::TESTS );

		fonts::pixel_font_open ( bytes, font );
		state.at.shortcuts = stock::path_join ( root, "shortcuts.lines" );
		workshop::shell_start ( *made, nullptr, state.registry, state.at, &font, true );
		program::editing_start_page ( *made );
		report.expect ( program::editing_arrange ( state, *made, "Code", false, out ) && made->layout.name == "Code", "the start page is arranged in the Code workspace" );
		workshop::keying_load ( state.registry, state.at.shortcuts );
		made->hub_choice = path;

		bool opened = program::editing_open_choice ( state, *made );
		const workshop::action_definition* undo = workshop::actions_find ( state.registry, "edit_undo" );

		report.expect ( opened, made->status.get ( ) );
		report.expect ( opened && made->layout.name == "Code", "a project opened from the start page keeps the workspace the window started with" );
		report.expect ( opened && undo && undo->shortcut == "Ctrl+Shift+U", "and the shortcuts kept in the settings apply to it" );
		stock::destroy ( made );
		program::doing_close ( state );

	}

	if ( os::file_is_folder ( objects ) )
		os::folder_remove_tree ( objects );

	os::folder_remove_tree ( root );

}

void tests::editing_opens_another_scene ( check& report ) {

	stock::text root;

	if ( os::folder_temp_make ( "lathe-scenes", root ) != os::file_error::NONE ) {

		report.expect ( false, "a temporary folder is made" );

		return;

	}

	stock::text first = stock::path_join ( root, "first.scene" );
	stock::text second = stock::path_join ( root, "second.scene" );

	build_write ( root, "first.scene", "lathe scene 1\n@5 entity\n@5 position.value 1.0 0.0 0.0\n" );
	build_write ( root, "second.scene", "lathe scene 1\n@7 entity\n@7 position.value 2.0 0.0 0.0\n@8 entity\n" );
	build_write ( root, "notes.txt", "not a scene" );

	{

		program::doing_state state;
		stock::writer out;
		stock::list < uint8_t > bytes;
		fonts::face font;
		workshop::shell* made = stock::create < workshop::shell > ( stock::memory_tag::TESTS );

		state.at.opener = program::doing_opener;
		state.at.opener_given = &state;

		if ( !report.expect ( program::doing_open ( state, first.get ( ), nullptr, "editor", out, "scenes-test" ), out.get ( ) ) ) {

			stock::destroy ( made );
			program::doing_close ( state );
			os::folder_remove_tree ( root );

			return;

		}

		fonts::pixel_font_open ( bytes, font );
		workshop::shell_start ( *made, state.at.doc, state.registry, state.at, &font, true );
		made->selected = 5;
		workshop::shell_act ( *made, "field_set id=@5 field=position.value values=\"3 0 0\"" );
		workshop::shell_act ( *made, stock::text ( stock::writer ( ).add ( "scene_open path=" ).add ( workshop::actions_quoted ( second ) ).get ( ) ).get ( ) );

		stock::list < uint8_t > saved;

		os::file_load ( first, saved );

		stock::text written ( reinterpret_cast < const char* > ( saved.data ( ) ), saved.count ( ) );

		report.expect ( made->status == "opened second.scene" && state.doc.steps.empty ( ) && stock::path_name ( state.doc.name ) == "second.scene", made->status.get ( ) );
		report.expect ( written.find ( "@5 position.value 3.0 0.0 0.0" ) >= 0, "the scene that was open is saved first, with its last change" );
		report.expect ( world::scenes_find ( *state.game, 7 ).valid ( ) && world::scenes_find ( *state.game, 8 ).valid ( ) && !world::scenes_find ( *state.game, 5 ).valid ( ), "the world holds the new scene's entities and none of the old one's" );

		workshop::shell_frame ( *made, 1280.0f, 720.0f, gui::pointer_state ( ) );
		report.expect ( made->selected == 0 && made->scene_seen == state.doc.name, "the editor drops the selection and frames the new scene" );

		workshop::action_result again = workshop::actions_command ( state.registry, state.at, stock::text ( stock::writer ( ).add ( "scene_open path=" ).add ( workshop::actions_quoted ( second ) ).get ( ) ).get ( ) );
		workshop::action_result missing = workshop::actions_command ( state.registry, state.at, stock::text ( stock::writer ( ).add ( "scene_open path=" ).add ( workshop::actions_quoted ( stock::path_join ( root, "gone.scene" ) ) ).get ( ) ).get ( ) );
		workshop::action_result text = workshop::actions_command ( state.registry, state.at, stock::text ( stock::writer ( ).add ( "scene_open path=" ).add ( workshop::actions_quoted ( stock::path_join ( root, "notes.txt" ) ) ).get ( ) ).get ( ) );

		report.expect ( !again.fine && again.message.find ( "already open" ) >= 0 && !missing.fine && missing.message.starts ( "cannot read" ) && !text.fine, "the open scene, a missing file and a file that is not a scene are refused" );

		workshop::action_context nowhere = state.at;

		nowhere.opener = nullptr;
		report.expect ( !workshop::actions_command ( state.registry, nowhere, stock::text ( stock::writer ( ).add ( "scene_open path=" ).add ( workshop::actions_quoted ( first ) ).get ( ) ).get ( ) ).fine, "and without the editor or MCP there is nothing to open it in" );

		workshop::action_result back = workshop::actions_command ( state.registry, state.at, stock::text ( stock::writer ( ).add ( "scene_open path=" ).add ( workshop::actions_quoted ( first ) ).get ( ) ).get ( ) );

		report.expect ( back.fine && world::scenes_find ( *state.game, 5 ).valid ( ) && !world::scenes_find ( *state.game, 7 ).valid ( ), "and the first opens again as it was saved" );
		stock::destroy ( made );
		program::doing_close ( state );

	}

	os::folder_remove_tree ( root );

}

void tests::editing_leaves_nothing_of_the_last_project ( check& report ) {

	code::toolset tools;
	stock::text sdk;
	stock::text root;
	stock::text first;
	stock::text second;
	stock::text why;

	if ( !driver_prepare ( "editing_leaves_nothing_of_the_last_project", tools, sdk, root ) )
		return;

	stock::text objects = stock::path_join ( stock::path_parent ( stock::path_parent ( sdk ) ), "build/modules" );

	if ( !report.expect ( workshop::starter_make ( root, stock::text ( "FirstLeftTest" ), first, why ) && workshop::starter_make ( root, stock::text ( "SecondLeftTest" ), second, why ), why.get ( ) ) ) {

		os::folder_remove_tree ( root );

		return;

	}

	build_write ( root, "SecondLeftTest/project/SecondLeftTest.project", "lathe project 1\nname \"SecondLeftTest\"\nscene \"SecondLeftTest.scene\"\nmodule \"../module\"\nwindow 1280 720" );

	{

		program::doing_state state;
		stock::list < uint8_t > bytes;
		fonts::face font;
		workshop::shell* made = stock::create < workshop::shell > ( stock::memory_tag::TESTS );

		fonts::pixel_font_open ( bytes, font );
		workshop::shell_start ( *made, nullptr, state.registry, state.at, &font, true );
		made->hub_choice = first;

		bool opened = program::editing_open_choice ( state, *made );

		if ( report.expect ( opened && made->play.controlled, made->status.get ( ) ) ) {

			workshop::shell_frame ( *made, 1280.0f, 720.0f, gui::pointer_state ( ) );
			workshop::shell_act ( *made, "play_network clients=1" );
			report.expect ( made->network.running, made->status.get ( ) );

			workshop::text_document doc;

			doc.path = stock::path_join ( root, "notes.txt" );
			made->code.docs.push ( doc );
			made->code.active = 0;
			made->code.find = stock::text ( "speed" );
			made->selected = 5;
			made->chosen.push ( 5 );
			made->hierarchy.folded.push ( 5 );
			made->table_type = stock::text ( "position" );
			made->state_typed = stock::text ( "before the boss" );
			made->hierarchy.search = stock::text ( "tower" );
			made->errors.search = stock::text ( "undeclared" );
			made->finder.typed = stock::text ( "tree" );
			made->new_scene.name = stock::text ( "cave" );
			made->content.search = stock::text ( "tree" );
			made->content.everything_root = root;
			made->content.everything.push ( workshop::listing_entry ( ) );
			made->content.labels.push ( workshop::file_labels ( ) );
			made->content.saved.push ( workshop::saved_search ( ) );
			made->output_build.push ( stock::text ( "the first build" ) );
			made->animation.clip = 5;
			made->animation.recording = true;
			made->machine.path = stock::text ( "hero.machine" );
			made->turning.path = stock::text ( "hero.turned" );
			made->presets.typed = stock::text ( "stone" );
			made->shelving.compared = stock::text ( "before the boss" );
			made->bookmarks.read = true;
			made->bookmarks.marks [ 1 ].used = true;
			made->hiding.hidden.push ( 5 );
			made->scene.brush.tool = BRUSHES_PAINT;
			made->scene.weights.held = true;
			made->scene.weights.bone = 5;
			made->carrying.path = doc.path;
			made->hub_choice = second;

			opened = program::editing_open_choice ( state, *made );
			report.expect ( opened && made->at->game && made->at->game->name == "SecondLeftTest" && made->doc, made->status.get ( ) );
			report.expect ( !made->network.running && !made->play.controlled, "the networked game ended with its project, and so did its controls" );
			report.expect ( made->code.docs.empty ( ) && made->code.active < 0 && made->code.find.empty ( ) && made->errors.search.empty ( ) && made->output_build.find ( stock::text ( "the first build" ) ) < 0, "no code, search or build output of the first project is left" );
	report.expect ( made->selected == 0 && made->chosen.empty ( ), "nor a selection" );
	report.expect ( made->hierarchy.folded.empty ( ) && made->hierarchy.search.empty ( ) && made->finder.typed.empty ( ), "nor a search or folded rows" );
	report.expect ( made->table_type.empty ( ) && made->carrying.path.empty ( ), "nor the table's component or a file being dragged" );
			report.expect ( made->content.search.empty ( ) && made->content.everything_root.empty ( ) && made->content.everything.empty ( ) && made->content.labels.empty ( ) && made->content.saved.empty ( ), "nor its files, labels and saved searches" );
			report.expect ( made->animation.clip == 0 && !made->animation.recording && made->machine.path.empty ( ) && made->turning.path.empty ( ), "nor the clip, machine and turned sheet that were being edited" );
			report.expect ( made->state_typed.empty ( ) && made->presets.typed.empty ( ) && made->new_scene.name.empty ( ) && made->shelving.compared.empty ( ), "nor a name typed for a state, a preset or a scene" );
			report.expect ( !made->bookmarks.marks [ 1 ].used && made->hiding.hidden.empty ( ) && made->scene.brush.tool == BRUSHES_NONE && !made->scene.weights.held && made->scene.weights.bone == 0, "nor bookmarks, hidden entities or a brush in the scene views" );

		}

		stock::destroy ( made );
		program::doing_close ( state );

	}

	const char* names [ 2 ] = { "FirstLeftTest", "SecondLeftTest" };

	for ( const char* name : names )
		if ( os::file_is_folder ( stock::path_join ( objects, name ) ) )
			os::folder_remove_tree ( stock::path_join ( objects, name ) );

	os::folder_remove_tree ( root );

}

void tests::editing_asks_about_a_changed_scene_before_another_project ( check& report ) {

	code::toolset tools;
	stock::text sdk;
	stock::text root;
	stock::text first;
	stock::text second;
	stock::text why;
	stock::list < uint8_t > before;
	stock::list < uint8_t > saved;

	if ( !driver_prepare ( "editing_asks_about_a_changed_scene_before_another_project", tools, sdk, root ) )
		return;

	if ( !report.expect ( workshop::starter_make ( root, stock::text ( "FirstAskedTest" ), first, why ) && workshop::starter_make ( root, stock::text ( "SecondAskedTest" ), second, why ), why.get ( ) ) ) {

		os::folder_remove_tree ( root );

		return;

	}

	stock::text scene = stock::writer ( ).add ( stock::path_parent ( first ) ).add ( "/FirstAskedTest.scene" ).take ( );

	second = stock::path_normalize ( second );

	{

		program::doing_state state;
		stock::list < uint8_t > bytes;
		fonts::face font;
		workshop::shell* made = stock::create < workshop::shell > ( stock::memory_tag::TESTS );

		fonts::pixel_font_open ( bytes, font );
		workshop::shell_start ( *made, nullptr, state.registry, state.at, &font, true );
		made->hub_choice = first;

		bool opened = program::editing_open_choice ( state, *made );

		if ( report.expect ( opened, made->status.get ( ) ) ) {

			workshop::shell_frame ( *made, 1280.0f, 720.0f, gui::pointer_state ( ) );
			workshop::shell_act ( *made, "entity_create" );
			report.expect ( workshop::journal_dirty ( state.doc ), "the scene of the first project is changed and not saved" );
			made->content.search = stock::text ( "tree" );
			os::file_load ( scene, before );
			os::file_remove ( scene );
			os::folder_create ( scene );
			workshop::shell_act ( *made, workshop::views_content_open_line ( second ).get ( ) );
			report.expect ( made->hub_choice == second && !program::editing_open_choice ( state, *made ) && made->leaving.what == SHELL_LEAVE_PROJECT && !made->leaving.problem.empty ( ), "a changed scene that cannot be written is asked about, with the reason" );
			workshop::shell_frame ( *made, 1280.0f, 720.0f, gui::pointer_state ( ) );
			report.expect ( shell_node ( *made, gui::node_kind::TEXT, "FirstAskedTest.scene" ) && made->at->game && made->at->game->name == "FirstAskedTest", "naming the scene, with its project still open" );
			workshop::shell_leave_answer ( *made, false, false );
			report.expect ( made->hub_choice.empty ( ) && workshop::journal_dirty ( state.doc ) && made->content.search == "tree", "Cancel keeps the project, the change and the views" );
			workshop::shell_act ( *made, workshop::views_content_open_line ( second ).get ( ) );
			program::editing_open_choice ( state, *made );
			workshop::shell_leave_answer ( *made, true, true );
			report.expect ( !program::editing_open_choice ( state, *made ) && made->leaving.what == SHELL_LEAVE_PROJECT && workshop::journal_dirty ( state.doc ), "Save asks again while the file still cannot be written" );
			os::folder_remove_tree ( scene );
			workshop::shell_leave_answer ( *made, true, true );
			opened = program::editing_open_choice ( state, *made );
			report.expect ( opened && made->at->game && made->at->game->name == "SecondAskedTest", made->status.get ( ) );
			os::file_load ( scene, saved );
			report.expect ( saved.count ( ) > before.count ( ), "and once it can be, Save writes the change before the other project opens" );
			workshop::shell_act ( *made, "entity_create" );
			state.file = stock::text ( );
			made->hub_choice = first;
			report.expect ( !program::editing_open_choice ( state, *made ) && made->leaving.what == SHELL_LEAVE_PROJECT, "a changed scene with no file is asked about too" );
			workshop::shell_leave_answer ( *made, true, true );
			report.expect ( program::editing_open_choice ( state, *made ) && made->at->game && made->at->game->name == "FirstAskedTest" && os::file_exists ( stock::path_join ( stock::path_parent ( second ), "untitled.scene" ) ), "and Save gives it a file in its game's folder" );
			workshop::shell_act ( *made, "entity_create" );
			state.file = stock::text ( );
			made->hub_choice = second;
			program::editing_open_choice ( state, *made );
			workshop::shell_leave_answer ( *made, false, true );
			report.expect ( program::editing_open_choice ( state, *made ) && made->at->game && made->at->game->name == "SecondAskedTest" && !os::file_exists ( stock::path_join ( stock::path_parent ( first ), "untitled.scene" ) ), "while Don't save leaves it out" );

		}

		stock::destroy ( made );
		program::doing_close ( state );

	}

	stock::text objects = stock::path_join ( stock::path_parent ( stock::path_parent ( sdk ) ), "build/modules" );
	const char* names [ 2 ] = { "FirstAskedTest", "SecondAskedTest" };

	for ( const char* name : names )
		if ( os::file_is_folder ( stock::path_join ( objects, name ) ) )
			os::folder_remove_tree ( stock::path_join ( objects, name ) );

	os::folder_remove_tree ( root );

}

void tests::editing_tests ( suite& into ) {

	into.add ( "editing_swaps_new_code_while_playing", editing_swaps_new_code_while_playing );
	into.add ( "editing_opens_a_project_from_the_start_page", editing_opens_a_project_from_the_start_page );
	into.add ( "editing_start_page_keeps_workspace_and_shortcuts", editing_start_page_keeps_workspace_and_shortcuts );
	into.add ( "editing_opens_another_scene", editing_opens_another_scene );
	into.add ( "editing_leaves_nothing_of_the_last_project", editing_leaves_nothing_of_the_last_project );
	into.add ( "editing_asks_about_a_changed_scene_before_another_project", editing_asks_about_a_changed_scene_before_another_project );

}