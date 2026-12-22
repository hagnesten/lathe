#include "tests/remarks_tests/remarks_tests.h"
#include "tests/assets_tests/assets_tests.h"
#include "tests/journal_tests/journal_tests.h"
#include "tests/needs_tests/needs_tests.h"
#include "tests/shell_tests/shell_tests.h"
#include "content/database/database.h"
#include "content/sidecars/sidecars.h"
#include "fonts/builtin/pixel/pixel.h"
#include "os/files/files/files.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"
#include "workshop/actions/actions.h"
#include "workshop/labeling/labeling.h"
#include "workshop/project/project.h"
#include "workshop/remarks/remarks.h"
#include "workshop/shell/shell.h"
#include "workshop/views/content/content.h"

void tests::remarks_stay_in_the_asset_file ( check& report ) {

	content::sidecar made;
	content::sidecar back;
	content::asset_setting asked;
	stock::writer many;
	stock::text why;

	made.id = content::asset_id { 1, 2 };
	made.kind = content::asset_kind::SOUND;
	content::sidecars_put ( made.notes, "author", "Kim \"K\" Lee" );
	content::sidecars_put ( made.notes, "license", "CC0" );
	content::sidecars_put ( made.notes, "license", "" );

	stock::text written = content::sidecars_text ( made );

	report.expect ( written.ends ( "kind sound\nnote \"author\" \"Kim \\\"K\\\" Lee\"\n" ), written.get ( ) );
	report.expect ( content::sidecars_parse ( written.get ( ), written.size ( ), back, why ) && back.notes.count ( ) == 1 && back.notes [ 0 ].name == "author" && back.notes [ 0 ].value == "Kim \"K\" Lee", "a note reads back" );
	many.add ( "lathe asset 1\nid \"00000000000000010000000000000002\"\nnote \"two words\" \"x\"\nnote alone\n" );

	for ( int32_t i = 0; i < SIDECARS_NOTES_MOST + 8; i++ )
		many.add ( "note \"n" ).number ( i ).add ( "\" \"v\"\n" );

	bool read = content::sidecars_parse ( many.get ( ), many.size ( ), back, why );

	report.expect ( read && back.notes.count ( ) == SIDECARS_NOTES_MOST && back.notes [ 0 ].name == "n0", "notes that do not fit are left out, and so are those past the most" );
	report.expect ( workshop::remarks_split ( stock::text ( "source =  a=b c" ), asked ) && asked.name == "source" && asked.value == "a=b c", "a note is typed as name = what to keep" );
	report.expect ( !workshop::remarks_split ( stock::text ( "= x" ), asked ) && !workshop::remarks_split ( stock::text ( "a b = x" ), asked ) && !workshop::remarks_split ( stock::text ( "a =" ), asked ) && !workshop::remarks_split ( stock::text ( "a" ), asked ), "and not without a name, with a space in it or with nothing to keep" );

}

void tests::remarks_change_with_undo ( check& report ) {

	needs_bench bench;
	journal_bench scene;
	workshop::project opened;
	workshop::action_registry registry;
	workshop::action_context at;
	content::asset_database base;
	content::asset_scan scan;
	stock::text why;

	if ( !needs_make ( bench, report ) || !report.expect ( workshop::project_open ( bench.project_file, opened, why ), why.get ( ) ) )
		return;

	content::database_scan ( base, bench.game, scan, why );
	journal_bench_start ( scene );
	workshop::actions_builtin ( registry );
	at.doc = &scene.doc;
	at.game = &opened;

	workshop::action_result done = workshop::actions_command ( registry, at, "content_note files=\"art/hero.png|sounds/coin.wav\" name=author value=\"Kim Lee\"" );

	report.expect ( done.fine && done.message == "noted author for 2 files", done.message.get ( ) );
	done = workshop::actions_command ( registry, at, "content_notes files=\"art/hero.png|sounds/coin.wav\"" );
	report.expect ( done.fine && done.message == "2 notes" && done.value == "art/hero.png\tauthor\tKim Lee\nsounds/coin.wav\tauthor\tKim Lee\n", done.value.get ( ) );
	content::database_scan ( base, bench.game, scan, why );

	const content::asset_record* hero = content::database_at ( base, stock::path_join ( bench.game, "art/hero.png" ) );

	report.expect ( hero && hero->notes.count ( ) == 1 && hero->notes [ 0 ].value == "Kim Lee", "the scan takes notes in" );
	content::database_scan ( base, bench.game, scan, why );
	hero = content::database_at ( base, stock::path_join ( bench.game, "art/hero.png" ) );
	report.expect ( scan.read == 0 && hero && hero->notes.count ( ) == 1, "and keeps them without reading the file again" );
	report.expect ( workshop::journal_undo ( scene.doc ) && workshop::journal_undo ( scene.doc ) && workshop::actions_command ( registry, at, "content_notes files=art/hero.png" ).message == "0 notes", "undo takes them back" );
	report.expect ( workshop::journal_redo ( scene.doc ) && workshop::actions_command ( registry, at, "content_note files=art/hero.png name=author" ).message == "took away the note author of hero.png" && workshop::actions_command ( registry, at, "content_notes files=art/hero.png" ).message == "0 notes", "and an empty value takes one away" );

	const char* wrong [ ] [ 2 ] = {
		{ "content_note files=art/none.png name=a value=b", "there is no file art/none.png in the game's folder" },
		{ "content_note files=art name=a value=b", "there is no file art in the game's folder" },
		{ "content_note files=module/rules.cpp name=a value=b", "rules.cpp keeps no notes; pictures, models, sounds, fonts and maps do" },
		{ "content_note files=art/hero.png name=\"a b\" value=c", "a note has a name of up to 64 bytes with no spaces and no =, and up to 512 bytes of text on one line" }
	};

	for ( const auto& one : wrong ) {

		done = workshop::actions_command ( registry, at, one [ 0 ] );
		report.expect ( !done.fine && done.message == one [ 1 ], done.message.get ( ) );

	}

}

void tests::remarks_show_and_labels_follow_a_move ( check& report ) {

	needs_bench bench;
	journal_bench scene;
	workshop::project opened;
	workshop::action_registry registry;
	workshop::action_context at;
	workshop::shell made;
	stock::list < workshop::file_labels > labels;
	stock::list < uint8_t > bytes;
	stock::writer said;
	stock::text why;
	fonts::face font;

	if ( !needs_make ( bench, report ) || !report.expect ( workshop::project_open ( bench.project_file, opened, why ), why.get ( ) ) )
		return;

	journal_bench_start ( scene );
	workshop::actions_builtin ( registry );
	at.doc = &scene.doc;
	at.game = &opened;
	fonts::pixel_font_open ( bytes, font );
	workshop::shell_start ( made, &scene.doc, registry, at, &font, true );
	shell_frame_point ( made, 0.0f, 0.0f, false );
	assets_settle ( made );
	workshop::views_content_pick ( made, stock::path_join ( bench.game, "art/hero.png" ), workshop::listing_kind::PICTURE );
	workshop::shell_act ( made, "content_label path=art/hero.png labels=fruit" );
	workshop::shell_act ( made, "content_note files=art/hero.png name=author value=\"Kim Lee\"" );
	shell_frame_point ( made, 0.0f, 0.0f, false );
	assets_settle ( made );
	made.tuning.read_for = stock::text ( );
	shell_frame_point ( made, 0.0f, 0.0f, false );
	shell_frame_point ( made, 0.0f, 0.0f, false );
	report.expect ( shell_node ( made, gui::node_kind::TEXT, "author" ) && shell_field ( made, "Kim Lee" ) && shell_hinted ( made, "Add a note: author = Kim" ), "the inspector shows a file's notes, ready to change, and takes a new one" );
	report.same ( shell_audit_notes ( made, 1920.0f, 1080.0f, said ) + shell_audit_notes ( made, 1100.0f, 700.0f, said ), 0, said.get ( ) );
	workshop::shell_act ( made, "content_search query=note:author=kim" );
	shell_frame_point ( made, 0.0f, 0.0f, false );
	shell_frame_point ( made, 0.0f, 0.0f, false );
	report.expect ( shell_node ( made, gui::node_kind::TEXT, "hero.png" ) && !shell_node ( made, gui::node_kind::TEXT, "tiles.png" ), "a search finds the file by its note" );
	os::file_rename ( stock::path_join ( bench.game, "art/hero.png" ), stock::path_join ( bench.game, "sounds/moved.png" ) );
	os::file_rename ( stock::path_join ( bench.game, "art/hero.png.asset" ), stock::path_join ( bench.game, "sounds/moved.png.asset" ) );
	workshop::shell_assets ( made );
	assets_settle ( made );
	workshop::labeling_read ( opened.folder, labels );
	report.expect ( labels.count ( ) == 1 && labels [ 0 ].path == "sounds/moved.png" && labels [ 0 ].labels.count ( ) == 1 && labels [ 0 ].labels [ 0 ] == "fruit", "labels go with a file that moves" );
	report.expect ( workshop::actions_command ( registry, at, "content_notes files=sounds/moved.png" ).value == "sounds/moved.png\tauthor\tKim Lee\n", "and so do notes" );

}

void tests::remarks_tests ( suite& into ) {

	into.add ( "remarks_stay_in_the_asset_file", remarks_stay_in_the_asset_file );
	into.add ( "remarks_change_with_undo", remarks_change_with_undo );
	into.add ( "remarks_show_and_labels_follow_a_move", remarks_show_and_labels_follow_a_move );

}