#include "tests/shelving_tests/shelving_tests.h"
#include "tests/journal_tests/journal_tests.h"
#include "tests/shell_tests/shell_tests.h"
#include "workshop/views/states/states.h"
#include "os/files/folders/folders.h"
#include "stock/strings/writer/writer.h"

void tests::comparing_finds_added_removed_and_changed ( check& report ) {

	const char* was = "lathe scene 1\n@5 entity\n@5 health.amount 4\n@5 name.value \"Crate\"\n@7 entity\n@7 name.value \"Old\"\n@9 entity\n@9 player\n";
	const char* now = "lathe scene 1\n@5 entity\n@5 health.amount 9\n@5 name.value \"Crate\"\n@5 spot.x 1\n@8 entity\n@9 entity\n@9 player\n";
	stock::list < workshop::compared_entity > before;
	stock::list < workshop::compared_entity > after;
	stock::list < workshop::compared_difference > found;

	workshop::comparing_split ( was, stock::length ( was ), before );
	workshop::comparing_split ( now, stock::length ( now ), after );
	report.expect ( before.count ( ) == 3 && before [ 0 ].name == "Crate" && before [ 0 ].parts.count ( ) == 2 && before [ 2 ].parts.count ( ) == 1 && before [ 2 ].parts [ 0 ].type == "player", "a scene splits into entities, their names and their components, tags included" );

	workshop::comparing_scenes ( before, after, found );

	int32_t changed = -1;
	int32_t added = -1;
	int32_t removed = -1;
	int32_t made = -1;

	for ( int32_t i = 0; i < found.count ( ); i++ ) {

		if ( found [ i ].id == 5 && found [ i ].type == "health" && found [ i ].change == workshop::compared_change::CHANGED )
			changed = i;

		if ( found [ i ].id == 5 && found [ i ].type == "spot" && found [ i ].change == workshop::compared_change::ADDED )
			added = i;

		if ( found [ i ].id == 7 && found [ i ].type.empty ( ) && found [ i ].change == workshop::compared_change::REMOVED )
			removed = i;

		if ( found [ i ].id == 8 && found [ i ].change == workshop::compared_change::ADDED )
			made = i;

	}

	report.same ( found.count ( ), 4, "four differences, and nothing for the entity that stayed the same" );
	report.expect ( changed >= 0 && found [ changed ].before == "@5 health.amount 4\n" && found [ changed ].after == "@5 health.amount 9\n" && found [ changed ].name == "Crate", "a changed component carries its lines then and now" );
	report.expect ( added >= 0 && removed >= 0 && made >= 0, "a component added, an entity removed and one added are each named" );
	report.expect ( workshop::views_states_compact ( stock::text ( "@5 health.amount 4\n@5 spot.x 1\n" ) ) == "health.amount 4   spot.x 1", "lines are shown compactly without their ids" );

}

void tests::comparing_names_what_moved ( check& report ) {

	const char* was = "lathe scene 1\n@4 entity\n@4 name.value \"Floor\"\n@5 entity\n@5 name.value \"Wall\"\n@6 entity\n@7 entity\n@7 name.value \"Lamp\"\n@8 entity\n@8 parent.entity @4\n@8 parent.order 0\n";
	const char* now = "lathe scene 1\n@4 entity 2\n@4 name.value \"Floor\"\n@5 entity 3\n@5 name.value \"Wall\"\n@6 entity 4\n@7 entity 1\n@7 name.value \"Lamp\"\n@8 entity\n@8 parent.entity @4\n@8 parent.order 0\n";
	stock::list < workshop::compared_entity > before;
	stock::list < workshop::compared_entity > after;
	stock::list < workshop::compared_difference > found;

	workshop::comparing_split ( was, stock::length ( was ), before );
	workshop::comparing_split ( now, stock::length ( now ), after );
	workshop::comparing_scenes ( before, after, found );
	report.expect ( found.count ( ) == 1 && found [ 0 ].id == 7 && found [ 0 ].name == "Lamp" && found [ 0 ].type == "place" && found [ 0 ].change == workshop::compared_change::CHANGED, "one entity moved is the only one named, though every place has a new number" );
	report.expect ( found.count ( ) == 1 && found [ 0 ].before == "after @6" && found [ 0 ].after == "first", "with what it came after, by name or by id" );

	workshop::comparing_scenes ( after, before, found );
	report.expect ( found.count ( ) == 1 && found [ 0 ].before == "first" && found [ 0 ].after == "after @6", "and the other way round" );

	workshop::comparing_scenes ( before, before, found );
	report.expect ( found.empty ( ), "nothing moved when the places are the same" );

}

void tests::shelving_puts_places_back ( check& report ) {

	shell_bench bench;
	workshop::shell& made = bench.made;
	workshop::project game;
	stock::text root;

	if ( !report.expect ( os::folder_temp_make ( "shelving places", root ) == os::file_error::NONE, "a project folder is made" ) )
		return;

	game.folder = root;
	shell_bench_start ( bench );
	bench.at.game = &game;

	uint64_t first = workshop::journal_create ( bench.doc );

	workshop::journal_create ( bench.doc );

	uint64_t last = workshop::journal_create ( bench.doc );

	shell_bench_open ( bench );
	workshop::shell_act ( made, "state_save name=before" );

	stock::text kept = journal_text ( bench );

	workshop::shell_act ( made, stock::text ( stock::writer ( ).add ( "entity_reorder id=@" ).natural ( last ).add ( " beside=@" ).natural ( first ).get ( ) ).get ( ) );
	workshop::shell_act ( made, "state_compare name=before" );
	report.expect ( made.shelving.differences.count ( ) == 1 && made.shelving.differences [ 0 ].id == last, "a state shows the entity that moved since" );
	workshop::shell_act ( made, "state_restore name=before" );
	report.expect ( journal_text ( bench ) == kept.get ( ) && made.shelving.differences.empty ( ), "and restoring it puts every one back in its place" );
	os::folder_remove_tree ( root );

}

void tests::shelving_saves_compares_and_restores ( check& report ) {

	shell_bench bench;
	workshop::shell& made = bench.made;
	workshop::action_context& at = bench.at;
	workshop::action_registry& registry = bench.registry;
	workshop::project game;
	stock::text root;

	if ( !report.expect ( os::folder_temp_make ( "shelving", root ) == os::file_error::NONE, "a project folder is made" ) )
		return;

	game.folder = root;
	shell_bench_start ( bench );
	at.game = &game;

	uint64_t one = workshop::journal_create ( bench.doc );
	uint64_t two = workshop::journal_create ( bench.doc );

	workshop::journal_set ( bench.doc, one, "health.amount", "4" );
	workshop::journal_set ( bench.doc, two, "label.name", "\"the lid\"" );
	shell_bench_open ( bench );

	workshop::action_result saved = workshop::actions_command ( registry, *made.at, "state_save name=\"first try\"" );

	report.expect ( saved.fine, saved.message.get ( ) );

	stock::text kept = tests::journal_text ( bench );
	workshop::action_result listed = workshop::actions_command ( registry, *made.at, "state_list" );

	report.expect ( listed.fine && listed.value == "first try", "a saved state is listed by its name" );

	workshop::shell_act ( made, stock::text ( stock::writer ( ).add ( "field_set id=@" ).natural ( one ).add ( " field=health.amount values=9" ).get ( ) ).get ( ) );
	workshop::shell_act ( made, stock::text ( stock::writer ( ).add ( "entity_destroy id=@" ).natural ( two ).get ( ) ).get ( ) );
	workshop::shell_act ( made, "entity_create" );
	workshop::shell_act ( made, "state_compare name=\"first try\"" );
	report.same ( made.shelving.differences.count ( ), 3, "comparing finds the changed field, the destroyed entity and the new one" );

	int32_t steps = bench.doc.steps.count ( );

	workshop::shell_act ( made, "state_restore name=\"first try\"" );
	report.expect ( tests::journal_text ( bench ) == kept.get ( ) && bench.doc.steps.count ( ) == steps + 1, "restoring puts the whole scene back as one step, the destroyed entity with its own id" );
	report.expect ( made.shelving.differences.empty ( ), "and the comparison follows it" );

	workshop::shell_act ( made, "edit_undo" );
	report.expect ( !( tests::journal_text ( bench ) == kept.get ( ) ), "undo takes the restore back" );
	workshop::shell_act ( made, "edit_redo" );
	report.expect ( tests::journal_text ( bench ) == kept.get ( ), "and redo makes it again" );

	workshop::shell_act ( made, stock::text ( stock::writer ( ).add ( "field_set id=@" ).natural ( one ).add ( " field=health.amount values=7" ).get ( ) ).get ( ) );
	workshop::shell_act ( made, stock::text ( stock::writer ( ).add ( "field_set id=@" ).natural ( two ).add ( " field=label.name values=\"\\\"a new lid\\\"\"" ).get ( ) ).get ( ) );
	workshop::shell_act ( made, "state_restore name=\"first try\" components=health" );

	stock::text partly = tests::journal_text ( bench );

	report.expect ( partly.find ( "health.amount 4" ) >= 0 && partly.find ( "a new lid" ) >= 0, "with components named, only those are put back" );
	report.expect ( !workshop::actions_command ( registry, *made.at, "state_save name=bad/name" ).fine && !workshop::actions_command ( registry, *made.at, "state_restore name=nothing" ).fine && !workshop::actions_command ( registry, *made.at, "state_restore name=\"first try\" components=no_such" ).fine, "a bad name, a state that is not there and an unknown component are refused" );

	workshop::shell_act ( made, "state_delete name=\"first try\"" );
	listed = workshop::actions_command ( registry, *made.at, "state_list" );
	report.expect ( listed.fine && listed.value.empty ( ) && made.shelving.compared.empty ( ), "deleting a state forgets it and stops comparing with it" );

	workshop::project none;

	at.game = &none;
	report.expect ( !workshop::actions_command ( registry, at, "state_save name=x" ).fine, "without a project there is nowhere to keep states" );
	os::folder_remove_tree ( root );

}

void tests::shelving_view_lists_compares_and_restores ( check& report ) {

	shell_bench bench;
	workshop::shell& made = bench.made;
	workshop::action_context& at = bench.at;
	workshop::project game;
	stock::text root;

	if ( !report.expect ( os::folder_temp_make ( "shelving view", root ) == os::file_error::NONE, "a project folder is made" ) )
		return;

	game.folder = root;
	shell_bench_start ( bench );
	at.game = &game;

	uint64_t one = workshop::journal_create ( bench.doc );

	workshop::journal_set ( bench.doc, one, "health.amount", "4" );
	shell_bench_open ( bench );
	workshop::shell_act ( made, "view_show view=states" );
	workshop::shell_act ( made, "state_save name=before" );
	workshop::shell_act ( made, stock::text ( stock::writer ( ).add ( "field_set id=@" ).natural ( one ).add ( " field=health.amount values=9" ).get ( ) ).get ( ) );
	shell_frame_point ( made, 0.0f, 0.0f, false );
	shell_frame_point ( made, 0.0f, 0.0f, false );
	report.expect ( shell_node ( made, gui::node_kind::TEXT, "before" ), "the States view lists the state" );
	workshop::shell_act ( made, "state_compare name=before" );
	shell_frame_point ( made, 0.0f, 0.0f, false );
	shell_frame_point ( made, 0.0f, 0.0f, false );

	bool named = false;
	bool changed = false;
	const gui::node* restore = nullptr;

	for ( const gui::node& node : made.ui.nodes ) {

		named = named || node.words == "Compared with before: 1 difference";
		changed = changed || node.words == "Changed";

		if ( node.tip == "Restore the scene to this state" || node.words == "Restore the scene to this state" )
			restore = &node;

	}

	report.expect ( named && changed, "and the change since, under the state it is compared with" );

	if ( !report.expect ( restore != nullptr, "each state has a restore button" ) ) {

		os::folder_remove_tree ( root );

		return;

	}

	gui::node pressed = *restore;

	shell_frame_at ( made, &pressed, false );
	shell_frame_at ( made, &pressed, true );
	shell_frame_at ( made, &pressed, false );
	report.expect ( tests::journal_text ( bench ).find ( "health.amount 4" ) >= 0 && made.shelving.differences.empty ( ), "clicking it restores the scene" );
	os::folder_remove_tree ( root );

}

void tests::shelving_tests ( suite& into ) {

	into.add ( "comparing_finds_added_removed_and_changed", comparing_finds_added_removed_and_changed );
	into.add ( "comparing_names_what_moved", comparing_names_what_moved );
	into.add ( "shelving_puts_places_back", shelving_puts_places_back );
	into.add ( "shelving_saves_compares_and_restores", shelving_saves_compares_and_restores );
	into.add ( "shelving_view_lists_compares_and_restores", shelving_view_lists_compares_and_restores );

}