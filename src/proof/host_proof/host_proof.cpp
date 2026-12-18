#include "proof/host_proof/host_proof.h"
#include "host/clock/clock.h"
#include "host/environment/environment.h"
#include "host/library/library.h"
#include "host/machine_lock/machine_lock.h"
#include "host/process/process.h"
#include "base/writer/writer.h"

void proof::library_opens_and_finds_symbols ( check& report ) {

	void* library = host::library_open ( "kernel32.dll" );

	report.expect ( library != nullptr, "a system library opens" );
	report.expect ( host::library_find ( library, "GetTickCount64" ) != nullptr, "a symbol it exports is found" );
	report.expect ( host::library_find ( library, "lathe_no_such_symbol" ) == nullptr, "a missing symbol is null" );
	host::library_close ( library );
	report.expect ( host::library_open ( "lathe_no_such_library.dll" ) == nullptr, "a missing library is null" );
	report.expect ( host::library_find ( nullptr, "anything" ) == nullptr, "finding in no library is null" );

}

void proof::machine_lock_takes_and_gives_back ( check& report ) {

	base::writer name;

	name.add ( "lathe_proof_lock_" ).natural ( host::process_id ( ) );

	void* first = host::machine_lock ( name.get ( ), 0 );

	report.expect ( first != nullptr, "a free lock is taken at once" );
	host::machine_unlock ( first );

	void* second = host::machine_lock ( name.get ( ), 1000000000 );

	report.expect ( second != nullptr, "the lock can be taken again after it is given back" );
	host::machine_unlock ( second );
	host::machine_unlock ( nullptr );

}

void proof::environment_sets_reads_and_clears ( check& report ) {

	base::writer name;
	base::text value;

	name.add ( "LATHE_PROOF_" ).natural ( host::process_id ( ) );
	report.expect ( !host::environment_get ( name.get ( ), value ), "an unset variable is missing" );
	report.expect ( host::environment_set ( name.get ( ), "caf\xC3\xA9 240" ), "setting succeeds" );
	report.expect ( host::environment_get ( name.get ( ), value ), "a set variable is found" );
	report.same ( value, "caf\xC3\xA9 240", "the value comes back as UTF-8" );
	report.expect ( host::environment_set ( name.get ( ), nullptr ), "clearing succeeds" );
	report.expect ( !host::environment_get ( name.get ( ), value ), "a cleared variable is missing" );
	report.same ( value.size ( ), 0, "a failed read leaves the text empty" );

}

void proof::clock_moves_forward ( check& report ) {

	int64_t first = host::clock_now ( );

	host::clock_rest ( 2000000 );

	int64_t second = host::clock_now ( );

	report.expect ( second - first >= 1000000, "resting two milliseconds moves the clock at least one" );
	report.expect ( second - first < 1000000000, "and less than a second" );
	report.expect ( host::calendar_now ( ) > 1700000000000000000ll, "the calendar is after 2023" );
	report.expect ( host::processor_count ( ) >= 1, "there is at least one processor" );

}

void proof::host_tests ( suite& into ) {

	into.add ( "library_opens_and_finds_symbols", library_opens_and_finds_symbols );
	into.add ( "machine_lock_takes_and_gives_back", machine_lock_takes_and_gives_back );
	into.add ( "environment_sets_reads_and_clears", environment_sets_reads_and_clears );
	into.add ( "clock_moves_forward", clock_moves_forward );

}