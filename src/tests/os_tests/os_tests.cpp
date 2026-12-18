#include "tests/os_tests/os_tests.h"
#include "os/time/clock/clock.h"
#include "os/process/environment/environment.h"
#include "os/process/library/library.h"
#include "os/process/machine_lock/machine_lock.h"
#include "os/process/control/control.h"
#include "os/process/machine/machine.h"
#include "stock/strings/writer/writer.h"

void tests::library_opens_and_finds_symbols ( check& report ) {

	bool windows = os::system_now ( ) == os::system_kind::WINDOWS;

	if ( !os::library_support ( ) ) {

		report.skip ( "this program was built static, so the system loader did not start it and no shared library is loaded" );

		return;

	}

	void* library = os::library_open ( windows ? "kernel32.dll" : "ld-linux-x86-64.so.2" );

	report.expect ( library != nullptr, "a system library opens" );
	report.expect ( os::library_find ( library, windows ? "GetTickCount64" : "__tls_get_addr" ) != nullptr, "a symbol it exports is found" );
	report.expect ( os::library_find ( library, "lathe_no_such_symbol" ) == nullptr, "a missing symbol is null" );
	os::library_close ( library );
	report.expect ( os::library_open ( windows ? "lathe_no_such_library.dll" : "liblathe_no_such_library.so" ) == nullptr, "a missing library is null" );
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

void tests::machine_facts_describe_this_computer ( check& report ) {

	os::machine_facts facts = os::machine_read ( );

	report.expect ( facts.system == os::system_now ( ), "the facts name the running system" );
	report.expect ( stock::length ( os::system_name ( facts.system ) ) > 0, "the system has a name" );
	report.same ( facts.cores, os::processor_count ( ), "the cores are the processors this program may use" );
	report.expect ( facts.page_size >= 4096 && ( facts.page_size & ( facts.page_size - 1 ) ) == 0, "a page is a power of two of at least 4 KB" );
	report.expect ( facts.memory >= 268435456ll, "there is at least 256 MB of memory" );

}

void tests::os_tests ( suite& into ) {

	into.add ( "library_opens_and_finds_symbols", library_opens_and_finds_symbols );
	into.add ( "machine_lock_takes_and_gives_back", machine_lock_takes_and_gives_back );
	into.add ( "environment_sets_reads_and_clears", environment_sets_reads_and_clears );
	into.add ( "clock_moves_forward", clock_moves_forward );
	into.add ( "machine_facts_describe_this_computer", machine_facts_describe_this_computer );

}