#include "tests/budgets_tests/budgets_tests.h"
#include "tests/shell_tests/shell_tests.h"
#include "tests/shell_tools/shell_tools.h"
#include "stock/strings/writer/writer.h"
#include "tools/profiler/budgets/budgets.h"
#include "workshop/actions/actions.h"
#include "workshop/configuring/configuring.h"
#include "workshop/project/project.h"
#include "workshop/shell/shell.h"

void tests::budgets_warn_once_until_memory_falls ( check& report ) {

	tools::memory_budgets budgets;
	tools::budget_watch watch;
	stock::list < stock::text > said;
	int64_t bytes [ BUDGETS_TAGS ] = { };
	int32_t sound = tools::budgets_tag ( stock::text ( "sound" ) );
	int32_t world = tools::budgets_tag ( stock::text ( "world" ) );

	if ( !report.expect ( sound >= 0 && world >= 0 && tools::budgets_tag ( stock::text ( "cheese" ) ) < 0, "kinds of memory are found by their names" ) )
		return;

	budgets.megabytes [ sound ] = 10;
	bytes [ sound ] = 10 * BUDGETS_MEGABYTE;
	bytes [ world ] = 900 * BUDGETS_MEGABYTE;
	tools::budgets_look ( budgets, watch, bytes, said );
	report.same ( said.count ( ), 0, "a full budget and a kind without one say nothing" );

	bytes [ sound ] = 12 * BUDGETS_MEGABYTE;
	tools::budgets_look ( budgets, watch, bytes, said );
	tools::budgets_look ( budgets, watch, bytes, said );
	report.expect ( said.count ( ) == 1 && said [ 0 ].find ( "sound memory" ) >= 0, "going over is said once" );

	bytes [ sound ] = 10 * BUDGETS_MEGABYTE - 1;
	tools::budgets_look ( budgets, watch, bytes, said );
	bytes [ sound ] = 12 * BUDGETS_MEGABYTE;
	tools::budgets_look ( budgets, watch, bytes, said );
	report.same ( said.count ( ), 1, "hovering at the budget does not say it again" );

	bytes [ sound ] = 9 * BUDGETS_MEGABYTE;
	tools::budgets_look ( budgets, watch, bytes, said );
	bytes [ sound ] = 12 * BUDGETS_MEGABYTE;
	tools::budgets_look ( budgets, watch, bytes, said );
	report.same ( said.count ( ), 2, "falling well below it and going over again does" );

}

void tests::budgets_read_what_they_write ( check& report ) {

	workshop::project made;
	workshop::project again;
	stock::lines_writer out;
	stock::text why;
	const char* wrong [ ] = { "memory cheese 5", "memory sound", "memory sound 0", "memory sound 5 6", "memory sound lots" };

	made.name = stock::text ( "Kite" );
	made.scene = stock::text ( "Kite.scene" );
	made.module = stock::text ( "module" );
	made.budgets.megabytes [ tools::budgets_tag ( stock::text ( "sound" ) ) ] = 64;
	made.budgets.megabytes [ tools::budgets_tag ( stock::text ( "gpu" ) ) ] = 2048;
	workshop::project_write ( made, out );
	report.expect ( workshop::project_read ( out.out.get ( ), out.out.size ( ), again, why ), why.get ( ) );

	bool same = true;

	for ( int32_t t = 0; t < BUDGETS_TAGS; t++ )
		same = same && again.budgets.megabytes [ t ] == made.budgets.megabytes [ t ];

	report.expect ( same, "every budget comes back from the project file" );

	for ( const char* one : wrong ) {

		stock::text file = stock::writer ( ).add ( "lathe project 1\nname \"Kite\"\nscene \"Kite.scene\"\nmodule \"module\"\n" ).add ( one ).letter ( '\n' ).take ( );

		report.expect ( !workshop::project_read ( file.get ( ), file.size ( ), again, why ) && why.starts ( "line 5: " ), one );

	}

	report.expect ( workshop::configuring_change ( made, stock::text ( "memory.sound" ), stock::text ( "0" ), why ) && tools::budgets_most ( made.budgets, tools::budgets_tag ( stock::text ( "sound" ) ) ) == 0, "0 takes a budget away" );
	report.expect ( !workshop::configuring_change ( made, stock::text ( "memory.sound" ), stock::text ( "-4" ), why ) && !workshop::configuring_change ( made, stock::text ( "memory.sound" ), stock::text ( "9999999" ), why ), "a budget is a whole number that is not too large" );

}

void tests::budgets_are_set_and_reported_in_the_editor ( check& report ) {

	shell_bench bench;
	workshop::project game;
	workshop::shell& made = bench.made;
	int32_t kind = tools::budgets_tag ( stock::text ( "general" ) );
	void* block = stock::allocate ( 3 * BUDGETS_MEGABYTE );
	int32_t warned = 0;
	stock::writer said;

	shell_bench_start ( bench );
	shell_bench_open ( bench );
	bench.at.game = &game;
	game.budgets.megabytes [ kind ] = 1;
	workshop::shell_act ( made, "play_start" );

	if ( report.expect ( made.play.playing, made.status.get ( ) ) ) {

		workshop::shell_play_ticks ( made, 3 );
		workshop::shell_play_ticks ( made, 3 );

		for ( const play::telling_line& one : made.play.telling.lines )
			warned += one.level == lathe::report_level::WARNING && one.words.find ( "general memory" ) >= 0 ? 1 : 0;

		report.same ( warned, 1, "the log warns once of a kind over its budget" );
		workshop::shell_act ( made, "play_stop" );

	}

	workshop::shell_act ( made, "settings_show page=project" );
	shell_frame_at ( made, nullptr, false );
	shell_frame_at ( made, nullptr, false );
	report.expect ( shell_node ( made, gui::node_kind::TEXT, "Memory budgets" ), "the project's settings list the budgets" );

	int32_t uneven = shell_audit_notes ( made, 1920.0f, 1080.0f, said );

	uneven += shell_audit_notes ( made, 1100.0f, 700.0f, said );
	report.same ( uneven, 0, said.get ( ) );
	stock::release ( block );
	bench.at.game = nullptr;

}

void tests::budgets_tests ( suite& into ) {

	into.add ( "budgets_warn_once_until_memory_falls", budgets_warn_once_until_memory_falls );
	into.add ( "budgets_read_what_they_write", budgets_read_what_they_write );
	into.add ( "budgets_are_set_and_reported_in_the_editor", budgets_are_set_and_reported_in_the_editor );

}