#include "tests/items_tests/items_tests.h"
#include "tests/kept_tests/kept_tests.h"
#include "tests/shell_tests/shell_tests.h"
#include "stock/strings/writer/writer.h"

bool tests::items_line ( const shell_bench& bench, const char* line ) {

	return journal_text ( bench ).find ( stock::writer ( ).add ( line ).letter ( '\n' ).get ( ) ) >= 0;

}

int32_t tests::items_count ( const workshop::shell& made, gui::node_kind kind, const char* tip ) {

	int32_t count = 0;

	for ( const gui::node& one : made.ui.nodes )
		count += one.kind == kind && ( one.words == tip || one.tip == tip ) ? 1 : 0;

	return count;

}

const gui::node* tests::items_words ( const workshop::shell& made, const char* words, float beyond ) {

	for ( const gui::node& one : made.ui.nodes )
		if ( one.words == words && one.x > beyond )
			return &one;

	return nullptr;

}

void tests::items_change_by_actions ( check& report ) {

	shell_bench bench;

	shell_bench_start ( bench );
	kept_type ( bench.game );

	uint64_t one = workshop::journal_create ( bench.doc );
	uint64_t other = workshop::journal_create ( bench.doc );

	workshop::journal_set ( bench.doc, one, "game::route.steps", "1 2 3" );
	workshop::journal_set ( bench.doc, one, "game::route.corners", "1 2 3" );
	workshop::journal_set ( bench.doc, other, "game::route.steps", "9" );
	bench.at.selection.push ( one );

	const char* good [ 7 ] = { "list_add field=game::route.steps", "list_add field=game::route.steps place=0 values=7", "list_remove field=game::route.steps from=1", "list_move field=game::route.steps from=0 place=3", "field_set field=game::route.steps.1 values=-5 id=@", "list_add field=game::route.corners place=0", "list_add field=game::route.friends" };
	const char* after [ 7 ] = { "game::route.steps 1 2 3 3", "game::route.steps 7 1 2 3 3", "game::route.steps 7 2 3 3", "game::route.steps 2 3 3 7", "game::route.steps 2 -5 3 7", "game::route.corners 0.0 0.0 0.0 1.0 2.0 3.0", "game::route.friends none" };

	for ( int32_t i = 0; i < 7; i++ ) {

		int32_t steps = bench.doc.at;
		stock::writer line;

		line.add ( good [ i ] );

		if ( i == 4 )
			line.natural ( one );

		workshop::action_result said = workshop::actions_command ( bench.registry, bench.at, line.get ( ) );

		report.expect ( said.fine && items_line ( bench, stock::writer ( ).letter ( '@' ).natural ( one ).letter ( ' ' ).add ( after [ i ] ).get ( ) ), stock::writer ( ).add ( good [ i ] ).add ( ": " ).add ( said.message ).get ( ) );
		report.same ( bench.doc.at, steps + 1, "each change is one step" );

	}

	stock::text before = journal_text ( bench );
	const char* bad [ 7 ] = { "list_remove field=game::route.steps from=4", "list_move field=game::route.steps from=0 place=4", "list_add field=game::route.steps place=9", "list_add field=game::route.steps values=2.5", "list_add field=game::route.packed", "list_add field=health.amount", "list_remove field=game::route.nothing from=0" };

	for ( const char* line : bad )
		report.expect ( !workshop::actions_command ( bench.registry, bench.at, line ).fine && journal_text ( bench ) == before, line );

	report.expect ( !workshop::journal_set ( bench.doc, one, "game::route.steps.4", "1" ) && journal_text ( bench ) == before, "an item past the end is not made by setting it" );
	bench.at.selection.push ( other );
	report.expect ( workshop::actions_command ( bench.registry, bench.at, "list_add field=game::route.steps place=0 values=4" ).fine && items_line ( bench, stock::writer ( ).letter ( '@' ).natural ( one ).add ( " game::route.steps 4 2 -5 3 7" ).get ( ) ) && items_line ( bench, stock::writer ( ).letter ( '@' ).natural ( other ).add ( " game::route.steps 4 9" ).get ( ) ), "every selected entity gets the item" );
	workshop::journal_undo ( bench.doc );
	report.expect ( journal_text ( bench ) == before, "and one undo takes it from all of them" );

}

void tests::items_are_edited_in_the_inspector ( check& report ) {

	shell_bench bench;
	workshop::shell& made = bench.made;

	shell_bench_start ( bench );
	kept_type ( bench.game );

	uint64_t one = workshop::journal_create ( bench.doc );

	workshop::journal_set ( bench.doc, one, "game::route.steps", "11 22 33" );
	shell_bench_open ( bench );
	made.selected = one;
	shell_frame_point ( made, 0.0f, 0.0f, false );
	shell_frame_point ( made, 0.0f, 0.0f, false );
	report.expect ( shell_node ( made, gui::node_kind::TEXT, "3 items" ) && !shell_field ( made, "22" ), "a list starts closed and says how many items it has" );

	gui::node name;
	gui::node field;
	stock::text id = stock::writer ( ).letter ( '@' ).natural ( one ).take ( );

	if ( !shell_take ( report, shell_node ( made, gui::node_kind::TEXT, "Steps" ), "the list's name", name ) )
		return;

	shell_frame_at ( made, &name, false );
	shell_frame_at ( made, &name, true );
	shell_frame_at ( made, &name, false );
	shell_frame_point ( made, 0.0f, 0.0f, false );

	if ( !shell_take ( report, shell_field ( made, "22" ), "the second item after a click on the name", field ) )
		return;

	report.same ( items_count ( made, gui::node_kind::BUTTON, "Remove item" ), 3, "each item can be removed" );
	shell_frame_at ( made, &field, false );
	shell_frame_at ( made, &field, true );
	shell_frame_at ( made, &field, false );

	for ( int32_t i = 0; i < 2; i++ ) {

		made.ui.keys.backspace = true;
		shell_frame_at ( made, &field, false );

	}

	made.ui.keys.typed = stock::text ( "45" );
	shell_frame_at ( made, &field, false );
	made.ui.keys.enter = true;
	shell_frame_at ( made, &field, false );
	report.expect ( items_line ( bench, stock::writer ( ).add ( id ).add ( " game::route.steps 11 45 33" ).get ( ) ), "typing changes one item" );

	shell_frame_point ( made, 0.0f, 0.0f, false );
	shell_click ( made, gui::node_kind::BUTTON, "Remove item" );
	report.expect ( items_line ( bench, stock::writer ( ).add ( id ).add ( " game::route.steps 45 33" ).get ( ) ), "the first cross removes the first item" );
	workshop::shell_act ( made, "edit_undo" );
	shell_frame_point ( made, 0.0f, 0.0f, false );
	shell_frame_point ( made, 0.0f, 0.0f, false );

	gui::node first;
	gui::node last;

	if ( !shell_take ( report, items_words ( made, "0", name.x - 40.0f ), "the first item's number", first ) || !shell_take ( report, items_words ( made, "2", name.x - 40.0f ), "the last item's number", last ) )
		return;

	float x = first.x + 4.0f;
	float from = first.y + first.height * 0.5f;
	float to = last.y + last.height - 2.0f;
	int32_t steps = bench.doc.at;

	shell_frame_point ( made, x, from, false );
	shell_frame_point ( made, x, from, false );
	shell_frame_point ( made, x, from, true );
	shell_frame_point ( made, x, from + 2.0f, true );
	report.expect ( !made.item_dragging.moving, "a small slip is not a drag" );
	shell_frame_point ( made, x, to, true );
	shell_frame_point ( made, x, to, true );

	const gui::node* line = nullptr;

	for ( const gui::node& node : made.ui.nodes )
		if ( node.height == 2.0f && node.fill == gui::tone::ACCENT && node.width > 100.0f )
			line = &node;

	report.expect ( line && line->y > last.y + last.height * 0.5f, "a line shows where the item will land" );
	shell_frame_point ( made, x, to, false );
	report.expect ( items_line ( bench, stock::writer ( ).add ( id ).add ( " game::route.steps 45 33 11" ).get ( ) ) && bench.doc.at == steps + 1, "dropping it moves it, as one step" );
	shell_frame_point ( made, x, from, false );
	shell_frame_point ( made, x, from, true );
	shell_frame_point ( made, x, to, true );
	made.ui.keys.escape = true;
	shell_frame_point ( made, x, to, true );
	shell_frame_point ( made, x, to, false );
	report.expect ( bench.doc.at == steps + 1, "Escape lets go of it" );

	shell_frame_point ( made, 0.0f, 0.0f, false );
	shell_click ( made, gui::node_kind::BUTTON, "Add item" );
	shell_frame_point ( made, 0.0f, 0.0f, false );
	report.expect ( items_line ( bench, stock::writer ( ).add ( id ).add ( " game::route.corners 0.0 0.0 0.0" ).get ( ) ) || items_line ( bench, stock::writer ( ).add ( id ).add ( " game::route.steps 45 33 11 11" ).get ( ) ), "Add item puts one at the end" );

}

void tests::items_come_in_pages ( check& report ) {

	shell_bench bench;
	workshop::shell& made = bench.made;
	stock::writer many;

	shell_bench_start ( bench );
	kept_type ( bench.game );

	uint64_t one = workshop::journal_create ( bench.doc );

	for ( int32_t i = 0; i < 250; i++ )
		many.letter ( ' ' ).number ( 1000 + i );

	workshop::journal_set ( bench.doc, one, "game::route.steps", many.get ( ) + 1 );
	shell_bench_open ( bench );
	made.selected = one;
	made.opened_lists.push ( stock::text ( "game::route.steps" ) );
	shell_frame_point ( made, 0.0f, 0.0f, false );
	shell_frame_point ( made, 0.0f, 0.0f, false );
	report.expect ( shell_node ( made, gui::node_kind::TEXT, "0 to 99 of 250" ) && shell_field ( made, "1099" ) && !shell_field ( made, "1100" ), "a long list shows its first hundred" );
	shell_click ( made, gui::node_kind::BUTTON, "Next" );
	shell_click ( made, gui::node_kind::BUTTON, "Next" );
	shell_click ( made, gui::node_kind::BUTTON, "Next" );
	shell_frame_point ( made, 0.0f, 0.0f, false );
	report.expect ( shell_node ( made, gui::node_kind::TEXT, "200 to 249 of 250" ) && shell_field ( made, "1249" ) && !shell_field ( made, "1199" ), "the last page has the rest" );
	workshop::journal_set ( bench.doc, one, "game::route.steps", "5" );
	shell_frame_point ( made, 0.0f, 0.0f, false );
	report.expect ( shell_field ( made, "5" ) != nullptr, "a list that became short shows from its start" );

}

void tests::items_tests ( suite& into ) {

	into.add ( "items_change_by_actions", items_change_by_actions );
	into.add ( "items_are_edited_in_the_inspector", items_are_edited_in_the_inspector );
	into.add ( "items_come_in_pages", items_come_in_pages );

}