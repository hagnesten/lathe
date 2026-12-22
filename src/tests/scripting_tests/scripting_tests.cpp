#include "tests/scripting_tests/scripting_tests.h"
#include "os/files/files/files.h"
#include "os/files/folders/folders.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

workshop::action_result tests::scripting_try ( workshop::action_registry& registry, workshop::action_context& at, const stock::text& folder, const char* name, const char* letters ) {

	stock::text path = stock::path_join ( folder, name );

	os::file_replace ( path, letters, stock::length ( letters ) );

	return workshop::actions_command ( registry, at, stock::text ( stock::writer ( ).add ( "script_run path=" ).add ( workshop::actions_quoted ( path ) ).get ( ) ).get ( ) );

}

void tests::scripting_reads_lines_and_kept_names ( check& report ) {

	stock::list < workshop::script_line > lines;
	workshop::script_names known;
	stock::text why;
	stock::text filled;
	const char* good = "# a comment\r\n\r\n  crate = entity_create\r\nentity_rename id=$crate name=\"a = b\"";
	const char* bad = "entity_create\nCrate = entity_create";
	const char* open = "entity_create\n\nentity_rename name=\"never closed";

	bool read = workshop::scripting_read ( good, stock::length ( good ), lines, why );

	if ( report.expect ( read && lines.count ( ) == 2, "comments and empty lines are skipped, with either line ending" ) ) {

		report.expect ( lines [ 0 ].number == 3 && lines [ 0 ].keeps == "crate" && lines [ 0 ].action == "entity_create", "a line can keep its answer under a name" );
		report.expect ( lines [ 1 ].number == 4 && lines [ 1 ].keeps.empty ( ) && lines [ 1 ].given.values.count ( ) == 2 && lines [ 1 ].given.values [ 1 ] == "a = b", "an equals sign inside a value keeps nothing" );

	}

	report.expect ( !workshop::scripting_read ( bad, stock::length ( bad ), lines, why ) && why.starts ( "line 2: " ), "a kept name with a capital is refused at its line" );
	report.expect ( !workshop::scripting_read ( open, stock::length ( open ), lines, why ) && why.starts ( "line 3: " ), "and so is a quote that is never closed" );

	workshop::scripting_keep ( known, stock::text ( "crate" ), stock::text ( "@5" ) );
	workshop::scripting_keep ( known, stock::text ( "crate_two" ), stock::text ( "@7" ) );
	workshop::scripting_keep ( known, stock::text ( "crate" ), stock::text ( "@6" ) );
	report.expect ( workshop::scripting_fill ( known, stock::text ( "$crate,$crate_two for $$3" ), filled, why ) && filled == "@6,@7 for $3", "kept names are filled in whole, the newest answer wins, and two dollar signs are one" );
	report.expect ( !workshop::scripting_fill ( known, stock::text ( "$lid" ), filled, why ) && why.find ( "$lid" ) >= 0, "a name nothing was kept under is refused" );

}

void tests::scripting_runs_edits_as_one_step ( check& report ) {

	journal_bench bench;
	workshop::action_registry registry;
	workshop::action_context at;
	stock::text folder;

	if ( !report.expect ( os::folder_temp_make ( "lathe-scripting", folder ) == os::file_error::NONE, "a temporary folder is made" ) )
		return;

	journal_bench_start ( bench );
	workshop::actions_builtin ( registry );
	at.doc = &bench.doc;
	at.registry = &registry;
	at.actor = stock::text ( "Claude Code" );

	stock::text before = journal_text ( bench );
	workshop::action_result done = scripting_try ( registry, at, folder, "crates.steps", "crate = entity_create\nfield_set id=$crate field=health.amount values=4\nlid = entity_create parent=$crate\nfield_set id=$lid field=label.name values=\"\\\"the lid\\\"\"\n" );

	report.expect ( done.fine && done.message == "ran 4 actions", done.message.get ( ) );
	report.expect ( journal_text ( bench ).find ( "label.name \"the lid\"" ) >= 0 && journal_text ( bench ).find ( "health.amount 4" ) >= 0, "later lines work on what earlier ones made" );
	report.expect ( bench.doc.steps.count ( ) == 1 && bench.doc.steps [ 0 ].title == "Run crates.steps" && bench.doc.steps [ 0 ].actor == "Claude Code", "the whole script is one step, named after its file and who ran it" );
	report.expect ( workshop::actions_command ( registry, at, "edit_undo" ).fine && journal_text ( bench ) == before.get ( ), "one undo takes all of it back" );
	os::folder_remove_tree ( folder );

}

void tests::scripting_takes_back_a_refused_step ( check& report ) {

	journal_bench bench;
	workshop::action_registry registry;
	workshop::action_context at;
	stock::text folder;

	if ( !report.expect ( os::folder_temp_make ( "lathe-scripting", folder ) == os::file_error::NONE, "a temporary folder is made" ) )
		return;

	journal_bench_start ( bench );
	workshop::actions_builtin ( registry );
	at.doc = &bench.doc;
	at.registry = &registry;

	stock::text before = journal_text ( bench );
	workshop::action_result refused = scripting_try ( registry, at, folder, "bad.steps", "crate = entity_create\n\nfield_set id=$crate field=health.nothing values=4\n" );

	report.expect ( !refused.fine && refused.message.starts ( "line 3: field_set: " ), refused.message.get ( ) );
	report.expect ( journal_text ( bench ) == before.get ( ) && bench.doc.steps.empty ( ) && !bench.doc.open, "a refused line takes the script's edits back and leaves no step" );

	workshop::action_result unknown = scripting_try ( registry, at, folder, "typo.steps", "entity_create\nentity_creat\n" );

	report.expect ( !unknown.fine && unknown.message == "line 2: there is no action named entity_creat" && journal_text ( bench ) == before.get ( ), "a misspelled action is found before anything runs" );

	stock::text itself = stock::path_join ( folder, "loop.steps" );
	workshop::action_result looped = scripting_try ( registry, at, folder, "loop.steps", stock::text ( stock::writer ( ).add ( "script_run path=" ).add ( workshop::actions_quoted ( itself ) ).get ( ) ).get ( ) );

	report.expect ( !looped.fine && looped.message.find ( "too deep" ) >= 0 && at.scripts == 0, "a script that runs itself is stopped" );
	report.expect ( !workshop::actions_command ( registry, at, "script_run path=nowhere.steps" ).fine && !workshop::actions_command ( registry, at, "script_pick" ).fine, "a missing file is refused, and picking one needs a window" );
	os::folder_remove_tree ( folder );

}

void tests::scripting_closes_the_step_before_other_actions ( check& report ) {

	journal_bench bench;
	workshop::action_registry registry;
	workshop::action_context at;
	stock::text folder;

	if ( !report.expect ( os::folder_temp_make ( "lathe-scripting", folder ) == os::file_error::NONE, "a temporary folder is made" ) )
		return;

	journal_bench_start ( bench );
	workshop::actions_builtin ( registry );
	at.doc = &bench.doc;
	at.registry = &registry;

	workshop::action_result undone = scripting_try ( registry, at, folder, "undo.steps", "entity_create\nedit_undo\nentity_create\nentity_create\n" );

	report.expect ( undone.fine && bench.doc.steps.count ( ) == 1, "an undo inside a script takes back the edits before it, and the ones after are their own step" );

	stock::text kept = journal_text ( bench );
	workshop::action_result outer = scripting_try ( registry, at, folder, "outer.steps", stock::text ( stock::writer ( ).add ( "entity_create\nscript_run path=" ).add ( workshop::actions_quoted ( stock::path_join ( folder, "undo.steps" ) ) ).add ( "\nentity_create\n" ).get ( ) ).get ( ) );

	report.expect ( outer.fine && !bench.doc.open && !( journal_text ( bench ) == kept.get ( ) ), outer.message.get ( ) );
	workshop::journal_begin ( bench.doc, "Drag", "" );

	workshop::action_result held = scripting_try ( registry, at, folder, "held.steps", "entity_create\n" );

	report.expect ( held.fine && bench.doc.open, "a script run while the editor holds a step joins it" );
	workshop::journal_cancel ( bench.doc );
	os::folder_remove_tree ( folder );

}

void tests::scripting_tests ( suite& into ) {

	into.add ( "scripting_closes_the_step_before_other_actions", scripting_closes_the_step_before_other_actions );
	into.add ( "scripting_reads_lines_and_kept_names", scripting_reads_lines_and_kept_names );
	into.add ( "scripting_runs_edits_as_one_step", scripting_runs_edits_as_one_step );
	into.add ( "scripting_takes_back_a_refused_step", scripting_takes_back_a_refused_step );

}