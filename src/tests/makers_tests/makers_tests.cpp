#include "tests/makers_tests/makers_tests.h"
#include "tests/assets_tests/assets_tests.h"
#include "tests/build_tests/build_tests.h"
#include "tests/journal_tests/journal_tests.h"
#include "tests/needs_tests/needs_tests.h"
#include "tests/shell_tests/shell_tests.h"
#include "fonts/builtin/pixel/pixel.h"
#include "os/files/files/files.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"
#include "workshop/makers/makers.h"
#include "workshop/project/project.h"
#include "workshop/views/content/content.h"

bool tests::makers_launch_told ( const stock::text& program, const stock::text& arguments, stock::text& why ) {

	why = stock::writer ( ).add ( program ).letter ( '|' ).add ( arguments ).take ( );

	return false;

}

bool tests::makers_launch_fine ( const stock::text&, const stock::text&, stock::text& ) {

	return true;

}

void tests::makers_open_files_in_their_program ( check& report ) {

	needs_bench bench;
	workshop::project opened;
	workshop::action_registry registry;
	workshop::action_context at;
	stock::text why;

	if ( !needs_make ( bench, report ) || !report.expect ( workshop::project_open ( bench.project_file, opened, why ), why.get ( ) ) )
		return;

	stock::text hero = stock::path_join ( bench.game, "art/hero.png" );
	stock::text painter = stock::path_join ( bench.root, "my painter.exe" );

	build_write ( bench.root, "my painter.exe", "not run by this test" );
	build_write ( bench.root, "outside.png", "not in the game" );
	build_write ( bench.game, "run.exe", "not run by this test" );
	workshop::actions_builtin ( registry );
	at.game = &opened;

	workshop::action_result said = workshop::actions_command ( registry, at, "content_edit file=art/hero.png" );

	report.expect ( said.fine && said.value == hero && said.message == "this would open hero.png in the system's program for it", said.message.get ( ) );
	at.launch = makers_launch_told;
	said = workshop::actions_command ( registry, at, "content_edit file=art/hero.png" );
	report.expect ( !said.fine && said.message == stock::writer ( ).add ( hero ).letter ( '|' ).take ( ), said.message.get ( ) );
	said = workshop::actions_command ( registry, at, workshop::action_line ( "program_set" ).text ( "kind", "pictures" ).text ( "path", painter ).take ( ).get ( ) );
	report.expect ( said.fine && said.message == "pictures open in my painter", said.message.get ( ) );
	said = workshop::actions_command ( registry, at, "content_edit file=art/hero.png" );
	report.expect ( said.message == stock::writer ( ).add ( painter ).add ( "|\"" ).add ( hero ).letter ( '"' ).take ( ), said.message.get ( ) );
	at.launch = makers_launch_fine;
	said = workshop::actions_command ( registry, at, "content_edit file=art/hero.png" );
	report.expect ( said.fine && said.message == "opened hero.png in my painter", said.message.get ( ) );
	report.expect ( !workshop::actions_command ( registry, at, "content_edit file=run.exe" ).fine, "a program in the game's folder is never run" );
	report.expect ( !workshop::actions_command ( registry, at, "content_edit file=../outside.png" ).fine && !workshop::actions_command ( registry, at, "content_edit file=art/nothing.png" ).fine, "and only files of the game open" );
	report.expect ( !workshop::actions_command ( registry, at, "program_set kind=songs" ).fine && !workshop::actions_command ( registry, at, "program_set kind=sounds path=C:/nowhere/none.exe" ).fine, "a program that is not there is refused" );
	os::file_remove ( painter );
	said = workshop::actions_command ( registry, at, "content_edit file=art/hero.png" );
	report.expect ( !said.fine && said.message.ends ( "pick the program for pictures again in the settings" ), said.message.get ( ) );
	report.expect ( workshop::actions_command ( registry, at, "program_set kind=pictures" ).fine && workshop::actions_command ( registry, at, "content_edit file=art/hero.png" ).message.ends ( "in the system's program for it" ), "and the system's own choice comes back" );

}

void tests::makers_are_kept_and_shown ( check& report ) {

	needs_bench bench;
	journal_bench scene;
	workshop::project opened;
	workshop::action_registry registry;
	workshop::action_context at;
	workshop::action_context later;
	workshop::shell made;
	int32_t noted = 0;
	stock::list < uint8_t > bytes;
	stock::writer said;
	stock::text why;
	fonts::face font;

	if ( !needs_make ( bench, report ) || !report.expect ( workshop::project_open ( bench.project_file, opened, why ), why.get ( ) ) )
		return;

	const char* broken = "lathe programs 1\npictures\nsongs \"x\"\nmodels 5\n";
	stock::text painter = stock::path_join ( bench.root, "painter.exe" );

	build_write ( bench.root, "painter.exe", "not run by this test" );
	journal_bench_start ( scene );
	workshop::actions_builtin ( registry );
	at.doc = &scene.doc;
	at.game = &opened;
	at.launch = makers_launch_fine;
	at.makers_kept = stock::path_join ( bench.root, "settings/programs.lines" );
	later.makers_kept = at.makers_kept;
	fonts::pixel_font_open ( bytes, font );
	workshop::shell_start ( made, &scene.doc, registry, at, &font, true );
	workshop::shell_act ( made, workshop::action_line ( "program_set" ).text ( "kind", "pictures" ).text ( "path", painter ) );
	report.expect ( workshop::makers_load ( later ) == 1 && later.makers.count ( ) == MAKERS_KINDS && later.makers [ 1 ] == painter, "the next start knows the program" );
	os::file_replace ( later.makers_kept, broken, stock::length ( broken ) );
	report.expect ( workshop::makers_load ( later ) == 0 && later.makers [ 1 ].empty ( ), "a damaged file is passed over" );
	shell_frame_point ( made, 0.0f, 0.0f, false );
	assets_settle ( made );
	workshop::views_content_pick ( made, stock::path_join ( bench.game, "art/hero.png" ), workshop::listing_kind::PICTURE );
	shell_frame_point ( made, 0.0f, 0.0f, false );
	assets_settle ( made );
	shell_frame_point ( made, 0.0f, 0.0f, false );
	report.expect ( shell_node ( made, gui::node_kind::TEXT, "In painter" ) != nullptr, "the inspector says where a picture is edited" );
	shell_click ( made, gui::node_kind::BUTTON, "Edit" );
	report.expect ( made.log.back ( ).starts ( "content_edit file=\"art/hero.png\"" ), made.log.back ( ).get ( ) );
	noted = shell_audit_notes ( made, 1920.0f, 1080.0f, said ) + shell_audit_notes ( made, 1100.0f, 700.0f, said );
	report.same ( noted, 0, said.get ( ) );
	workshop::shell_act ( made, "settings_show" );
	shell_frame_at ( made, nullptr, false );
	shell_frame_at ( made, nullptr, false );
	report.expect ( shell_node ( made, gui::node_kind::TEXT, "Edit models in" ) && shell_field ( made, painter.get ( ) ) && shell_hinted ( made, "The system's program for it" ), "the Editor page has a program for each kind" );

	gui::node theme;
	gui::node models;

	if ( !shell_take ( report, shell_node ( made, gui::node_kind::TEXT, "Theme" ), "the theme setting", theme ) || !shell_take ( report, shell_node ( made, gui::node_kind::TEXT, "Edit models in" ), "the program for models", models ) )
		return;

	shell_scroll_to ( made, theme.x, models.y, theme.y );
	shell_click ( made, gui::node_kind::BUTTON, "Browse..." );
	report.expect ( made.settings_browse == MAKERS_BROWSE "models", "each with a Browse button" );
	noted = shell_audit_notes ( made, 1920.0f, 1080.0f, said ) + shell_audit_notes ( made, 1100.0f, 700.0f, said );
	report.same ( noted, 0, said.get ( ) );

}

void tests::makers_tests ( suite& into ) {

	into.add ( "makers_open_files_in_their_program", makers_open_files_in_their_program );
	into.add ( "makers_are_kept_and_shown", makers_are_kept_and_shown );

}