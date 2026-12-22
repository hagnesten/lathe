#include "tests/templating_tests/templating_tests.h"
#include "tests/journal_tests/journal_tests.h"
#include "tests/shell_tests/shell_tests.h"
#include "tests/content_tests/content_tests.h"
#include "workshop/templating/templating.h"
#include "workshop/shell/shell.h"
#include "fonts/builtin/pixel/pixel.h"
#include "os/files/files/files.h"
#include "os/files/folders/folders.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

bool tests::templating_open_test ( void* given, const char* path, stock::text& why ) {

	*static_cast < stock::text* > ( given ) = stock::text ( path ? path : "" );

	return true;

}

void tests::templating_builtins_load_as_scenes ( check& report ) {

	const int32_t wanted [ TEMPLATING_BUILTIN ] = { 0, 2, 4 };

	for ( int32_t i = 0; i < TEMPLATING_BUILTIN; i++ ) {

		journal_bench bench;
		stock::text why;

		journal_bench_start ( bench );

		const char* text = workshop::templating_builtin_text ( i );
		uint32_t scene = world::scenes_load ( bench.game, bench.set, "template", text, stock::text ( text ).size ( ), why );
		int32_t count = 0;
		bool lit = false;

		for ( int32_t index = 0; scene != SCENE_NONE && index < bench.game.entities.slots.count ( ); index++ ) {

			world::entity one = world::entities_at ( bench.game.entities, static_cast < uint32_t > ( index ) );

			if ( !one.valid ( ) || world::scene_of ( bench.game, one ) != scene )
				continue;

			count++;
			lit = lit || world::world_has ( bench.game, one, bench.game.types.light_2d ) || world::world_has ( bench.game, one, world::types_find ( bench.game.types, "light_3d" ) );

		}

		report.expect ( scene != SCENE_NONE && count == wanted [ i ] && lit == ( i > 0 ), stock::text ( stock::writer ( ).add ( "the built-in template " ).number ( i ).add ( " loads as a scene with " ).number ( wanted [ i ] ).add ( " entities: " ).number ( count ).add ( " " ).add ( why ).get ( ) ).get ( ) );

	}

}

void tests::templating_makes_scenes_and_keeps_templates ( check& report ) {

	stock::text root;
	stock::text project_file;
	stock::text why;
	workshop::project opened;

	if ( !report.expect ( content_bench ( root, project_file ) && workshop::project_open ( project_file, opened, why ), why.get ( ) ) )
		return;

	journal_bench bench;
	workshop::action_registry registry;
	workshop::action_context at;
	stock::text asked;

	journal_bench_start ( bench );
	workshop::actions_builtin ( registry );
	at.doc = &bench.doc;

	report.expect ( !workshop::actions_command ( registry, at, "scene_new path=cave template=3D" ).fine, "without a project there is nowhere to put a new scene" );

	at.game = &opened;
	at.opener = templating_open_test;
	at.opener_given = &asked;

	workshop::action_result made = workshop::actions_command ( registry, at, "scene_new path=levels/cave template=3d" );
	stock::text cave = stock::path_join ( opened.folder, "levels/cave.scene" );
	stock::list < uint8_t > bytes;

	os::file_load ( cave, bytes );

	stock::text written ( reinterpret_cast < const char* > ( bytes.data ( ) ), bytes.count ( ) );

	report.expect ( made.fine && os::file_exists ( cave ) && asked == cave && made.value == cave && written == workshop::templating_builtin_text ( 2 ), made.message.get ( ) );
	report.expect ( made.message == "made cave.scene from 3D and opened it", "a path without a folder goes beside the project file, .scene is added, and any case of the template's name is found" );

	workshop::action_result again = workshop::actions_command ( registry, at, "scene_new path=levels/cave template=2D" );
	workshop::action_result unknown = workshop::actions_command ( registry, at, "scene_new path=other template=Nope" );

	report.expect ( !again.fine && again.message.find ( "already there" ) >= 0 && !unknown.fine && unknown.message.find ( "no template Nope" ) >= 0 && !os::file_exists ( stock::path_join ( opened.folder, "other.scene" ) ), "an existing file is never written over, and an unknown template is refused" );

	uint64_t rock = workshop::journal_create ( bench.doc );

	workshop::journal_set ( bench.doc, rock, "name.value", "\"Rock\"" );

	workshop::action_result saved = workshop::actions_command ( registry, at, "scene_template_save name=Arena" );
	stock::text arena = stock::path_join ( stock::path_join ( opened.folder, TEMPLATING_FOLDER ), "Arena.scene" );

	report.expect ( saved.fine && os::file_exists ( arena ) && saved.value == arena, saved.message.get ( ) );

	workshop::action_result listed = workshop::actions_command ( registry, at, "scene_templates" );

	report.expect ( listed.fine && listed.value == "Empty\tNothing in it\n2D\tA 2D camera and a dim global light\n3D\tA camera, a sun, a sky and a ground plane\nArena\ttemplates/Arena.scene\n", listed.value.get ( ) );

	report.expect ( !workshop::actions_command ( registry, at, "scene_template_save name=Arena" ).fine && workshop::actions_command ( registry, at, "scene_template_save name=Arena replace=true" ).fine, "a template is written over only with replace=true" );
	report.expect ( !workshop::actions_command ( registry, at, "scene_template_save name=2d" ).fine && !workshop::actions_command ( registry, at, "scene_template_save name=../out" ).fine, "a built-in's name or one that is not a plain file name is refused" );

	workshop::action_result from = workshop::actions_command ( registry, at, "scene_new path=arena_two template=arena" );
	stock::list < uint8_t > copied;

	os::file_load ( stock::path_join ( opened.folder, "arena_two.scene" ), copied );
	report.expect ( from.fine && stock::text ( reinterpret_cast < const char* > ( copied.data ( ) ), copied.count ( ) ).find ( "\"Rock\"" ) >= 0, "and a new scene can start from the project's own template" );
	os::folder_remove_tree ( root );

}

void tests::templating_new_scene_panel_picks_and_names ( check& report ) {

	stock::text root;
	stock::text project_file;
	stock::text why;
	workshop::project opened;

	if ( !report.expect ( content_bench ( root, project_file ) && workshop::project_open ( project_file, opened, why ), why.get ( ) ) )
		return;

	journal_bench bench;
	workshop::action_registry registry;
	workshop::action_context at;
	workshop::shell made;
	stock::list < uint8_t > bytes;
	fonts::face font;
	stock::text asked;

	journal_bench_start ( bench );
	workshop::actions_builtin ( registry );
	at.doc = &bench.doc;
	at.game = &opened;
	at.opener = templating_open_test;
	at.opener_given = &asked;
	fonts::pixel_font_open ( bytes, font );
	workshop::shell_start ( made, &bench.doc, registry, at, &font, true );
	shell_frame_point ( made, 0.0f, 0.0f, false );

	report.expect ( workshop::actions_find ( registry, "scene_new_pick" )->shortcut == "Ctrl+N" && workshop::shell_shortcut ( made, "Ctrl+N" ) && made.new_scene.asked, "Ctrl+N asks for a new scene" );

	shell_frame_point ( made, 0.0f, 0.0f, false );
	report.expect ( shell_node ( made, gui::node_kind::TEXT, "New scene" ) && shell_menu_item ( made, "Empty" ) && shell_menu_item ( made, "3D" ) && made.ui.editing == "New scene" && made.new_scene.chosen == 1, "a panel over the editor lists the templates, 2D picked in the 2D view, with a name ready to type over" );

	made.ui.keys.escape = true;
	shell_frame_point ( made, 0.0f, 0.0f, false );
	report.expect ( !made.new_scene.asked && asked.empty ( ), "Escape closes it without making anything" );

	workshop::shell_shortcut ( made, "Ctrl+N" );
	shell_frame_point ( made, 0.0f, 0.0f, false );
	shell_click ( made, gui::node_kind::MENU_ITEM, "3D" );

	const gui::node* field = shell_hinted ( made, "New scene" );

	if ( field ) {

		gui::node name = *field;

		shell_frame_at ( made, &name, false );
		shell_frame_at ( made, &name, true );
		shell_frame_at ( made, &name, false );

		for ( int32_t i = 0; i < 9; i++ ) {

			made.ui.keys.backspace = true;
			shell_frame_at ( made, &name, false );

		}

		made.ui.keys.typed = stock::text ( "Cave" );
		shell_frame_at ( made, &name, false );

	}

	report.expect ( made.new_scene.chosen == 2, "clicking a template picks it" );

	shell_click ( made, gui::node_kind::BUTTON, "Create scene" );
	shell_frame_point ( made, 0.0f, 0.0f, false );

	stock::text cave = stock::path_join ( opened.folder, "Cave.scene" );

	report.expect ( !made.new_scene.asked && os::file_exists ( cave ) && asked == cave && made.log.back ( ).starts ( "scene_new path=" ), made.log.back ( ).get ( ) );
	os::folder_remove_tree ( root );

}

void tests::templating_tests ( suite& into ) {

	into.add ( "templating_builtins_load_as_scenes", templating_builtins_load_as_scenes );
	into.add ( "templating_makes_scenes_and_keeps_templates", templating_makes_scenes_and_keeps_templates );
	into.add ( "templating_new_scene_panel_picks_and_names", templating_new_scene_panel_picks_and_names );

}