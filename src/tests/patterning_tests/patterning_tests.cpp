#include "tests/patterning_tests/patterning_tests.h"
#include "tests/content_tests/content_tests.h"
#include "tests/shell_tests/shell_tests.h"
#include "animation/skeletal/shelf/shelf.h"
#include "play/session/session.h"
#include "play/stocking/stocking.h"
#include "os/files/files/files.h"
#include "os/files/folders/folders.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

bool tests::patterning_start ( patterning_bench& bench ) {

	stock::text file;
	stock::text why;

	if ( !content_bench ( bench.root, file ) || !workshop::project_open ( file, bench.opened, why ) )
		return false;

	journal_bench_start ( bench.level );
	workshop::actions_builtin ( bench.registry );
	bench.at.doc = &bench.level.doc;
	bench.at.game = &bench.opened;
	bench.top = workshop::journal_create ( bench.level.doc );
	bench.lid = workshop::journal_create ( bench.level.doc );

	stock::text link = stock::writer ( ).letter ( '@' ).natural ( bench.top ).take ( );

	return workshop::journal_set ( bench.level.doc, bench.top, "health.amount", "5" ) && workshop::journal_set ( bench.level.doc, bench.lid, "health.amount", "1" ) && workshop::journal_set ( bench.level.doc, bench.lid, "aim.target", link.get ( ) ) && workshop::journal_move ( bench.level.doc, bench.lid, bench.top, 0 );

}

void tests::patterning_end ( patterning_bench& bench ) {

	animation::shelf_close ( );
	os::folder_remove_tree ( bench.root );

}

workshop::action_result tests::patterning_do ( patterning_bench& bench, const char* action, uint64_t id, const char* rest ) {

	stock::writer line;

	line.add ( action );

	if ( id )
		line.add ( " id=@" ).natural ( id );

	line.letter ( ' ' ).add ( rest );

	return workshop::actions_command ( bench.registry, bench.at, line.get ( ) );

}

bool tests::patterning_says ( const patterning_bench& bench, uint64_t id, const char* fact ) {

	return journal_text ( bench.level ).find ( stock::writer ( ).letter ( '@' ).natural ( id ).letter ( ' ' ).add ( fact ).take ( ).get ( ) ) >= 0;

}

void tests::patterning_makes_places_and_undoes ( check& report ) {

	patterning_bench bench;

	if ( !report.expect ( patterning_start ( bench ), "a scene with a crate and its lid is made" ) )
		return;

	workshop::document& doc = bench.level.doc;
	stock::text plain = journal_text ( bench.level );
	stock::text file = stock::path_join ( stock::path_join ( bench.root, "Bench" ), "patterns/crate.pattern" );
	int32_t steps = doc.steps.count ( );
	workshop::action_result made = patterning_do ( bench, "pattern_make", bench.top, "path=patterns/crate.pattern" );

	report.expect ( made.fine && made.value == "patterns/crate.pattern" && os::file_exists ( file ) && doc.steps.count ( ) == steps + 1, made.message.get ( ) );

	stock::text copied = journal_text ( bench.level );
	workshop::action_result placed = patterning_do ( bench, "pattern_place", 0, "path=patterns/crate.pattern x=2 y=3 z=4" );
	uint64_t second = workshop::actions_id ( placed.value.get ( ) );
	stock::text both = journal_text ( bench.level );
	stock::text link = stock::writer ( ).add ( " aim.target @" ).natural ( second ).letter ( '\n' ).take ( );

	report.expect ( placed.fine && second != 0 && second != bench.top && doc.steps.count ( ) == steps + 2, placed.message.get ( ) );
	report.expect ( !patterning_do ( bench, "entity_place", 0, "path=module/rules.cpp" ).fine && patterning_says ( bench, second, "health.amount 5" ) && patterning_says ( bench, second, "position.value 2.0 3.0 4.0" ) && both.find ( link.get ( ) ) >= 0, "the copy stands where asked and its lid aims at its own crate" );
	report.expect ( workshop::journal_undo ( doc ) && journal_text ( bench.level ) == copied, "undo takes the whole copy away" );
	report.expect ( workshop::journal_redo ( doc ) && journal_text ( bench.level ) == both, "redo brings it back the same, links included" );
	report.expect ( workshop::journal_undo ( doc ) && workshop::journal_undo ( doc ) && journal_text ( bench.level ) == plain && !os::file_exists ( file ), "undoing the making leaves plain entities and no file" );
	report.expect ( workshop::journal_redo ( doc ) && journal_text ( bench.level ) == copied && os::file_exists ( file ), "and redoing it brings both back" );
	patterning_end ( bench );

}

void tests::patterning_applies_and_reverts_changes ( check& report ) {

	patterning_bench bench;

	if ( !report.expect ( patterning_start ( bench ) && patterning_do ( bench, "pattern_make", bench.top, "path=patterns/crate.pattern" ).fine, "a crate becomes a pattern" ) )
		return;

	workshop::document& doc = bench.level.doc;
	uint64_t second = workshop::actions_id ( patterning_do ( bench, "pattern_place", 0, "path=patterns/crate.pattern x=2" ).value.get ( ) );
	uint64_t third = workshop::actions_id ( patterning_do ( bench, "pattern_place", 0, "path=patterns/crate.pattern x=4" ).value.get ( ) );

	report.expect ( patterning_do ( bench, "pattern_overrides", second, "" ).value.empty ( ), "where a copy stands does not count as a change" );
	workshop::journal_set ( doc, second, "health.amount", "9" );
	report.expect ( patterning_do ( bench, "pattern_overrides", second, "" ).value == "health.amount\n", "a field that is set does" );
	workshop::journal_undo ( doc );
	report.expect ( patterning_do ( bench, "pattern_overrides", second, "" ).value.empty ( ), "until that is undone" );
	workshop::journal_redo ( doc );
	workshop::journal_set ( doc, third, "health.amount", "7" );

	stock::text before = journal_text ( bench.level );
	workshop::action_result applied = patterning_do ( bench, "pattern_apply", second, "" );

	report.expect ( applied.fine && patterning_says ( bench, bench.top, "health.amount 9" ) && patterning_says ( bench, third, "health.amount 7" ), applied.message.get ( ) );
	report.expect ( patterning_says ( bench, second, "position.value 2.0 0.0 0.0" ) && patterning_says ( bench, third, "position.value 4.0 0.0 0.0" ), "applying moves no copy" );

	uint64_t fourth = workshop::actions_id ( patterning_do ( bench, "pattern_place", 0, "path=patterns/crate.pattern" ).value.get ( ) );

	report.expect ( patterning_says ( bench, fourth, "health.amount 9" ), "a new copy starts from the changed pattern" );
	workshop::journal_undo ( doc );
	report.expect ( workshop::journal_undo ( doc ) && journal_text ( bench.level ) == before, "applying is one step back" );
	workshop::journal_redo ( doc );

	workshop::action_result reverted = patterning_do ( bench, "pattern_revert", third, "path=health" );

	report.expect ( reverted.fine && patterning_says ( bench, third, "health.amount 9" ) && patterning_says ( bench, third, "position.value 4.0 0.0 0.0" ) && patterning_do ( bench, "pattern_overrides", third, "" ).value.empty ( ), reverted.message.get ( ) );
	report.expect ( patterning_do ( bench, "pattern_unpack", third, "" ).fine && !patterning_do ( bench, "pattern_overrides", third, "" ).fine && patterning_says ( bench, third, "health.amount 9" ), "unpacking leaves ordinary entities" );
	patterning_end ( bench );

}

void tests::patterning_variants_follow_their_base ( check& report ) {

	patterning_bench bench;

	if ( !report.expect ( patterning_start ( bench ) && patterning_do ( bench, "pattern_make", bench.top, "path=patterns/crate.pattern" ).fine, "a crate becomes a pattern" ) )
		return;

	workshop::document& doc = bench.level.doc;
	workshop::action_result made = patterning_do ( bench, "pattern_variant", 0, "base=patterns/crate.pattern path=patterns/strong.pattern" );
	uint64_t strong = workshop::actions_id ( patterning_do ( bench, "pattern_place", 0, "path=patterns/strong.pattern x=3" ).value.get ( ) );

	report.expect ( made.fine && strong && patterning_says ( bench, strong, "health.amount 5" ), made.message.get ( ) );
	workshop::journal_set ( doc, strong, "health.armor", "4" );
	report.expect ( patterning_do ( bench, "pattern_apply", strong, "" ).fine && !patterning_says ( bench, bench.top, "health.armor 4" ), "a change applied to the variant stays off its base" );
	workshop::journal_set ( doc, bench.top, "health.amount", "8" );
	report.expect ( patterning_do ( bench, "pattern_apply", bench.top, "" ).fine && patterning_says ( bench, strong, "health.amount 8" ) && patterning_says ( bench, strong, "health.armor 4" ), "a change to the base reaches the variant's copies, which keep their own" );

	uint64_t again = workshop::actions_id ( patterning_do ( bench, "pattern_place", 0, "path=patterns/strong.pattern" ).value.get ( ) );

	report.expect ( patterning_says ( bench, again, "health.amount 8" ) && patterning_says ( bench, again, "health.armor 4" ), "and the variant's file holds both" );
	patterning_end ( bench );

}

void tests::patterning_survives_renames_and_refuses_mistakes ( check& report ) {

	patterning_bench bench;

	if ( !report.expect ( patterning_start ( bench ) && patterning_do ( bench, "pattern_make", bench.top, "path=patterns/crate.pattern" ).fine, "a crate becomes a pattern" ) )
		return;

	stock::text game = stock::path_join ( bench.root, "Bench" );

	report.expect ( !patterning_do ( bench, "pattern_make", bench.lid, "path=patterns/lid.pattern" ).fine, "an entity inside a copy cannot become a pattern of its own" );
	report.expect ( !patterning_do ( bench, "pattern_make", bench.top, "path=patterns/crate.pattern" ).fine && !patterning_do ( bench, "pattern_make", bench.top, "path=crate.scene" ).fine && !patterning_do ( bench, "pattern_place", 0, "path=patterns/none.pattern" ).fine, "a taken name, another kind of file and a missing pattern are refused" );
	report.expect ( os::file_rename ( stock::path_join ( game, "patterns/crate.pattern" ), stock::path_join ( game, "art/box.pattern" ) ) == os::file_error::NONE, "the file is moved and renamed" );
	workshop::journal_set ( bench.level.doc, bench.top, "health.amount", "6" );

	workshop::action_result applied = patterning_do ( bench, "pattern_apply", bench.top, "" );

	report.expect ( applied.fine && applied.message == "applied to art/box.pattern", applied.message.get ( ) );
	report.expect ( os::file_copy ( stock::path_join ( game, "art/box.pattern" ), stock::path_join ( game, "art/twin.pattern" ) ) == os::file_error::NONE && !patterning_do ( bench, "pattern_apply", bench.top, "" ).fine, "a plain copy of a pattern file is named as the trouble" );
	patterning_end ( bench );

}

void tests::patterning_shows_and_reverts_in_the_inspector ( check& report ) {

	shell_bench bench;
	workshop::shell& made = bench.made;
	workshop::project opened;
	stock::text root;
	stock::text file;
	stock::text why;

	if ( !report.expect ( content_bench ( root, file ) && workshop::project_open ( file, opened, why ), "a game folder is made" ) )
		return;

	shell_bench_start ( bench );
	bench.at.game = &opened;

	uint64_t one = workshop::journal_create ( bench.doc );

	workshop::journal_set ( bench.doc, one, "health.amount", "5" );
	shell_bench_open ( bench );
	workshop::shell_act ( made, workshop::action_line ( "pattern_make" ).entity ( "id", one ).text ( "path", "patterns/crate.pattern" ) );
	workshop::shell_act ( made, stock::writer ( ).add ( "selection_set ids=@" ).natural ( one ).take ( ).get ( ) );
	shell_frame_point ( made, 0.0f, 0.0f, false );
	shell_frame_point ( made, 0.0f, 0.0f, false );

	const gui::node* value = shell_node ( made, gui::node_kind::FIELD, "5.0" );
	float column = value ? value->x : 0.0f;
	bool raw = false;
	bool marked = false;

	for ( const gui::node& node : made.ui.nodes ) {

		raw = raw || node.words == "Pattern member";
		marked = marked || node.words == "Changed from the pattern; revert" || node.tip == "Changed from the pattern; revert";

	}

	report.expect ( shell_node ( made, gui::node_kind::TEXT, "Pattern" ) && shell_node ( made, gui::node_kind::TEXT, "crate" ) && !raw && !marked, "the Inspector names the pattern and marks nothing yet" );
	workshop::journal_set ( bench.doc, one, "health.amount", "9" );
	shell_frame_point ( made, 0.0f, 0.0f, false );
	shell_frame_point ( made, 0.0f, 0.0f, false );

	const gui::node* revert = nullptr;

	for ( const gui::node& node : made.ui.nodes )
		if ( node.words == "Changed from the pattern; revert" || node.tip == "Changed from the pattern; revert" )
			revert = &node;

	value = shell_node ( made, gui::node_kind::FIELD, "9.0" );

	if ( report.expect ( revert != nullptr, "a changed field is marked" ) ) {

		gui::node pressed = *revert;

		report.expect ( !value || column == 0.0f || value->x == column, "and its value stays in the column" );
		shell_frame_at ( made, &pressed, false );
		shell_frame_at ( made, &pressed, true );
		shell_frame_at ( made, &pressed, false );

		stock::text now = journal_text ( bench );

		report.expect ( now.find ( " health.amount 5" ) >= 0 && now.find ( " health.amount 9" ) < 0, "clicking the mark puts the pattern's value back" );

	}

	animation::shelf_close ( );
	os::folder_remove_tree ( root );

}

void tests::patterning_catches_up_with_changed_files ( check& report ) {

	patterning_bench bench;

	if ( !report.expect ( patterning_start ( bench ) && patterning_do ( bench, "pattern_make", bench.top, "path=patterns/crate.pattern" ).fine, "a crate becomes a pattern" ) )
		return;

	workshop::document& doc = bench.level.doc;
	stock::text file = stock::path_join ( stock::path_join ( bench.root, "Bench" ), "patterns/crate.pattern" );
	uint64_t second = workshop::actions_id ( patterning_do ( bench, "pattern_place", 0, "path=patterns/crate.pattern x=2" ).value.get ( ) );
	uint64_t third = workshop::actions_id ( patterning_do ( bench, "pattern_place", 0, "path=patterns/crate.pattern x=4" ).value.get ( ) );

	workshop::journal_set ( doc, third, "health.amount", "7" );

	int32_t steps = doc.steps.count ( );

	report.expect ( patterning_do ( bench, "pattern_refresh", 0, "" ).fine && doc.steps.count ( ) == steps, "copies that follow their pattern need no step" );

	stock::list < uint8_t > bytes;
	stock::text before = journal_text ( bench.level );

	os::file_load ( file, bytes );

	stock::text kept ( reinterpret_cast < const char* > ( bytes.data ( ) ), bytes.count ( ) );
	int32_t place = kept.find ( "health.amount 5" );

	if ( report.expect ( place >= 0, "the pattern's file holds its health" ) ) {

		stock::text changed = stock::writer ( ).add ( kept.part ( 0, place ) ).add ( "health.amount 6" ).add ( kept.part ( place + 15, kept.size ( ) - place - 15 ) ).take ( );

		os::file_save ( file, changed.get ( ), changed.size ( ) );
		report.expect ( patterning_do ( bench, "pattern_refresh", 0, "" ).fine && patterning_says ( bench, bench.top, "health.amount 6" ) && patterning_says ( bench, second, "health.amount 6" ) && patterning_says ( bench, second, "position.value 2.0 0.0 0.0" ), "copies take what changed in the file and stay where they are" );
		report.expect ( patterning_says ( bench, third, "health.amount 7" ) && doc.steps.count ( ) == steps + 1, "a changed copy keeps its own value, in one step" );
		report.expect ( workshop::journal_undo ( doc ) && journal_text ( bench.level ) == before, "which undo takes back" );

	}

	patterning_end ( bench );

}

void tests::patterning_reaches_the_playing_game ( check& report ) {

	patterning_bench bench;

	if ( !report.expect ( patterning_start ( bench ), "a game folder is made" ) )
		return;

	uint64_t crate = workshop::journal_create ( bench.level.doc );

	workshop::journal_set ( bench.level.doc, crate, "mesh_3d.shape", "0" );

	if ( !report.expect ( patterning_do ( bench, "pattern_make", crate, "path=patterns/crate.pattern" ).fine, "a crate becomes a pattern" ) )
		return;

	stock::text game = stock::path_join ( bench.root, "Bench" );
	stock::list < code::module_entry > none;
	world::world in;
	play::play_state play;

	world::world_start ( in );
	play::stocking_patterns ( in, game );

	bool started = play::play_start ( play, in, none );

	report.expect ( started && world::patterns_ready ( *play.in, "patterns/crate.pattern" ), started ? "a game that starts to play can place it" : play.problem.get ( ) );
	play::play_stop ( play );
	os::file_remove ( stock::path_join ( game, "patterns/crate.pattern" ) );
	play::stocking_patterns ( in, game );
	report.expect ( in.pattern_files.empty ( ), "and one whose file is gone cannot be placed the next time" );
	patterning_end ( bench );

}

void tests::patterning_tests ( suite& into ) {

	into.add ( "patterning_makes_places_and_undoes", patterning_makes_places_and_undoes );
	into.add ( "patterning_applies_and_reverts_changes", patterning_applies_and_reverts_changes );
	into.add ( "patterning_variants_follow_their_base", patterning_variants_follow_their_base );
	into.add ( "patterning_survives_renames_and_refuses_mistakes", patterning_survives_renames_and_refuses_mistakes );
	into.add ( "patterning_shows_and_reverts_in_the_inspector", patterning_shows_and_reverts_in_the_inspector );
	into.add ( "patterning_catches_up_with_changed_files", patterning_catches_up_with_changed_files );
	into.add ( "patterning_reaches_the_playing_game", patterning_reaches_the_playing_game );

}