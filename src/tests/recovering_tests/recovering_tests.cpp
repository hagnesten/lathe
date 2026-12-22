#include "tests/recovering_tests/recovering_tests.h"
#include "tests/build_tests/build_tests.h"
#include "tests/journal_tests/journal_tests.h"
#include "tests/shell_tests/shell_tests.h"
#include "workshop/recovering/recovering.h"
#include "workshop/views/code/code.h"
#include "workshop/shell/shell.h"
#include "fonts/builtin/pixel/pixel.h"
#include "os/files/files/files.h"
#include "os/files/folders/folders.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

void tests::recovering_keeps_and_finds_unsaved_code ( check& report ) {

	stock::text root;
	stock::text why;

	if ( os::folder_temp_make ( "lathe-recover", root ) != os::file_error::NONE ) {

		report.expect ( false, "a temporary folder is made" );

		return;

	}

	stock::text folder = workshop::recovering_folder ( root );
	stock::text rules = stock::path_join ( root, "rules.cpp" );
	stock::text parts = stock::path_join ( root, "parts.h" );
	workshop::text_document one;
	workshop::text_document two;
	stock::list < workshop::recovered_file > found;

	build_write ( root, "rules.cpp", "int one ( ) {\n\treturn 1;\n}" );
	build_write ( root, "parts.h", "struct part { };" );
	workshop::writing_load ( one, rules, why );
	workshop::writing_load ( two, parts, why );
	one.caret = workshop::text_spot { 1, 9 };
	one.anchor = one.caret;
	workshop::writing_insert ( one, stock::text ( " + 41" ), false );

	report.expect ( workshop::recovering_keep ( folder, one ) && workshop::recovering_keep ( folder, two ), "unsaved code is kept in the game's .lathe/recovery folder" );
	report.expect ( folder.ends ( ".lathe/recovery" ) && os::file_is_folder ( folder ), "which is made when it is needed" );
	report.expect ( os::file_exists ( stock::path_join ( root, ".lathe/.gitignore" ) ), "with a .gitignore so Git leaves it out of the changes" );

	workshop::recovering_find ( folder, found );
	report.expect ( found.count ( ) == 1 && stock::path_normalize ( found [ 0 ].path ) == stock::path_normalize ( rules ) && found [ 0 ].letters.find ( "return 1 + 41;" ) >= 0, "only files whose kept text differs from the disk are offered" );
	report.expect ( !os::file_exists ( workshop::recovering_name ( folder, parts ) ), "a kept copy that matches the disk is removed" );

	report.expect ( workshop::recovering_drop ( folder, rules ) && !workshop::recovering_drop ( folder, rules ), "a saved file's copy is dropped once" );
	workshop::recovering_find ( folder, found );
	report.expect ( found.empty ( ), "leaving nothing to offer" );

	workshop::recovering_keep ( folder, one );
	build_write ( folder, "broken.recover", "not a recovery file" );
	workshop::recovering_find ( folder, found );
	report.expect ( found.count ( ) == 1 && !os::file_exists ( stock::path_join ( folder, "broken.recover" ) ), "a damaged copy is removed and the rest still read" );

	workshop::recovering_clear ( folder );
	workshop::recovering_find ( folder, found );
	report.expect ( found.empty ( ), "and clearing removes every copy" );
	report.expect ( workshop::recovering_name ( folder, rules ) != workshop::recovering_name ( folder, stock::path_join ( root, "other/rules.cpp" ) ), "two files with the same name keep separate copies" );
	os::folder_remove_tree ( root );

}

void tests::recovering_offers_to_restore_or_discard ( check& report ) {

	journal_bench bench;
	workshop::action_registry registry;
	workshop::action_context at;
	workshop::shell made;
	stock::list < uint8_t > bytes;
	fonts::face font;
	stock::text root;
	stock::text why;

	if ( os::folder_temp_make ( "lathe-recover-shell", root ) != os::file_error::NONE ) {

		report.expect ( false, "a temporary folder is made" );

		return;

	}

	stock::text rules = stock::path_join ( root, "rules.cpp" );
	workshop::text_document doc;

	build_write ( root, "rules.cpp", "int one ( ) {\n\treturn 1;\n}" );
	journal_bench_start ( bench );
	workshop::actions_builtin ( registry );
	at.doc = &bench.doc;
	fonts::pixel_font_open ( bytes, font );
	workshop::shell_start ( made, &bench.doc, registry, at, &font, true );
	made.recovery.folder = workshop::recovering_folder ( root );
	workshop::writing_load ( doc, rules, why );
	made.code.docs.push ( doc );
	made.code.active = 0;
	made.code.docs [ 0 ].caret = workshop::text_spot { 1, 9 };
	made.code.docs [ 0 ].anchor = made.code.docs [ 0 ].caret;
	workshop::writing_insert ( made.code.docs [ 0 ], stock::text ( " + 1" ), false );
	made.recovery.saved_at = 0;
	workshop::views_code_check ( made );
	report.expect ( os::file_exists ( workshop::recovering_name ( made.recovery.folder, rules ) ), "the editor keeps a copy of a changed file every few seconds" );

	made.code.docs.clear ( );
	made.code.active = -1;
	workshop::recovering_find ( made.recovery.folder, made.recovery.files );
	workshop::shell_show ( made, workshop::dock_view::CODE );
	shell_frame_at ( made, nullptr, false );
	shell_frame_at ( made, nullptr, false );
	report.expect ( shell_node ( made, gui::node_kind::TEXT, "not saved when Lathe last closed" ) && shell_node ( made, gui::node_kind::BUTTON, "Restore" ) && shell_node ( made, gui::node_kind::BUTTON, "Discard" ), "after a crash the Code view offers the unsaved changes back" );

	shell_click ( made, gui::node_kind::BUTTON, "Restore" );
	shell_frame_at ( made, nullptr, false );
	report.expect ( made.code.docs.count ( ) == 1 && workshop::writing_dirty ( made.code.docs [ 0 ] ) && workshop::writing_text ( made.code.docs [ 0 ] ).find ( "return 1 + 1;" ) >= 0 && made.recovery.files.empty ( ), "Restore opens each file with its changes, not saved yet" );

	workshop::writing_undo ( made.code.docs [ 0 ] );
	report.expect ( !workshop::writing_dirty ( made.code.docs [ 0 ] ), "and one undo takes it back to the file on disk" );

	made.code.docs.clear ( );
	made.code.active = -1;
	workshop::text_document again;

	workshop::writing_load ( again, rules, why );
	again.caret = workshop::text_spot { 0, 0 };
	again.anchor = again.caret;
	workshop::writing_insert ( again, stock::text ( "// lost\n" ), false );
	workshop::recovering_keep ( made.recovery.folder, again );
	workshop::recovering_find ( made.recovery.folder, made.recovery.files );
	shell_frame_at ( made, nullptr, false );
	shell_click ( made, gui::node_kind::BUTTON, "Discard" );
	shell_frame_at ( made, nullptr, false );

	stock::list < workshop::recovered_file > left;

	workshop::recovering_find ( made.recovery.folder, left );
	report.expect ( made.recovery.files.empty ( ) && left.empty ( ) && made.code.docs.empty ( ), "Discard drops the copies and opens nothing" );
	os::folder_remove_tree ( root );

}

void tests::recovering_tests ( suite& into ) {

	into.add ( "recovering_keeps_and_finds_unsaved_code", recovering_keeps_and_finds_unsaved_code );
	into.add ( "recovering_offers_to_restore_or_discard", recovering_offers_to_restore_or_discard );

}