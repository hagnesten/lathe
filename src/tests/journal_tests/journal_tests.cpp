#include "tests/journal_tests/journal_tests.h"
#include "world/links/hierarchy/hierarchy.h"

void tests::journal_bench_start ( journal_bench& bench ) {

	bench.types = scene_test_register ( bench.game );
	world::scenes_start ( bench.set, 31 );
	bench.scene = world::scenes_open ( bench.set, "level" );
	workshop::journal_open ( bench.doc, "level", bench.game, bench.set, bench.scene );

}

stock::text tests::journal_text ( const journal_bench& bench ) {

	stock::lines_writer out;

	world::scenes_save ( bench.game, bench.scene, out );

	return stock::text ( out.out.get ( ), out.out.size ( ) );

}

void tests::journal_undoes_and_redoes_every_change ( check& report ) {

	journal_bench bench;
	stock::list < stock::text > states;

	journal_bench_start ( bench );
	states.push ( journal_text ( bench ) );

	uint64_t root = workshop::journal_create ( bench.doc );

	states.push ( journal_text ( bench ) );

	uint64_t child = workshop::journal_create ( bench.doc );

	states.push ( journal_text ( bench ) );
	report.expect ( workshop::journal_set ( bench.doc, root, "health.amount", "2.5" ), bench.doc.problem.empty ( ) ? "a field is set" : bench.doc.problem.get ( ) );
	states.push ( journal_text ( bench ) );
	report.expect ( workshop::journal_add ( bench.doc, child, "label" ), "a component is added" );
	states.push ( journal_text ( bench ) );
	report.expect ( workshop::journal_set ( bench.doc, child, "label.name", "\"lid\"" ), "its text is set" );
	states.push ( journal_text ( bench ) );
	report.expect ( workshop::journal_move ( bench.doc, child, root, 0 ), "the child moves under the root" );
	states.push ( journal_text ( bench ) );
	report.expect ( workshop::journal_set ( bench.doc, child, "aim.target", stock::text ( stock::writer ( ).letter ( '@' ).natural ( root ).get ( ) ).get ( ) ), "a link is set by stable id" );
	states.push ( journal_text ( bench ) );
	report.expect ( workshop::journal_remove ( bench.doc, root, "health" ), "a component is removed" );
	states.push ( journal_text ( bench ) );
	report.expect ( workshop::journal_move ( bench.doc, child, 0, 0 ), "the child leaves its parent" );
	states.push ( journal_text ( bench ) );
	report.expect ( workshop::journal_destroy ( bench.doc, child ), "and is destroyed" );
	states.push ( journal_text ( bench ) );

	bool undone = bench.doc.at == states.count ( ) - 1;

	for ( int32_t i = bench.doc.at - 1; i >= 0; i-- ) {

		workshop::journal_undo ( bench.doc );
		undone = undone && journal_text ( bench ) == states [ i ].get ( );

	}

	report.expect ( undone && bench.doc.at == 0, "every undo lands on the state before its step, back to the empty scene" );

	bool redone = true;

	for ( int32_t i = 1; i < states.count ( ); i++ ) {

		workshop::journal_redo ( bench.doc );
		redone = redone && journal_text ( bench ) == states [ i ].get ( );

	}

	report.expect ( redone && !workshop::journal_redo ( bench.doc ), "every redo lands on the state after its step" );

	const world::entity* children = nullptr;

	workshop::journal_undo ( bench.doc );
	workshop::journal_undo ( bench.doc );
	report.expect ( world::hierarchy_children ( bench.game, world::scenes_find ( bench.game, root ), children ) == 1 && journal_text ( bench ) == states [ 8 ].get ( ), "undoing the destroy and the move brings the child back under its parent" );

	workshop::journal_undo ( bench.doc );
	workshop::journal_undo ( bench.doc );
	report.expect ( journal_text ( bench ) == states [ 6 ].get ( ) && !world::world_has ( bench.game, world::scenes_find ( bench.game, child ), bench.types.aim ), "undoing the link takes its component away again" );

}

void tests::journal_undoing_a_destroy_brings_back_the_links_to_it ( check& report ) {

	journal_bench bench;

	journal_bench_start ( bench );

	uint64_t aimed = workshop::journal_create ( bench.doc );
	uint64_t aiming = workshop::journal_create ( bench.doc );

	workshop::journal_set ( bench.doc, aiming, "aim.target", stock::writer ( ).letter ( '@' ).natural ( aimed ).take ( ).get ( ) );

	stock::text before = journal_text ( bench );

	report.expect ( workshop::journal_destroy ( bench.doc, aimed ), "an entity that another one aims at is destroyed" );

	stock::text after = journal_text ( bench );

	report.expect ( workshop::journal_undo ( bench.doc ) && journal_text ( bench ) == before, "undoing it gives the other its target back" );
	report.expect ( workshop::journal_redo ( bench.doc ) && journal_text ( bench ) == after, "and doing it again takes both away" );

}

void tests::journal_groups_a_drag_into_one_step ( check& report ) {

	journal_bench bench;

	journal_bench_start ( bench );

	uint64_t one = workshop::journal_create ( bench.doc );

	workshop::journal_set ( bench.doc, one, "health.amount", "1" );

	stock::text before = journal_text ( bench );
	int32_t steps = bench.doc.steps.count ( );

	workshop::journal_begin ( bench.doc, "Drag health", "tester" );

	for ( int32_t i = 2; i <= 10; i++ ) {

		stock::writer value;

		value.number ( i );
		workshop::journal_set ( bench.doc, one, "health.amount", value.get ( ) );

	}

	report.expect ( workshop::journal_end ( bench.doc ) && bench.doc.steps.count ( ) == steps + 1 && bench.doc.steps.back ( ).ops.count ( ) == 1, "nine changes in one transaction make one step with one change" );
	report.expect ( bench.doc.steps.back ( ).title == "Drag health" && bench.doc.steps.back ( ).actor == "tester", "the step keeps its title and who made it" );
	report.expect ( workshop::journal_undo ( bench.doc ) && journal_text ( bench ) == before.get ( ), "one undo takes the whole drag back" );

	workshop::journal_begin ( bench.doc, "Cancelled", "" );
	workshop::journal_set ( bench.doc, one, "health.amount", "99" );
	workshop::journal_cancel ( bench.doc );
	report.expect ( journal_text ( bench ) == before.get ( ) && bench.doc.steps.count ( ) == steps + 1, "a cancelled transaction leaves nothing behind" );

}

void tests::journal_tracks_the_saved_point ( check& report ) {

	journal_bench bench;

	journal_bench_start ( bench );
	report.expect ( !workshop::journal_dirty ( bench.doc ), "a new document is clean" );

	uint64_t one = workshop::journal_create ( bench.doc );

	report.expect ( workshop::journal_dirty ( bench.doc ), "a change makes it dirty" );
	workshop::journal_saved ( bench.doc );
	report.expect ( !workshop::journal_dirty ( bench.doc ), "saving makes it clean" );
	workshop::journal_set ( bench.doc, one, "health.amount", "3" );
	workshop::journal_undo ( bench.doc );
	report.expect ( !workshop::journal_dirty ( bench.doc ), "undoing back to the saved point is clean again" );
	workshop::journal_undo ( bench.doc );
	report.expect ( workshop::journal_dirty ( bench.doc ), "undoing past it is dirty" );
	workshop::journal_redo ( bench.doc );
	report.expect ( !workshop::journal_dirty ( bench.doc ), "redoing to it is clean" );
	workshop::journal_undo ( bench.doc );
	workshop::journal_create ( bench.doc );
	report.expect ( workshop::journal_dirty ( bench.doc ) && bench.doc.saved == JOURNAL_LOST && !workshop::journal_redo ( bench.doc ), "a new change after undoing past the save makes the saved state unreachable, and drops the redo" );

}

void tests::journal_refuses_bad_changes ( check& report ) {

	journal_bench bench;

	journal_bench_start ( bench );

	uint64_t one = workshop::journal_create ( bench.doc );
	uint64_t two = workshop::journal_create ( bench.doc );
	int32_t steps = bench.doc.steps.count ( );

	report.expect ( !workshop::journal_set ( bench.doc, one, "nothing.amount", "1" ) && !bench.doc.problem.empty ( ), "an unknown type is refused" );
	report.expect ( !workshop::journal_set ( bench.doc, one, "health.color", "1" ) && bench.doc.problem.find ( "field" ) >= 0, "an unknown field is refused with the reader's reason" );
	report.expect ( !workshop::journal_set ( bench.doc, one, "health.amount", "\"text\"" ), "a value of the wrong kind is refused" );
	report.expect ( !world::world_has ( bench.game, world::scenes_find ( bench.game, one ), bench.types.base.health ), "and a refused change leaves no component behind" );
	report.expect ( !workshop::journal_destroy ( bench.doc, 12345 ), "an unknown entity is refused" );
	report.expect ( workshop::journal_move ( bench.doc, two, one, 0 ) && !workshop::journal_move ( bench.doc, one, two, 0 ), "a move into one's own child is refused" );
	report.expect ( !workshop::journal_destroy ( bench.doc, one ), "an entity with children is not destroyed" );

	stock::writer child;

	child.letter ( '@' ).natural ( two );

	stock::text before = journal_text ( bench );
	const world::entity* children = nullptr;

	report.expect ( !workshop::journal_set ( bench.doc, one, "parent.entity", child.get ( ) ) && bench.doc.problem.find ( "loop" ) >= 0, "setting a parent to one's own child is refused too, by field" );
	report.expect ( !workshop::journal_set ( bench.doc, two, "parent.entity", child.get ( ) ) && bench.doc.problem.find ( "loop" ) >= 0, "and so is an entity made its own parent" );
	report.expect ( journal_text ( bench ) == before.get ( ) && !world::hierarchy_parent ( bench.game, world::scenes_find ( bench.game, one ) ).valid ( ) && world::hierarchy_children ( bench.game, world::scenes_find ( bench.game, one ), children ) == 1, "leaving the hierarchy as it was" );

	stock::writer smuggled;
	stock::writer named;

	smuggled.add ( "1\n" ).add ( child.get ( ) ).add ( " health.amount 5" );
	named.add ( "health.amount\n" ).add ( child.get ( ) ).add ( " health.amount 5\n" ).add ( child.get ( ) ).add ( " spot.where" );

	report.expect ( !workshop::journal_set ( bench.doc, one, "health.amount", smuggled.get ( ) ) && !workshop::journal_set ( bench.doc, one, named.get ( ), "1 2 3" ) && !workshop::journal_set ( bench.doc, one, "health.amount", "1\r2" ), "a value or a field name holding a line break is refused, so it cannot slip a second change past the step" );
	report.expect ( journal_text ( bench ) == before.get ( ), "and nothing of it is applied" );
	report.expect ( !workshop::journal_add ( bench.doc, one, "children" ) && !workshop::journal_remove ( bench.doc, two, "health" ), "built-in bookkeeping and missing components are refused" );
	report.same ( bench.doc.steps.count ( ), steps + 1, "only the good move was recorded" );

}

void tests::journal_tests ( suite& into ) {

	into.add ( "journal_undoes_and_redoes_every_change", journal_undoes_and_redoes_every_change );
	into.add ( "journal_undoing_a_destroy_brings_back_the_links_to_it", journal_undoing_a_destroy_brings_back_the_links_to_it );
	into.add ( "journal_groups_a_drag_into_one_step", journal_groups_a_drag_into_one_step );
	into.add ( "journal_tracks_the_saved_point", journal_tracks_the_saved_point );
	into.add ( "journal_refuses_bad_changes", journal_refuses_bad_changes );

}