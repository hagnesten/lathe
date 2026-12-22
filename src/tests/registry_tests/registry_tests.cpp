#include "tests/registry_tests/registry_tests.h"
#include "workshop/calling/calling.h"
#include "stock/strings/writer/writer.h"

void tests::registry_runs_commands_as_steps ( check& report ) {

	journal_bench bench;
	workshop::action_registry registry;
	workshop::action_context at;

	journal_bench_start ( bench );
	workshop::actions_builtin ( registry );
	at.doc = &bench.doc;
	at.actor = stock::text ( "Claude Code" );

	workshop::action_result made = workshop::actions_command ( registry, at, "entity_create" );
	uint64_t root = workshop::actions_id ( made.value.get ( ) );

	report.expect ( made.fine && root != 0 && workshop::journal_entity ( bench.doc, root ).valid ( ), made.message.empty ( ) ? "a command creates an entity and returns its id" : made.message.get ( ) );

	stock::writer line;

	line.add ( "field_set id=" ).add ( made.value ).add ( " field=health.amount values=4" );

	workshop::action_result set = workshop::actions_command ( registry, at, line.get ( ) );

	report.expect ( set.fine, set.message.empty ( ) ? "a field is set from a command" : set.message.get ( ) );

	stock::writer under;

	under.add ( "entity_create parent=" ).add ( made.value );

	workshop::action_result child = workshop::actions_command ( registry, at, under.get ( ) );
	uint64_t lower = workshop::actions_id ( child.value.get ( ) );
	stock::writer named;

	named.add ( "field_set id=@" ).natural ( lower ).add ( " field=label.name values=\"\\\"the lid\\\"\"" );

	workshop::action_result label = workshop::actions_command ( registry, at, named.get ( ) );

	report.expect ( child.fine && label.fine, label.message.empty ( ) ? "a child is made under the entity and named with quoted text" : label.message.get ( ) );
	report.expect ( journal_text ( bench ).find ( "label.name \"the lid\"" ) >= 0, "the quoted value arrives whole" );
	report.same ( bench.doc.steps.count ( ), 4, "each command is one step, even one that creates and moves" );
	report.expect ( bench.doc.steps [ 0 ].title == "Create entity" && bench.doc.steps [ 1 ].title == "Set field" && bench.doc.steps [ 0 ].actor == "Claude Code", "steps are titled after their action and remember who ran it" );

	stock::text before = journal_text ( bench );

	report.expect ( workshop::actions_command ( registry, at, "edit_undo" ).fine && journal_text ( bench ).find ( "the lid" ) < 0, "undo is an action too" );
	report.expect ( workshop::actions_command ( registry, at, "edit_redo" ).fine && journal_text ( bench ) == before.get ( ), "and so is redo" );
	report.same ( bench.doc.steps.count ( ), 4, "undo and redo add no steps of their own" );

	workshop::action_values given;

	given.names.push ( stock::text ( "id" ) );
	given.values.push ( child.value );
	report.expect ( workshop::actions_run ( registry, at, "lathe_entity_destroy", given ).fine && !workshop::journal_entity ( bench.doc, lower ).valid ( ), "an action runs by its tool name with given values" );

}

void tests::registry_refuses_what_it_cannot_run ( check& report ) {

	journal_bench bench;
	workshop::action_registry registry;
	workshop::action_context at;
	workshop::action_context nowhere;

	journal_bench_start ( bench );
	workshop::actions_builtin ( registry );
	at.doc = &bench.doc;

	auto refused = [ & ] ( workshop::action_context& where, const char* line, const char* says ) {

		workshop::action_result result = workshop::actions_command ( registry, where, line );

		return !result.fine && result.message.find ( says ) >= 0;

	};

	report.expect ( refused ( at, "entity_launch", "no action named" ), "an unknown action" );
	report.expect ( refused ( at, "entity_destroy", "needs id" ), "a missing argument" );
	report.expect ( refused ( at, "entity_destroy id=\"\"", "needs id" ), "a required argument given empty" );
	report.expect ( refused ( at, "entity_create colour=red", "no argument named colour" ), "an unknown argument" );
	report.expect ( refused ( at, "entity_destroy id=abc", "cannot take" ), "an id that is not one" );
	report.expect ( refused ( at, "entity_move id=@5 order=-1", "cannot take" ), "a number below its least" );
	report.expect ( refused ( at, "field_set id=@5 field=x values=\"open", "never closed" ), "a quote never closed" );
	report.expect ( refused ( at, "entity_create =5", "name=value" ), "an argument without a name" );
	report.expect ( refused ( nowhere, "entity_create", "open scene" ), "an action that needs a scene, with none open" );
	report.expect ( refused ( at, "entity_destroy id=@777", "no entity" ), "a run that fails says why" );
	report.expect ( refused ( at, "edit_undo", "nothing to undo" ), "undo with nothing done" );
	report.same ( bench.doc.steps.count ( ), 0, "and nothing refused leaves a step" );

	workshop::action_definition twice;
	stock::text why;

	twice.name = stock::text ( "entity_create" );
	twice.title = stock::text ( "Again" );
	twice.run = workshop::actions_entity_create;
	report.expect ( !workshop::actions_register ( registry, twice, why ) && why.find ( "already" ) >= 0, "a name registered twice is refused" );
	twice.name = stock::text ( "Bad-Name" );
	report.expect ( !workshop::actions_register ( registry, twice, why ), "a name with capitals or dashes is refused" );

}

void tests::registry_describes_tools_for_mcp ( check& report ) {

	workshop::action_registry registry;
	stock::json_writer out;
	stock::json_document read;

	workshop::actions_builtin ( registry );
	workshop::actions_tools ( registry, out );

	bool parsed = stock::json_read ( out.out.get ( ), out.out.size ( ), read );
	int32_t count = 0;
	int32_t field_set = -1;

	while ( parsed && stock::json_item ( read, 0, count ) >= 0 ) {

		int32_t item = stock::json_item ( read, 0, count );
		const char* name = stock::json_text_of ( read, stock::json_member ( read, item, "name" ) );

		if ( name && stock::text ( name ) == "lathe_field_set" )
			field_set = item;

		count++;

	}

	report.expect ( parsed && count == registry.actions.count ( ), "every action is a tool in one JSON list" );

	if ( !report.expect ( field_set >= 0, "field_set is the tool lathe_field_set" ) )
		return;

	int32_t schema = stock::json_member ( read, field_set, "inputSchema" );
	int32_t properties = stock::json_member ( read, schema, "properties" );
	int32_t required = stock::json_member ( read, schema, "required" );
	int32_t id = stock::json_member ( read, properties, "id" );
	const char* kind = stock::json_text_of ( read, stock::json_member ( read, id, "type" ) );
	const char* first = stock::json_text_of ( read, stock::json_item ( read, required, 0 ) );

	report.expect ( kind && stock::text ( kind ) == "string" && stock::json_member ( read, id, "pattern" ) >= 0 && stock::json_member ( read, id, "description" ) >= 0, "an entity argument is a string with a pattern and a description" );
	report.expect ( first && stock::text ( first ) == "id" && stock::json_item ( read, required, 2 ) >= 0, "and the required arguments are listed" );
	report.expect ( stock::json_text_of ( read, stock::json_member ( read, field_set, "description" ) ) != nullptr, "each tool says what it does" );

}

void tests::registry_finds_actions ( check& report ) {

	journal_bench bench;
	workshop::action_registry registry;
	workshop::action_context at;
	workshop::action_context nowhere;
	stock::list < const workshop::action_definition* > found;

	journal_bench_start ( bench );
	workshop::actions_builtin ( registry );
	at.doc = &bench.doc;

	report.expect ( workshop::actions_search ( registry, at, "Undo", true, found ) >= 1 && found [ 0 ]->name == "edit_undo", "the finder matches titles whatever the case, before keywords" );
	report.expect ( workshop::actions_search ( registry, at, "delete", true, found ) >= 1 && found [ 0 ]->name == "entity_destroy", "and keywords" );
	report.expect ( workshop::actions_search ( registry, at, "", true, found ) == ACTION_FOUND_MOST, "with nothing typed it lists everything that can run here; shipping needs a project, playing a place to play and arranging views a window" );
	int32_t offered = workshop::actions_search ( registry, nowhere, "", true, found );
	int32_t known = 0;

	for ( int32_t i = 0; i < found.count ( ); i++ )
		known += found [ i ]->name == "shortcut_set" || found [ i ]->name == "shortcut_reset" || found [ i ]->name == "code_open" || found [ i ]->name == "script_run" || found [ i ]->name == "program_set" || found [ i ]->name == "scene_templates" || found [ i ]->name.starts ( "tutorial_" ) ? 1 : 0;

	report.expect ( offered == 10 && known == 10 && workshop::actions_search ( registry, nowhere, "", false, found ) == ACTION_FOUND_MOST, "with no scene open, only the shortcuts, opening code, running a script, picking editing programs, listing scene templates and the tutorials are offered, and a search lists at most 32" );
	report.expect ( workshop::actions_find ( registry, "entity_create" ) && workshop::actions_find ( registry, "entity_create" )->menu == "Entity/Create" && workshop::actions_find ( registry, "edit_undo" )->shortcut == "Ctrl+Z", "each action carries its menu place and shortcut" );

}

void tests::registry_builds_actions_from_rows ( check& report ) {

	workshop::action_registry registry;
	bool told = true;

	workshop::actions_builtin ( registry );

	for ( const workshop::action_definition& one : registry.actions )
		told = told && !one.description.empty ( );

	report.expect ( registry.fault.empty ( ), registry.fault.empty ( ) ? "every built-in action registers" : registry.fault.get ( ) );
	report.expect ( told, "and says what it does" );

	workshop::action_registry made;
	const workshop::action_row rows [ ] = {
		{
			.name = "lamp_set",
			.title = "Set lamp",
			.shortcut = "Ctrl+L",
			.needs = ACTION_NEEDS_DOCUMENT,
			.journaled = false,
			.run = workshop::actions_edit_undo,
			.arguments = {
				{ .name = "level", .kind = workshop::argument_kind::NUMBER, .required = true, .least = 0.0, .most = 2.0 },
				{ .name = "side", .kind = workshop::argument_kind::CHOICE, .fallback = "left", .choices = "left right" }
			}
		},
		{ .name = "lamp_clear", .title = "Clear lamp", .run = workshop::actions_edit_redo },
		{ .name = "lamp_set", .title = "Again", .run = workshop::actions_edit_redo },
		{ .name = "Lamp", .title = "Bad name", .run = workshop::actions_edit_redo }
	};

	workshop::actions_rows ( made, rows );

	const workshop::action_definition* set = workshop::actions_find ( made, "lamp_set" );
	const workshop::action_definition* cleared = workshop::actions_find ( made, "lamp_clear" );

	if ( !report.expect ( made.actions.count ( ) == 2 && set && cleared, "rows with a name taken or not allowed are left out" ) )
		return;

	report.expect ( made.fault == "lamp_set: an action named lamp_set is already registered", "and the first one refused is named with its reason" );
	report.expect ( set->title == "Set lamp" && set->standard == "Ctrl+L" && set->arguments.count ( ) == 2 && set->arguments [ 0 ].most == 2.0 && set->arguments [ 1 ].fallback == "left", "a row fills the action and its arguments" );
	report.expect ( set->arguments [ 1 ].choices.count ( ) == 2 && set->arguments [ 1 ].choices [ 0 ] == "left" && set->arguments [ 1 ].choices [ 1 ] == "right", "choices are written as words" );
	report.expect ( cleared->shortcut.empty ( ) && cleared->needs == 0 && cleared->journaled && cleared->arguments.empty ( ), "nothing carries over from the row before" );

}

void tests::registry_reads_back_built_lines ( check& report ) {

	const char* values [ ] = { "", "plain", "two words", "a \"quoted\" word", "C:\\games\\new \\", "id=@5 shown=true", "one\ttab\nand a line" };

	for ( const char* value : values ) {

		stock::text line = workshop::action_line ( "lamp_set" ).text ( "before", "x" ).text ( "value", value ).truth ( "after", true ).take ( );
		workshop::action_values read;
		stock::text name;
		stock::text why;

		if ( !report.expect ( workshop::actions_parse ( line.get ( ), name, read, why ) && read.values.count ( ) == 3, line.get ( ) ) )
			continue;

		report.expect ( name == "lamp_set" && read.values [ 0 ] == "x" && read.values [ 1 ] == value && read.values [ 2 ] == "true", "a value comes back as it was given, whatever letters it holds" );

	}

	stock::text numbers = workshop::action_line ( "lamp_set" ).entity ( "id", 7 ).natural ( "count", 12 ).number ( "level", -3 ).real ( "size", 0.5 ).truth ( "lit", false ).take ( );

	report.expect ( numbers == "lamp_set id=@7 count=12 level=-3 size=0.5 lit=false", numbers.get ( ) );

}

void tests::registry_tests ( suite& into ) {

	into.add ( "registry_runs_commands_as_steps", registry_runs_commands_as_steps );
	into.add ( "registry_refuses_what_it_cannot_run", registry_refuses_what_it_cannot_run );
	into.add ( "registry_describes_tools_for_mcp", registry_describes_tools_for_mcp );
	into.add ( "registry_finds_actions", registry_finds_actions );
	into.add ( "registry_builds_actions_from_rows", registry_builds_actions_from_rows );
	into.add ( "registry_reads_back_built_lines", registry_reads_back_built_lines );

}