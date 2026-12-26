#include "program/trying/trying.h"
#include "program/commands/commands.h"
#include "program/doing/doing.h"
#include "os/process/console/console.h"
#include "stock/memory/allocator/allocator.h"
#include "stock/strings/writer/writer.h"
#include "workshop/calling/calling.h"
#include "workshop/testing/testing.h"

int32_t program::trying_run ( const stock::list < stock::text >& arguments ) {

	const char* only = option_value ( arguments, "--only" );
	const char* report = option_value ( arguments, "--report" );
	stock::writer out;

	if ( !option_value ( arguments, "--project" ) ) {

		out.add ( "usage: lathe test --project <file> [--only name] [--report file.xml] [--accept]\n" );
		os::console_write ( out.get ( ), out.size ( ) );

		return 2;

	}

	doing_state state;
	bool fine = doing_project ( state, arguments, nullptr, "command line", out );

	if ( fine ) {

		play::play_state* play = stock::create < play::play_state > ( stock::memory_tag::EDITOR );
		workshop::testing_state tests;
		stock::list < code::module_entry > modules;

		for ( code::live_module* one : state.live->modules )
			modules.push ( one->loaded->entry );

		state.at.play = play;
		state.at.modules = &modules;
		state.at.testing = &tests;

		workshop::action_result done = workshop::actions_command ( state.registry, state.at, workshop::action_line ( "test_run" ).text ( "only", only ? only : "" ).take ( ).get ( ) );

		fine = done.fine;

		if ( option_given ( arguments, "--accept" ) ) {

			workshop::action_result kept = workshop::actions_command ( state.registry, state.at, workshop::action_line ( "test_accept" ).text ( "only", only ? only : "" ).take ( ).get ( ) );
			workshop::testing_sum sum = workshop::testing_count ( tests );
			stock::writer lines;

			workshop::testing_write ( tests, stock::text ( only ? only : "" ), lines );
			lines.add ( kept.message ).letter ( '\n' );
			done.value = lines.take ( );
			done.message = workshop::testing_said ( sum );
			fine = sum.failed == 0 && sum.passed > 0;

		}

		out.add ( done.value ).add ( done.message ).letter ( '\n' );

		if ( report ) {

			done = workshop::actions_command ( state.registry, state.at, workshop::action_line ( "test_report" ).text ( "path", report ).take ( ).get ( ) );
			out.add ( done.message ).letter ( '\n' );
			fine = fine && done.fine;

		}

		state.at.play = nullptr;
		state.at.modules = nullptr;
		state.at.testing = nullptr;
		stock::destroy ( play );

	}

	os::console_write ( out.get ( ), out.size ( ) );
	doing_close ( state );

	return fine ? 0 : 1;

}