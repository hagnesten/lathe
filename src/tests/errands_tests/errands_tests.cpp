#include "tests/errands_tests/errands_tests.h"
#include "tests/build_tests/build_tests.h"
#include "tests/driver_tests/driver_tests.h"
#include "tests/generator_tests/generator_tests.h"
#include "tests/shell_tools/shell_tools.h"
#include "code/live/session/session.h"
#include "code/reflect/emit/emit.h"
#include "os/files/folders/folders.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

void tests::errands_plant ( lathe::desk& at, const lathe::errand_value* given ) {

	int32_t count = static_cast < int32_t > ( given [ 0 ].number );

	for ( int32_t i = 0; i < count; i++ ) {

		if ( !at.run ( "entity_create" ) )
			return at.refuse ( "{}", at.answer ( ) );

		at.run ( "field_set id={} field=health.amount values={}", at.answer ( ), i + 1 );

	}

	if ( count > 3 )
		return at.refuse ( "{} trees do not fit", count );

	at.say ( "planted {} {}", count, given [ 1 ].text );

}

void tests::errands_again ( lathe::desk& at, const lathe::errand_value* given ) {

	if ( !at.run ( "again" ) )
		at.refuse ( "{}", at.answer ( ) );

}

void tests::errands_open ( lathe::desk& at, const lathe::errand_value* given ) {

	at.say ( "{} chosen, first {}", at.selected_count ( ), at.selected ( 0 ) );

	if ( !at.run ( "scene_open path=other.scene" ) )
		at.refuse ( "{}", at.answer ( ) );

}

void tests::errands_ring ( lathe::desk& at, const lathe::errand_value* given ) {

	const char* first = "";

	for ( int32_t i = 0; i < at.selected_count ( ); i++ ) {

		for ( int32_t post = 0; post < 12; post++ ) {

			if ( !at.run ( "entity_create_3d kind=cylinder parent=@{}", at.selected ( i ) ) )
				return at.refuse ( "{}", at.answer ( ) );

			if ( post == 0 && i == 0 )
				first = at.answer ( );

		}

	}

	if ( !at.run ( "entity_rename id={} name={}", first, "The first" ) )
		return at.refuse ( "{}", at.answer ( ) );

	at.say ( "{} selected", at.selected_count ( ) );

}

bool tests::errands_never ( void* given, const char* path, stock::text& why ) {

	*static_cast < int32_t* > ( given ) = 1;

	return true;

}

void tests::errands_offer ( const char* name, const char* title, void ( *run ) ( lathe::desk&, const lathe::errand_value* ), const void* owner ) {

	lathe::errand_input inputs [ 2 ];
	lathe::errand_info info;

	inputs [ 0 ].name = "count";
	inputs [ 0 ].kind = lathe::errand_kind::WHOLE;
	inputs [ 0 ].fallback = "2";
	inputs [ 0 ].required = false;
	inputs [ 1 ].name = "kind";
	inputs [ 1 ].kind = lathe::errand_kind::TEXT;
	inputs [ 1 ].fallback = "oaks";
	inputs [ 1 ].required = false;
	info.name = name;
	info.title = title;
	info.menu = "Forest";
	info.inputs = inputs;
	info.input_count = run == errands_plant ? 2 : 0;
	info.run = run;
	code::errands_add ( info, owner );

}

void tests::errands_start ( errands_bench& bench ) {

	journal_bench_start ( bench.made );
	workshop::actions_builtin ( bench.registry );
	bench.at.doc = &bench.made.doc;
	bench.at.registry = &bench.registry;

}

const char* tests::errands_code ( ) {

	return
		"namespace game {\n"
		"[[lathe::action ( \"Plant trees\", tip ( \"Plants a row\" ), menu ( \"Forest\" ), keys ( \"Ctrl+Alt+P\" ) )]]\n"
		"void plantTrees ( lathe::desk& at, int32_t count, float gap = 1.5f, const char* kind = \"an \\\"oak\\\"\", bool tall = false ) {\n"
		"\tfor ( int32_t i = 0; i < count; i++ ) {\n"
		"\t\tif ( !at.run ( \"entity_create\" ) )\n"
		"\t\t\treturn at.refuse ( \"{}\", at.answer ( ) );\n"
		"\t\tat.run ( \"entity_rename id={} name={}\", at.answer ( ), kind );\n"
		"\t}\n"
		"\tat.say ( \"{} planted, {} apart, {}\", count, gap, tall );\n"
		"}\n"
		"}\n";

}

void tests::game_actions_are_read_from_code ( check& report ) {

	code::model made;
	code::problems problems;
	stock::writer out;
	stock::writer said;
	bool read = generator_build ( "", errands_code ( ), made, problems );

	code::problems_write ( problems, said );

	if ( !report.expect ( read && made.errands.count ( ) == 1, read ? "an action is read" : said.get ( ) ) )
		return;

	const code::model_errand& one = made.errands [ 0 ];

	report.expect ( one.title == "Plant trees" && one.tip == "Plants a row" && one.menu == "Forest" && one.keys == "Ctrl+Alt+P", "with its title, tip, menu and keys" );

	if ( report.expect ( one.inputs.count ( ) == 4, "and every value it takes" ) ) {

		report.expect ( one.inputs [ 0 ].required && one.inputs [ 0 ].kind == "WHOLE", "a value without a default is needed" );
		report.expect ( !one.inputs [ 1 ].required && one.inputs [ 1 ].fallback == "1.5", "a default is kept as people type it" );
		report.expect ( one.inputs [ 2 ].fallback == "an \"oak\"" && one.inputs [ 3 ].fallback == "false", "and so are text and switches" );

	}

	code::emit_module ( made, out );

	stock::text text ( out.get ( ), out.size ( ) );

	report.expect ( text.find ( "info.name = \"game_plant_trees\";" ) > 0 && text.find ( "calls->errand_add ( into, &info )" ) > 0, "the generated code registers it under a name people can type" );

	const char* const refused [ 8 ] [ 2 ] = {
		{ "[[lathe::action]] void a ( lathe::desk& at ) { }", "needs the title people see" },
		{ "[[lathe::action ( \"A\" )]] void a ( ) { }", "its first parameter is lathe::desk& at" },
		{ "[[lathe::action ( \"A\" )]] void a ( const lathe::desk& at ) { }", "its first parameter is lathe::desk& at" },
		{ "[[lathe::action ( \"A\" )]] void a ( lathe::desk& at, lathe::vector3 where ) { }", "cannot be given to an action" },
		{ "[[lathe::action ( \"A\" )]] void a ( lathe::desk& at, float& gap ) { }", "cannot be given to an action" },
		{ "[[lathe::action ( \"A\" )]] void a ( lathe::desk& at, int32_t ) { }", "has a parameter without a name" },
		{ "[[lathe::action ( \"A\" )]] void a ( lathe::desk& at, int32_t count = 2 + 2 ) { }", "needs a plain value as its default" },
		{ "[[lathe::action ( \"A\", icon ( \"tree\" ) )]] void a ( lathe::desk& at ) { }", "is not a part of an action" }
	};

	for ( const char* const* one : refused )
		report.expect ( generator_refuses ( "", one [ 0 ], one [ 1 ] ), one [ 0 ] );

}

void tests::game_actions_are_one_step ( check& report ) {

	errands_bench bench;
	stock::text trouble;
	int32_t opened = 0;

	errands_start ( bench );

	stock::text before = journal_text ( bench.made );

	errands_offer ( "plant", "Plant trees", errands_plant, &bench.owner );
	errands_offer ( "again", "Again", errands_again, &bench.owner );
	errands_offer ( "look", "Look", errands_open, &bench.owner );
	report.expect ( workshop::errands_follow ( bench.registry, trouble ) && trouble.empty ( ), "the registry takes the game's actions" );

	workshop::action_result done = workshop::actions_command ( bench.registry, bench.at, "plant" );

	report.expect ( done.fine && done.message == "planted 2 oaks", done.message.get ( ) );
	report.expect ( bench.made.doc.steps.count ( ) == 1 && bench.made.doc.steps [ 0 ].title == "Plant trees", "all it did is one step under its title" );
	report.expect ( workshop::actions_command ( bench.registry, bench.at, "edit_undo" ).fine && journal_text ( bench.made ) == before.get ( ), "one undo takes all of it back" );

	done = workshop::actions_command ( bench.registry, bench.at, "plant count=5" );
	report.expect ( !done.fine && done.message == "5 trees do not fit", done.message.get ( ) );
	report.expect ( journal_text ( bench.made ) == before.get ( ) && !bench.made.doc.open, "an action that refuses leaves the scene as it was" );

	done = workshop::actions_command ( bench.registry, bench.at, "plant count=many" );
	report.expect ( !done.fine && done.message.find ( "count has a value it cannot take" ) >= 0, "a value of the wrong kind never reaches the code" );

	done = workshop::actions_command ( bench.registry, bench.at, "again" );
	report.expect ( !done.fine && done.message.find ( "too deep" ) >= 0 && bench.at.scripts == 0, "an action that runs itself is stopped" );

	bench.at.opener = errands_never;
	bench.at.opener_given = &opened;
	bench.at.selection.push ( 7 );
	done = workshop::actions_command ( bench.registry, bench.at, "look" );
	report.expect ( !done.fine && opened == 0 && bench.at.opener == errands_never, "the scene cannot be changed for another under a running action" );
	code::errands_drop ( &bench.owner );

}

void tests::game_actions_keep_their_answers_and_selection ( check& report ) {

	shell_bench bench;
	stock::text trouble;
	int32_t owner = 0;

	shell_bench_start ( bench );
	bench.at.registry = &bench.registry;

	uint64_t a = workshop::journal_create ( bench.doc );
	uint64_t b = workshop::journal_create ( bench.doc );
	int32_t steps = bench.doc.steps.count ( );

	bench.at.selection.clear ( );
	bench.at.selection.push ( a );
	bench.at.selection.push ( b );
	errands_offer ( "ring", "Ring of posts", errands_ring, &owner );
	workshop::errands_follow ( bench.registry, trouble );

	workshop::action_result done = workshop::actions_command ( bench.registry, bench.at, "ring" );

	report.expect ( done.fine && done.message == "2 selected", done.message.get ( ) );
	report.same ( bench.doc.steps.count ( ), steps + 1, "every post of both rings is one step" );
	report.expect ( journal_text ( bench ).find ( "\"The first\"" ) > 0, "the first answer still names its entity after 23 more" );
	code::errands_drop ( &owner );

}

void tests::game_actions_follow_the_code ( check& report ) {

	errands_bench bench;
	stock::text trouble;

	errands_start ( bench );
	workshop::errands_follow ( bench.registry, trouble );

	int32_t own = bench.registry.actions.count ( );

	errands_offer ( "plant", "Plant trees", errands_plant, &bench.owner );
	errands_offer ( "plant", "Plant trees", errands_plant, &bench.owner );
	errands_offer ( "entity_create", "Mine", errands_again, &bench.owner );
	workshop::errands_follow ( bench.registry, trouble );
	report.same ( bench.registry.actions.count ( ), own + 1, "a module registered twice offers its action once" );
	report.expect ( trouble.find ( "entity_create" ) >= 0 && trouble.find ( "already registered" ) >= 0, "a name of the editor's own is left out and said" );
	report.expect ( !workshop::errands_follow ( bench.registry, trouble ), "nothing is done again until the code changes" );

	errands_offer ( "plant", "Plant a forest", errands_plant, &bench.newer );
	code::errands_drop ( &bench.owner );
	workshop::errands_follow ( bench.registry, trouble );

	const workshop::action_definition* found = workshop::actions_find ( bench.registry, "plant" );

	report.expect ( found && found->title == "Plant a forest" && found->menu == "Forest/Plant a forest", "changed code replaces its action" );
	code::errands_drop ( &bench.newer );
	workshop::errands_follow ( bench.registry, trouble );
	report.same ( bench.registry.actions.count ( ), own, "and code that is gone takes its actions along" );

}

void tests::game_actions_quote_what_they_are_given ( check& report ) {

	journal_bench bench;

	journal_bench_start ( bench );

	const lathe::report_value given [ 4 ] = { lathe::report_value ( "the \"big\" oak" ), lathe::report_value ( lathe::vector3 { 1.0f, 2.5f, -3.0f } ), lathe::report_value ( 4 ), lathe::report_value ( static_cast < uint64_t > ( 9 ) ) };
	stock::text line = workshop::errands_command ( *bench.doc.in, "make name={} at={} file=tree_{} id=@{} rest={}", given, 4 );

	report.expect ( line == "make name=\"the \\\"big\\\" oak\" at=\"1.0 2.5 -3.0\" file=tree_4 id=@9 rest={}", line.get ( ) );

}

void tests::game_actions_run_from_a_built_module ( check& report ) {

	errands_bench bench;
	world::world game;
	world::schedule plan;
	code::live_session live;
	code::toolset tools;
	code::build_request asked;
	code::build_result made;
	stock::text root;
	stock::text trouble;
	bool swapped = false;

	if ( !driver_prepare ( "game_actions_run_from_a_built_module", tools, asked.sdk, root ) )
		return;

	stock::text source = stock::writer ( ).add ( "#include \"lathe.h\"\n" ).add ( errands_code ( ) ).take ( );

	os::folder_create ( stock::path_join ( root, "game" ) );
	build_write ( root, "game/game.cpp", source.get ( ) );
	asked.name = stock::text ( "game" );
	asked.sources.push ( stock::path_join ( root, "game/game.cpp" ) );
	asked.folder = stock::path_join ( root, "out" );
	asked.debug_info = false;
	errands_start ( bench );
	world::world_start ( game );
	code::live_start ( live, game, plan );

	bool loaded = code::live_add ( live, tools, asked, made ) == 0;
	stock::writer said;

	code::problems_write ( made.report, said.add ( live.problem ).letter ( ' ' ) );

	if ( report.expect ( loaded, said.get ( ) ) ) {

		workshop::errands_follow ( bench.registry, trouble );

		workshop::action_result done = workshop::actions_command ( bench.registry, bench.at, "game_plant_trees count=2 tall=true" );

		report.expect ( done.fine && done.message == "2 planted, 1.5 apart, true", done.message.get ( ) );
		report.same ( bench.made.doc.steps.count ( ), 1, "a built action is one step too" );

		source = stock::writer ( ).add ( "#include \"lathe.h\"\nnamespace game {\n[[lathe::action ( \"Cut trees\" )]]\nvoid cut ( lathe::desk& at ) { at.say ( \"cut\" ); }\n}\n" ).take ( );
		build_write ( root, "game/game.cpp", source.get ( ) );
		report.expect ( code::live_update ( live, tools, 0, made, swapped ) && swapped, live.problem.empty ( ) ? "the changed code swaps in" : live.problem.get ( ) );
		code::live_settle ( live, true );
		workshop::errands_follow ( bench.registry, trouble );
		done = workshop::actions_command ( bench.registry, bench.at, "game_cut" );
		report.expect ( done.fine && done.message == "cut", done.message.get ( ) );
		report.expect ( !workshop::actions_find ( bench.registry, "game_plant_trees" ), "and the action the new code lacks is gone" );

	}

	code::live_stop ( live );
	report.same ( code::errands_count ( ), 0, "unloaded code leaves no action behind" );
	os::folder_remove_tree ( root );

}

void tests::errands_tests ( suite& into ) {

	into.add ( "game_actions_are_read_from_code", game_actions_are_read_from_code );
	into.add ( "game_actions_are_one_step", game_actions_are_one_step );
	into.add ( "game_actions_keep_their_answers_and_selection", game_actions_keep_their_answers_and_selection );
	into.add ( "game_actions_follow_the_code", game_actions_follow_the_code );
	into.add ( "game_actions_quote_what_they_are_given", game_actions_quote_what_they_are_given );
	into.add ( "game_actions_run_from_a_built_module", game_actions_run_from_a_built_module );

}