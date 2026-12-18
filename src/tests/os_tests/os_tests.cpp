#include "tests/os_tests/os_tests.h"
#include "os/time/clock/clock.h"
#include "os/process/environment/environment.h"
#include "os/process/library/library.h"
#include "os/process/machine_lock/machine_lock.h"
#include "os/process/control/control.h"
#include "stock/strings/writer/writer.h"

void tests::library_opens_and_finds_symbols ( check& report ) {

	void* library = os::library_open ( "kernel32.dll" );

	report.expect ( library != nullptr, "a system library opens" );
	report.expect ( os::library_find ( library, "GetTickCount64" ) != nullptr, "a symbol it exports is found" );
	report.expect ( os::library_find ( library, "lathe_no_such_symbol" ) == nullptr, "a missing symbol is null" );
	os::library_close ( library );
	report.expect ( os::library_open ( "lathe_no_such_library.dll" ) == nullptr, "a missing library is null" );
	report.expect ( os::library_find ( nullptr, "anything" ) == nullptr, "finding in no library is null" );

}

void tests::machine_lock_takes_and_gives_back ( check& report ) {

	stock::writer name;

	name.add ( "lathe_proof_lock_" ).natural ( os::process_id ( ) );

	void* first = os::machine_lock ( name.get ( ), 0 );

	report.expect ( first != nullptr, "a free lock is taken at once" );
	os::machine_unlock ( first );

	void* second = os::machine_lock ( name.get ( ), 1000000000 );

	report.expect ( second != nullptr, "the lock can be taken again after it is given back" );
	os::machine_unlock ( second );
	os::machine_unlock ( nullptr );

}

void tests::environment_sets_reads_and_clears ( check& report ) {

	stock::writer name;
	stock::text value;

	name.add ( "LATHE_PROOF_" ).natural ( os::process_id ( ) );
	report.expect ( !os::environment_get ( name.get ( ), value ), "an unset variable is missing" );
	report.expect ( os::environment_set ( name.get ( ), "caf\xC3\xA9 240" ), "setting succeeds" );
	report.expect ( os::environment_get ( name.get ( ), value ), "a set variable is found" );
	report.same ( value, "caf\xC3\xA9 240", "the value comes back as UTF-8" );
	report.expect ( os::environment_set ( name.get ( ), nullptr ), "clearing succeeds" );
	report.expect ( !os::environment_get ( name.get ( ), value ), "a cleared variable is missing" );
	report.same ( value.size ( ), 0, "a failed read leaves the text empty" );

}

void tests::clock_moves_forward ( check& report ) {

	int64_t first = os::clock_now ( );

	os::clock_rest ( 2000000 );

	int64_t second = os::clock_now ( );

	report.expect ( second - first >= 1000000, "resting two milliseconds moves the clock at least one" );
	report.expect ( second - first < 1000000000, "and less than a second" );
	report.expect ( os::calendar_now ( ) > 1700000000000000000ll, "the calendar is after 2023" );
	report.expect ( os::processor_count ( ) >= 1, "there is at least one processor" );

}

void tests::os_tests ( suite& into ) {

	into.add ( "library_opens_and_finds_symbols", library_opens_and_finds_symbols );
	into.add ( "machine_lock_takes_and_gives_back", machine_lock_takes_and_gives_back );
	into.add ( "environment_sets_reads_and_clears", environment_sets_reads_and_clears );
	into.add ( "clock_moves_forward", clock_moves_forward );

}