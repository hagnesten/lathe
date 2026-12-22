#include "tests/weighing_tests/weighing_tests.h"
#include "tests/content_tests/content_tests.h"
#include "tests/journal_tests/journal_tests.h"
#include "tests/shell_tests/shell_tests.h"
#include "content/packs/writing/writing.h"
#include "fonts/builtin/pixel/pixel.h"
#include "os/files/files/files.h"
#include "os/files/folders/folders.h"
#include "stock/numbers/random/random.h"
#include "stock/strings/paths/paths.h"
#include "workshop/actions/actions.h"
#include "workshop/browsing/browsing.h"
#include "workshop/project/project.h"
#include "workshop/shell/shell.h"

void tests::weighing_ship ( ship::history_ship& out, int64_t made, int64_t hero, bool hat ) {

	out = ship::history_ship ( );
	out.name = stock::text ( "Kite \"two\"" );
	out.made = made;
	out.seconds = 4.5;
	out.steps.push ( ship::history_step { stock::text ( "Build the code" ), 3.5 } );
	out.steps.push ( ship::history_step { stock::text ( "Write the pack" ), 1.0 } );
	out.files.push ( ship::history_file { stock::text ( "Kite.exe" ), 900000, 0, false } );
	out.files.push ( ship::history_file { stock::text ( "Kite.billet" ), hero + 300, 0, false } );
	out.files.push ( ship::history_file { stock::text ( "art/hero.png" ), hero * 2, hero, true } );
	out.files.push ( ship::history_file { stock::text ( "sounds/hum.wav" ), 500, 200, true } );

	if ( hat )
		out.files.push ( ship::history_file { stock::text ( "art/hat.png" ), 4000, 3000, true } );

	out.total = 900000 + hero + 300;

}

void tests::weighing_read_back_and_compare ( check& report ) {

	ship::history_ship first;
	ship::history_ship second;
	ship::history_ship back;
	stock::list < ship::history_change > changes;
	stock::text written;
	stock::text why;

	weighing_ship ( first, 1000, 10000, true );
	weighing_ship ( second, 2000, 60000, false );
	ship::history_write ( first, written );

	bool same = ship::history_read ( written.get ( ), written.size ( ), back, why ) && back.name == first.name && back.made == 1000 && back.seconds == 4.5 && back.total == first.total && back.steps.count ( ) == 2 && back.steps [ 0 ].name == "Build the code" && back.steps [ 0 ].seconds == 3.5 && back.files.count ( ) == 5;

	for ( int32_t i = 0; same && i < back.files.count ( ); i++ )
		same = back.files [ i ].path == first.files [ i ].path && back.files [ i ].size == first.files [ i ].size && back.files [ i ].packed == first.files [ i ].packed && back.files [ i ].inside == first.files [ i ].inside;

	report.expect ( same, why.empty ( ) ? "a ship's record reads back whole" : why.get ( ) );
	ship::history_compare ( first, second, changes );
	report.expect ( changes.count ( ) == 3 && changes [ 0 ].now - changes [ 0 ].before == 50000 && changes [ 2 ].path == "art/hat.png" && changes [ 2 ].had && !changes [ 2 ].has, "two ships are compared by what changed, largest first, and a file that is gone is one of them" );
	ship::history_compare ( first, first, changes );
	report.expect ( changes.empty ( ), "a ship is no different from itself" );
	report.expect ( !ship::history_read ( "lathe ship 1\nfile \"a\" -4\n", 25, back, why ) && why == "line 2 does not read", "a line that makes no sense is named" );

}

void tests::weighing_survive_damaged_records ( check& report ) {

	ship::history_ship one;
	stock::text written;
	stock::text why;
	stock::random_state random = stock::random_seeded ( 90 );
	int32_t read = 0;

	weighing_ship ( one, 1000, 10000, true );
	ship::history_write ( one, written );

	for ( int32_t round = 0; round < WEIGHING_ROUNDS; round++ ) {

		stock::text broken = written;
		int32_t hits = stock::random_range ( random, 1, 4 );

		for ( int32_t i = 0; i < hits; i++ )
			broken.letters [ stock::random_range ( random, 0, broken.size ( ) - 1 ) ] = static_cast < char > ( stock::random_range ( random, 1, 255 ) );

		read += ship::history_read ( broken.get ( ), stock::random_range ( random, 0, broken.size ( ) ), one, why ) ? 1 : 0;

		for ( const ship::history_file& file : one.files )
			if ( file.size < 0 || file.packed < 0 )
				report.expect ( false, "no size is below nothing" );

	}

	report.expect ( read < WEIGHING_ROUNDS, "damaged records are refused or read, and never more" );

}

void tests::weighing_keep_the_newest_ships ( check& report ) {

	stock::text root;
	stock::text why;
	stock::list < ship::history_place > places;
	ship::history_ship one;

	if ( !report.expect ( os::folder_temp_make ( "lathe-weighing", root ) == os::file_error::NONE, "a temporary folder is made" ) )
		return;

	for ( int32_t i = 0; i < HISTORY_KEPT + 3; i++ ) {

		weighing_ship ( one, 5000 + i, 100, false );
		report.expect ( ship::history_keep ( root, one, why ), why.get ( ) );

	}

	ship::history_list ( root, places );
	report.expect ( places.count ( ) == HISTORY_KEPT && places [ 0 ].made == 5000 + HISTORY_KEPT + 2 && places.back ( ).made == 5003, "the newest ships are kept, newest first" );
	report.expect ( ship::history_open ( places [ 0 ], one, why ) && one.made == places [ 0 ].made, "and open" );
	report.expect ( os::file_exists ( stock::path_join ( root, ".lathe/.gitignore" ) ), "they stay out of version control" );

	stock::list < content::billet_source > files;
	content::billet_report made;
	const char* names [ 2 ] = { "a.txt", "b.txt" };

	for ( const char* name : names ) {

		stock::text path = stock::path_join ( root, name );
		content::billet_source source;

		os::file_replace ( path, "the same words in both files", 28 );
		source.path = stock::text ( name );
		source.file = path;
		files.push ( source );

	}

	report.expect ( content::billet_write ( stock::path_join ( root, "one.billet" ), files, nullptr, made, why ) && made.sizes.count ( ) == 2 && made.sizes [ 0 ].raw == 28 && made.sizes [ 0 ].packed == made.sizes [ 1 ].packed && made.sizes [ 0 ].packed > 0 && made.sizes [ 0 ].packed <= 28, "a pack says what each file takes, blocks it shares included" );
	os::folder_remove_tree ( root );

}

void tests::weighing_show_what_grew ( check& report ) {

	stock::text root;
	stock::text file;
	stock::text why;
	journal_bench scene;
	workshop::project opened;
	workshop::action_registry registry;
	workshop::action_context at;
	workshop::shell made;
	ship::history_ship one;
	stock::list < uint8_t > bytes;
	stock::writer said;
	fonts::face font;

	if ( !report.expect ( content_bench ( root, file ) && workshop::project_open ( file, opened, why ), "a game folder is made" ) )
		return;

	stock::text game = workshop::browsing_root ( opened );

	weighing_ship ( one, 1000000000ll, 10000, true );
	ship::history_keep ( game, one, why );
	weighing_ship ( one, 90000000000ll, 60000, false );
	ship::history_keep ( game, one, why );
	journal_bench_start ( scene );
	workshop::actions_builtin ( registry );
	at.doc = &scene.doc;
	at.game = &opened;

	workshop::action_result listed = workshop::actions_command ( registry, at, "ship_history" );
	workshop::action_result whole = workshop::actions_command ( registry, at, "ship_history ship=1" );
	workshop::action_result compared = workshop::actions_command ( registry, at, "ship_history ship=1 against=2" );
	workshop::action_result far = workshop::actions_command ( registry, at, "ship_history ship=3" );

	report.expect ( listed.fine && listed.message == "2 ships" && listed.value.find ( "4.5 s  938 KB" ) > 0, listed.value.get ( ) );
	report.expect ( whole.fine && whole.value.starts ( "Build the code: 3.5 s\n" ) && whole.value.find ( "\n900000 Kite.exe\n" ) > 0 && whole.value.find ( "\n60000 art/hero.png\n" ) > 0, whole.value.get ( ) );
	report.expect ( compared.fine && compared.value.find ( "60000 art/hero.png  +49 KB\n" ) > 0 && compared.value.find ( "0 art/hat.png  gone\n" ) > 0 && compared.value.find ( "hum.wav" ) < 0, compared.value.get ( ) );
	report.expect ( !far.fine && far.message == "there are only 2 ships", far.message.get ( ) );
	fonts::pixel_font_open ( bytes, font );
	workshop::shell_start ( made, &scene.doc, registry, at, &font, true );
	workshop::shell_show ( made, workshop::dock_view::SHIP );
	shell_frame_at ( made, nullptr, false );
	shell_frame_at ( made, nullptr, false );
	report.expect ( made.weighed.against == 1 && shell_node ( made, gui::node_kind::TEXT, "What changed" ) && shell_node ( made, gui::node_kind::TEXT, "art/hero.png" ) && shell_node ( made, gui::node_kind::TEXT, "+49 KB" ) && !shell_node ( made, gui::node_kind::TEXT, "sounds/hum.wav" ), "the Ship view compares the newest ship with the one before it" );

	int32_t uneven = shell_audit_notes ( made, 1920.0f, 1080.0f, said ) + shell_audit_notes ( made, 1100.0f, 700.0f, said );

	report.same ( uneven, 0, said.get ( ) );
	workshop::weighing_pick ( made.weighed, 0, -1 );
	made.weighed.find = stock::text ( "HUM" );
	shell_frame_at ( made, nullptr, false );
	shell_frame_at ( made, nullptr, false );
	report.expect ( shell_node ( made, gui::node_kind::TEXT, "sounds/hum.wav" ) && !shell_node ( made, gui::node_kind::TEXT, "art/hero.png" ) && !shell_node ( made, gui::node_kind::TEXT, "Change" ), "or lists every file of one, and finds those with a name" );

	workshop::weighed_state fresh;

	weighing_ship ( one, 95000000000ll, 100, false );
	one.server = true;
	report.expect ( ship::history_keep ( game, one, why ), "the record of a server is kept" );
	workshop::weighing_refresh ( fresh, game, 1 );
	report.expect ( fresh.places.count ( ) == 3 && fresh.now.server && fresh.against == -1 && workshop::weighing_named ( fresh.places [ 0 ], 0 ).ends ( " server" ), "a server is not compared with a game" );
	report.expect ( workshop::weighing_before ( fresh, 1 ) == 2, "and a game is compared with the game before it" );
	os::folder_remove_tree ( root );

}

void tests::weighing_tests ( suite& into ) {

	into.add ( "weighing_read_back_and_compare", weighing_read_back_and_compare );
	into.add ( "weighing_survive_damaged_records", weighing_survive_damaged_records );
	into.add ( "weighing_keep_the_newest_ships", weighing_keep_the_newest_ships );
	into.add ( "weighing_show_what_grew", weighing_show_what_grew );

}