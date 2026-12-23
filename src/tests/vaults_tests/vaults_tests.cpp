#include "tests/vaults_tests/vaults_tests.h"
#include "tests/build_tests/build_tests.h"
#include "tests/fetching_tests/fetching_tests.h"
#include "tests/journal_tests/journal_tests.h"
#include "tests/shell_tests/shell_tests.h"
#include "content/vaulting/vaulting.h"
#include "fonts/builtin/pixel/pixel.h"
#include "os/files/files/files.h"
#include "os/files/folders/folders.h"
#include "os/time/clock/clock.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/numbers/random/random.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"
#include "workshop/project/project.h"
#include "workshop/shell/shell.h"
#include "workshop/views/content/content.h"

tests::vault_bench::~vault_bench ( ) {

	if ( !root.empty ( ) )
		os::folder_remove_tree ( root );

}

void tests::vault_bench_fill ( const stock::text& path, int32_t seed ) {

	stock::random_state dice = stock::random_seeded ( static_cast < uint64_t > ( seed ) );
	stock::list < uint8_t > bytes;

	bytes.resize ( VAULTS_TESTS_SIZE );

	for ( uint8_t& one : bytes )
		one = static_cast < uint8_t > ( stock::random_next ( dice ) );

	os::file_save ( path, bytes );

}

bool tests::vault_bench_same ( const stock::text& a, const stock::text& b ) {

	stock::list < uint8_t > first;
	stock::list < uint8_t > second;

	return os::file_load ( a, first ) == os::file_error::NONE && os::file_load ( b, second ) == os::file_error::NONE && first.count ( ) == second.count ( ) && stock::bytes_equal ( first.data ( ), second.data ( ), first.count ( ) );

}

bool tests::vault_bench_start ( vault_bench& bench, check& report ) {

	const char* const names [ 2 ] = { "ours", "theirs" };
	workshop::project* const games [ 2 ] = { &bench.ours, &bench.theirs };
	workshop::action_context* const at [ 2 ] = { &bench.mine, &bench.other };
	stock::text why;

	if ( !report.expect ( os::folder_temp_make ( "lathe-vault", bench.root ) == os::file_error::NONE, "a folder is made" ) )
		return false;

	os::folder_create ( stock::path_join ( bench.root, "vault" ) );
	workshop::actions_builtin ( bench.registry );

	for ( int32_t i = 0; i < 2; i++ ) {

		stock::text game = stock::path_join ( bench.root, names [ i ] );

		os::folder_ready ( stock::path_join ( game, "project" ) );
		os::folder_ready ( stock::path_join ( game, "art" ) );
		build_write ( game, "project/game.project", "lathe project 1\nname \"Kite\"\nscene \"kite.scene\"\nmodule \"../module\"\nvault \"../../vault\"\n" );

		if ( !report.expect ( workshop::project_open ( stock::path_join ( game, "project/game.project" ), *games [ i ], why ), why.get ( ) ) )
			return false;

		at [ i ]->game = games [ i ];

	}

	vault_bench_fill ( stock::path_join ( bench.root, "ours/art/big.wav" ), 7 );
	vault_bench_fill ( stock::path_join ( bench.root, "ours/art/small.png" ), 8 );
	workshop::actions_command ( bench.registry, bench.mine, "content_scan" );

	return report.expect ( os::file_exists ( stock::path_join ( bench.root, "ours/art/big.wav.asset" ) ), "the game's files are taken in" );

}

stock::text tests::vault_bench_state ( vault_bench& bench, workshop::action_context& at ) {

	stock::text said = workshop::actions_command ( bench.registry, at, "vault_status" ).value;

	return said.part ( 0, stock::max ( said.find ( "\t" ), 0 ) );

}

void tests::vault_bench_pull ( const vault_bench& bench, const char* from, const char* to ) {

	stock::list < uint8_t > bytes;

	os::file_load ( stock::path_join ( stock::path_join ( bench.root, from ), "art/big.wav.asset" ), bytes );
	os::file_replace ( stock::path_join ( stock::path_join ( bench.root, to ), "art/big.wav.asset" ), bytes );

}

void tests::vault_marks_are_kept_with_a_file ( check& report ) {

	const char* sum = "0123456789abcdef0123456789abcdef0123456789abcdef0123456789abcdef";
	const char* const bad [ 5 ] = { "apart \"../../../../windows/system32/0123456789abcdef0123456789abcdef0123\" 5\n", "apart \"0123456789ABCDEF0123456789abcdef0123456789abcdef0123456789abcdef\" 5\n", "apart \"0123456789abcdef0123456789abcdef0123456789abcdef0123456789abcdef\" -5\n", "apart 5 5\n", "apart\n" };
	content::sidecar side;
	content::sidecar again;
	stock::text why;

	content::ids_make ( side.id );
	side.kind = content::asset_kind::SOUND;

	stock::text plain = content::sidecars_text ( side );

	side.apart = stock::text ( sum );
	side.apart_size = 5000000000ll;

	stock::text written = content::sidecars_text ( side );

	report.expect ( plain.find ( "apart" ) < 0 && content::sidecars_parse ( written.get ( ), written.size ( ), again, why ) && again.apart == sum && again.apart_size == side.apart_size && again.id == side.id, "a file's .asset keeps which version is in the vault" );

	for ( const char* one : bad ) {

		stock::text odd = stock::writer ( ).add ( plain ).add ( one ).take ( );

		report.expect ( content::sidecars_parse ( odd.get ( ), odd.size ( ), again, why ) && again.apart.empty ( ), one );

	}

}

void tests::vault_files_go_between_two_people ( check& report ) {

	vault_bench bench;
	stock::list < uint8_t > bytes;

	if ( !vault_bench_start ( bench, report ) )
		return;

	stock::text ours = stock::path_join ( bench.root, "ours/art/big.wav" );
	stock::text theirs = stock::path_join ( bench.root, "theirs/art/big.wav" );
	workshop::action_result said = workshop::actions_command ( bench.registry, bench.mine, "vault_put files=art/big.wav" );

	report.expect ( said.fine && said.message == "1 file put in the vault", said.message.get ( ) );
	os::file_load ( stock::path_join ( bench.root, "ours/.gitignore" ), bytes );
	report.expect ( stock::text ( reinterpret_cast < const char* > ( bytes.data ( ) ), bytes.count ( ) ) == "/art/big.wav\n", "version control leaves the file out" );
	workshop::actions_command ( bench.registry, bench.mine, "vault_put files=art/big.wav" );
	os::file_load ( stock::path_join ( bench.root, "ours/.gitignore" ), bytes );
	report.expect ( bytes.count ( ) == 13, "and is told once" );
	report.expect ( workshop::actions_command ( bench.registry, bench.mine, "vault_status" ).message == "1 file is kept in the vault" && vault_bench_state ( bench, bench.mine ) == "here", "only that file is kept there" );
	vault_bench_pull ( bench, "ours", "theirs" );
	report.expect ( vault_bench_state ( bench, bench.other ) == "missing", "the other gets the .asset file and lacks the file" );
	workshop::actions_command ( bench.registry, bench.other, "content_scan" );
	report.expect ( vault_bench_state ( bench, bench.other ) == "missing", "and a look at the folder before it comes leaves the .asset file alone" );
	said = workshop::actions_command ( bench.registry, bench.other, "vault_get" );
	report.expect ( said.fine && said.message == "1 file brought from the vault" && vault_bench_same ( ours, theirs ) && vault_bench_state ( bench, bench.other ) == "here", said.message.get ( ) );
	vault_bench_fill ( theirs, 9 );
	report.expect ( vault_bench_state ( bench, bench.other ) == "changed", "a change is seen" );
	said = workshop::actions_command ( bench.registry, bench.other, "vault_get" );
	report.expect ( said.fine && said.message == "0 files brought from the vault" && !vault_bench_same ( ours, theirs ), "and getting files does not take it away" );
	said = workshop::actions_command ( bench.registry, bench.other, "vault_put" );
	report.expect ( said.fine && said.message == "1 file put in the vault", said.message.get ( ) );
	vault_bench_pull ( bench, "theirs", "ours" );
	report.expect ( vault_bench_state ( bench, bench.mine ) == "outdated", "the first sees a newer one" );
	said = workshop::actions_command ( bench.registry, bench.mine, "vault_get" );
	report.expect ( said.fine && vault_bench_same ( ours, theirs ) && vault_bench_state ( bench, bench.mine ) == "here", said.message.get ( ) );

}

void tests::vault_changes_on_both_sides_are_told ( check& report ) {

	vault_bench bench;

	if ( !vault_bench_start ( bench, report ) )
		return;

	stock::text ours = stock::path_join ( bench.root, "ours/art/big.wav" );
	stock::text theirs = stock::path_join ( bench.root, "theirs/art/big.wav" );
	stock::text mine = stock::path_join ( bench.root, "mine.wav" );

	workshop::actions_command ( bench.registry, bench.mine, "vault_put files=art/big.wav" );
	vault_bench_pull ( bench, "ours", "theirs" );
	workshop::actions_command ( bench.registry, bench.other, "vault_get" );
	vault_bench_fill ( theirs, 20 );
	workshop::actions_command ( bench.registry, bench.other, "vault_put" );
	vault_bench_fill ( ours, 21 );
	vault_bench_fill ( mine, 21 );
	vault_bench_pull ( bench, "theirs", "ours" );
	report.expect ( vault_bench_state ( bench, bench.mine ) == "clash", "a file changed by both is told of" );
	workshop::actions_command ( bench.registry, bench.mine, "vault_get" );
	workshop::actions_command ( bench.registry, bench.mine, "vault_put" );
	report.expect ( vault_bench_same ( ours, mine ) && vault_bench_state ( bench, bench.mine ) == "clash", "and neither way takes it without its name" );

	workshop::action_result said = workshop::actions_command ( bench.registry, bench.mine, "vault_get files=art" );

	report.expect ( said.fine && vault_bench_same ( ours, theirs ) && vault_bench_same ( stock::path_join ( bench.root, "ours/.lathe/replaced/art/big.wav" ), mine ), said.message.get ( ) );
	report.expect ( !workshop::actions_command ( bench.registry, bench.mine, "vault_put files=../mine.wav" ).fine && !workshop::actions_command ( bench.registry, bench.mine, "vault_get files=art/small.png" ).fine && !workshop::actions_command ( bench.registry, bench.mine, "vault_put files=art/none.wav" ).fine, "files outside the game, not in the vault or not there are refused" );

}

void tests::vault_files_come_from_the_web ( check& report ) {

	vault_bench bench;
	web_bench web;

	if ( !vault_bench_start ( bench, report ) )
		return;

	stock::text ours = stock::path_join ( bench.root, "ours/art/big.wav" );
	stock::text theirs = stock::path_join ( bench.root, "theirs/art/big.wav" );

	workshop::actions_command ( bench.registry, bench.mine, "vault_put files=art/big.wav" );
	vault_bench_pull ( bench, "ours", "theirs" );
	os::file_load ( ours, web.bytes );

	if ( !web_bench_start ( web, report ) )
		return;

	bench.theirs.vault = web_bench_address ( web, "/vault" );

	workshop::action_result said = workshop::actions_command ( bench.registry, bench.other, "vault_get" );

	report.expect ( said.fine && vault_bench_same ( ours, theirs ), said.message.get ( ) );
	vault_bench_fill ( theirs, 30 );
	said = workshop::actions_command ( bench.registry, bench.other, "vault_put" );
	report.expect ( !said.fine && said.message.find ( "can only be read" ) > 0, said.message.get ( ) );
	os::file_remove ( theirs );
	web.bytes [ 5 ] ^= 1;
	said = workshop::actions_command ( bench.registry, bench.other, "vault_get" );
	report.expect ( !said.fine && !os::file_exists ( theirs ), said.message.get ( ) );

}

void tests::vault_damage_is_found_out ( check& report ) {

	vault_bench bench;
	stock::list < uint8_t > bytes;
	content::sidecar side;
	stock::text why;

	if ( !vault_bench_start ( bench, report ) )
		return;

	stock::text theirs = stock::path_join ( bench.root, "theirs/art/big.wav" );
	stock::text record = stock::path_join ( bench.root, "ours/.lathe/vault.lines" );

	workshop::actions_command ( bench.registry, bench.mine, "vault_put files=art/big.wav" );
	vault_bench_pull ( bench, "ours", "theirs" );
	content::sidecars_load ( theirs, side, why );

	stock::text held = stock::path_join ( stock::path_join ( bench.root, "vault" ), content::vaulting_place ( side.apart ) );

	report.expect ( os::file_load ( held, bytes ) == os::file_error::NONE && bytes.count ( ) == VAULTS_TESTS_SIZE, "the vault holds the file under its sum" );
	bytes [ 700000 ] ^= 1;
	os::file_replace ( held, bytes );

	workshop::action_result said = workshop::actions_command ( bench.registry, bench.other, "vault_get" );

	report.expect ( !said.fine && said.message.find ( "is damaged" ) > 0 && !os::file_exists ( theirs ) && !os::file_exists ( stock::writer ( ).add ( theirs ).add ( DOWNLOADS_ENDING ).take ( ) ), said.message.get ( ) );
	os::file_remove ( held );
	said = workshop::actions_command ( bench.registry, bench.other, "vault_get" );
	report.expect ( !said.fine && said.message.find ( "the vault does not have it" ) > 0, said.message.get ( ) );
	os::file_load ( record, bytes );

	stock::random_state dice = stock::random_seeded ( 77 );

	for ( int32_t round = 0; round < 40; round++ ) {

		stock::list < uint8_t > odd = bytes;

		odd [ static_cast < int32_t > ( stock::random_below ( dice, static_cast < uint32_t > ( odd.count ( ) ) ) ) ] = static_cast < uint8_t > ( stock::random_next ( dice ) );
		odd.resize ( odd.count ( ) - static_cast < int32_t > ( stock::random_below ( dice, 20 ) ) );
		os::file_replace ( record, odd );

		stock::text state = vault_bench_state ( bench, bench.mine );

		if ( !report.expect ( state == "here" || state == "clash" || state == "outdated" || state == "changed", "a damaged record is lived with" ) )
			break;

	}

	os::folder_remove_tree ( stock::path_join ( bench.root, "vault" ) );
	said = workshop::actions_command ( bench.registry, bench.other, "vault_get" );
	report.expect ( !said.fine && said.message.ends ( "is not there" ) && said.message.find ( ".." ) < 0, said.message.get ( ) );
	bench.other.game = nullptr;

}

void tests::vault_works_behind_the_window ( check& report ) {

	vault_bench bench;
	journal_bench scene;
	workshop::shell made;
	int32_t noted = 0;
	stock::list < uint8_t > bytes;
	stock::writer said;
	fonts::face font;

	if ( !vault_bench_start ( bench, report ) )
		return;

	stock::text ours = stock::path_join ( bench.root, "ours/art/big.wav" );
	stock::text theirs = stock::path_join ( bench.root, "theirs/art/big.wav" );

	workshop::actions_command ( bench.registry, bench.mine, "vault_put files=art/big.wav" );
	vault_bench_pull ( bench, "ours", "theirs" );
	journal_bench_start ( scene );
	bench.other.doc = &scene.doc;
	fonts::pixel_font_open ( bytes, font );
	workshop::shell_start ( made, &scene.doc, bench.registry, bench.other, &font, true );

	for ( int64_t end = os::clock_now ( ) + FETCHING_TESTS_PATIENCE; os::clock_now ( ) < end && !made.vault_states.has ( theirs ); ) {

		shell_frame_point ( made, 0.0f, 0.0f, false );
		os::clock_rest ( 1000000 );

	}

	report.expect ( vault_bench_same ( ours, theirs ) && made.status == "1 file brought from the vault" && !made.status_wrong, "opening a project brings what is missing" );
	vault_bench_fill ( theirs, 40 );
	made.vault_states.set ( theirs, content::vault_state::CHANGED );
	workshop::views_content_pick ( made, theirs, workshop::listing_kind::SOUND );
	shell_frame_point ( made, 0.0f, 0.0f, false );
	shell_frame_point ( made, 0.0f, 0.0f, false );
	report.expect ( shell_node ( made, gui::node_kind::TEXT, "Changed on this PC" ) && shell_node ( made, gui::node_kind::BUTTON, "Get" ), "the inspector tells how a file stands" );
	noted = shell_audit_notes ( made, 1920.0f, 1080.0f, said ) + shell_audit_notes ( made, 1100.0f, 700.0f, said );
	report.same ( noted, 0, said.get ( ) );
	shell_frame_point ( made, 0.0f, 0.0f, false );
	shell_click ( made, gui::node_kind::BUTTON, "Put" );

	for ( int64_t end = os::clock_now ( ) + FETCHING_TESTS_PATIENCE; os::clock_now ( ) < end && !( made.status == "1 file put in the vault" ); ) {

		shell_frame_point ( made, 0.0f, 0.0f, false );
		os::clock_rest ( 1000000 );

	}

	report.expect ( made.status == "1 file put in the vault", made.status.get ( ) );
	report.expect ( vault_bench_state ( bench, bench.other ) == "here", "and its button keeps the new version" );

}

void tests::vaults_tests ( suite& into ) {

	into.add ( "vault_marks_are_kept_with_a_file", vault_marks_are_kept_with_a_file );
	into.add ( "vault_files_go_between_two_people", vault_files_go_between_two_people );
	into.add ( "vault_changes_on_both_sides_are_told", vault_changes_on_both_sides_are_told );
	into.add ( "vault_files_come_from_the_web", vault_files_come_from_the_web );
	into.add ( "vault_damage_is_found_out", vault_damage_is_found_out );
	into.add ( "vault_works_behind_the_window", vault_works_behind_the_window );

}