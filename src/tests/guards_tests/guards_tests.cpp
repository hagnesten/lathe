#include "tests/guards_tests/guards_tests.h"
#include "tests/conformance_tests/conformance_tests.h"
#include "tests/files_tests/files_tests.h"
#include "code/compile/command/command.h"
#include "os/files/files/files.h"
#include "os/process/library/library.h"
#include "os/process/machine/machine.h"

const char tests::guards_shared [ ] = R"(
	char said [ 500 ]; int length;
	void* runtime [ 2 ];
	int* volatile nowhere; volatile int zero;

	void say ( char one ) { said [ length++ ] = one; }
	void say ( const char* text ) { while ( *text ) say ( *text++ ); }
	void say ( int value ) { say ( ' ' ); if ( value < 0 ) { say ( '-' ); value = -value; } char digits [ 12 ]; int count = 0; do { digits [ count++ ] = ( char ) ( '0' + value % 10 ); value /= 10; } while ( value ); while ( count ) say ( digits [ --count ] ); }

	struct record { unsigned long code; unsigned long flags; record* next; void* at; unsigned long count; unsigned long long given [ 15 ]; };
	struct pointers { record* thrown; void* context; };

	extern "C" void RtlUnwindEx ( void* a, void* b, void* c, void* d, void* e, void* f ) { ( ( void ( * ) ( void*, void*, void*, void*, void*, void* ) ) runtime [ 0 ] ) ( a, b, c, d, e, f ); }
	void raise ( unsigned long code, unsigned long long with = 0 ) { ( ( void ( * ) ( unsigned long, unsigned long, unsigned long, const unsigned long long* ) ) runtime [ 1 ] ) ( code, 0, 1, &with ); }

	void act ( );
	extern "C" __declspec ( dllexport ) const char* run ( void* unwind, void* raises ) { runtime [ 0 ] = unwind; runtime [ 1 ] = raises; act ( ); said [ length ] = 0; return said; }
)";

void tests::guards_check ( const char* letters, const char* wanted, const char* clause, check& report ) {

	stock::text folder;

	if ( os::system_now ( ) != os::system_kind::WINDOWS ) {

		report.skip ( "only Windows raises these exceptions" );
		return;

	}

	if ( !files_scratch ( report, folder ) )
		return;

	stock::text source = files_in ( folder, "guarded.cpp" );
	stock::writer whole;

	whole.add ( guards_shared ).add ( letters );
	os::file_save ( source, whole.get ( ), whole.size ( ) );

	void* system = os::library_open ( "ntdll.dll" );
	void* kernel = os::library_open ( "kernel32.dll" );

	for ( int32_t level = 0; level <= 2; level += 2 ) {

		code::command_options options;
		stock::writer printed;

		options.sources.push ( source );
		options.output = files_in ( folder, level == 0 ? "guarded0.dll" : "guarded2.dll" );
		options.system = os::system_kind::WINDOWS;
		options.dll = true;
		options.level = level;
		options.debug = level == 0;

		if ( !report.expect ( code::command_run ( options, printed ) == 0, printed.get ( ) ) )
			continue;

		void* made = os::library_open ( options.output.get ( ) );

		if ( !report.expect ( made != nullptr, "the library loads" ) )
			continue;

		const char* ( *run ) ( void*, void* ) = reinterpret_cast < const char* ( * ) ( void*, void* ) > ( os::library_find ( made, "run" ) );

		report.same ( run ( os::library_find ( system, "RtlUnwindEx" ), os::library_find ( kernel, "RaiseException" ) ), wanted, clause );
		os::library_close ( made );

	}

	os::library_close ( kernel );
	os::library_close ( system );
	files_clean ( report, folder );

}

void tests::guards_catch_faults_and_raised_codes ( check& report ) {

	const char* letters = R"(
		int reads ( ) { int k = 5; __try { k = 6; k = *nowhere; k = 7; } __except ( 1 ) { say ( k ); return ( int ) _exception_code ( ); } return k; }
		int divides ( int a ) { int r = 1; __try { r = a / zero; } __except ( _exception_code ( ) == 0xC0000094 ? 1 : 0 ) { r = -a; } return r; }
		int calm ( ) { __try { return 3; } __except ( 1 ) { return 4; } }
		void act ( ) { say ( reads ( ) ); say ( divides ( 9 ) ); say ( calm ( ) ); __try { raise ( 0x1234 ); say ( "never" ); } __except ( 1 ) { say ( ( int ) _exception_code ( ) ); } }
	)";

	guards_check ( letters, " 6 -1073741819 -9 3 4660", "a bad address, a division by zero and a raised code reach __except, and a variable has the value it had at the fault", report );

}

void tests::guards_ask_every_filter_in_order ( check& report ) {

	const char* letters = R"(
		int filter ( void* asked, int* local ) { const record* thrown = ( ( pointers* ) asked )->thrown; say ( ( int ) thrown->code ); say ( ( int ) thrown->given [ 0 ] ); return ++*local == 3 ? 1 : 0; }
		int nested ( ) { int local = 1; __try { __try { raise ( 7, 42 ); } __except ( filter ( _exception_info ( ), &local ) ) { say ( "never" ); } say ( "never" ); } __except ( filter ( _exception_info ( ), &local ) ) { say ( "taken" ); } return local; }
		int deep ( int n ) { if ( n == 0 ) return *nowhere; __try { return deep ( n - 1 ); } __except ( say ( n ), n == 3 ? 1 : 0 ) { return n * 10; } }
		void act ( ) { say ( nested ( ) ); say ( deep ( 5 ) ); }
	)";

	guards_check ( letters, " 7 42 7 42taken 3 1 2 3 30", "filters run from the innermost out while the function still stands, until one takes the exception", report );

}

void tests::guards_finish_on_every_way_out ( check& report ) {

	const char* letters = R"(
		int early ( int k ) { __try { say ( 1 ); if ( k == 1 ) return 10; if ( k == 2 ) __leave; say ( 2 ); } __finally { say ( _abnormal_termination ( ) ? "early" : "calm" ); } say ( 4 ); return 20; }
		int loops ( ) { int sum = 0; for ( int i = 0; i < 6; i++ ) { __try { if ( i == 1 ) continue; if ( i == 4 ) break; sum += i; } __finally { say ( i * 10 + _abnormal_termination ( ) ); } } return sum; }
		int jump ( int k ) { __try { if ( k ) goto out; say ( 1 ); } __finally { say ( 2 ); } say ( 3 ); out: say ( 4 ); return k; }
		int both ( ) { __try { __try { return 5; } __finally { say ( "in" ); } } __finally { say ( "out" ); } }
		void act ( ) { for ( int k = 0; k < 3; k++ ) { say ( early ( k ) ); say ( ";" ); } say ( loops ( ) ); say ( ";" ); say ( jump ( 0 ) ); say ( jump ( 1 ) ); say ( ";" ); say ( both ( ) ); }
	)";

	guards_check ( letters, " 1 2calm 4 20; 1early 10; 1calm 4 20; 0 11 20 30 41 5; 1 2 3 4 0 2 4 1;inout 5", "__finally runs once for every way out of its __try, and __leave counts as reaching the end", report );

}

void tests::guards_finish_while_unwinding ( check& report ) {

	const char* letters = R"(
		int chain ( ) { int r = 0; __try { __try { __try { say ( 1 ); *nowhere = 1; } __finally { say ( 2 ); r += 1; } } __finally { say ( 3 ); r += 10; } } __except ( say ( 4 ), 1 ) { say ( 5 ); r += 100; } return r; }
		int again ( ) { __try { __try { raise ( 1 ); } __finally { say ( 8 ); raise ( 2 ); } } __except ( say ( ( int ) _exception_code ( ) ), 1 ) { say ( 9 ); } return 3; }
		int inside ( ) { int r = 0; __try { __try { r = 1; raise ( 3 ); } __finally { __try { r += *nowhere; } __except ( 1 ) { r += 5; } } } __except ( 1 ) { r += 50; } return r; }
		int deep ( int n ) { if ( n == 0 ) return *nowhere; char room [ 200 ]; room [ n ] = ( char ) n; __try { return deep ( n - 1 ) + room [ n ]; } __finally { say ( ( int ) room [ n ] ); } }
		void act ( ) { say ( chain ( ) ); say ( ";" ); say ( again ( ) ); say ( ";" ); say ( inside ( ) ); say ( ";" ); __try { deep ( 4 ); } __except ( 1 ) { say ( "end" ); } }
	)";

	guards_check ( letters, " 1 4 2 3 5 111; 1 8 2 9 3; 56; 1 2 3 4end", "the filter is asked first, then every __finally on the way runs, and one may raise or catch exceptions of its own", report );

}

void tests::guards_leave_a_finally_that_was_called ( check& report ) {

	const char* letters = R"(
		int back ( ) { __try { raise ( 1 ); } __finally { return 7; } }
		int rounds ( ) { int sum = 0; for ( int i = 0; i < 2000; i++ ) { __try { raise ( 2 ); } __finally { if ( i == 1999 ) break; sum++; continue; } } return sum; }
		int over ( ) { int r = 0; __try { __try { raise ( 3 ); } __finally { __try { raise ( 4 ); } __finally { r += 1; goto out; } } } __finally { r += 10; } r += 100; out: return r; }
		int again ( ) { int sum = 0; for ( int i = 0; i < 2000; i++ ) { __try { __try { raise ( 5 ); } __finally { raise ( 6 ); } } __except ( 1 ) { sum += _exception_code ( ) == 6; } } return sum; }
		int held ( int ( *run ) ( ) ) { __try { return run ( ); } __except ( 1 ) { return -1; } }
		void act ( ) { say ( held ( back ) ); say ( held ( rounds ) ); say ( held ( over ) ); say ( again ( ) ); }
	)";

	guards_check ( letters, " 7 1999 11 2000", "leaving such a block ends the unwinding that called it and gives its stack back, or 2,000 rounds would not fit", report );

}

void tests::guards_let_a_filter_repair_and_continue ( check& report ) {

	const char* letters = R"(
		int* volatile at; int spare = 40;
		int repair ( unsigned long code ) { say ( code == 1 ); at = &spare; return -1; }
		int act_once ( ) { int r = 1; __try { raise ( 1 ); r = *at + 2; } __except ( repair ( _exception_code ( ) ) ) { r = -1; } return r; }
		void act ( ) { say ( act_once ( ) ); }
	)";

	guards_check ( letters, " 1 42", "a filter that gives -1 lets the program go on where it was", report );

}

void tests::guards_keep_what_the_function_was_given ( check& report ) {

	const char* letters = R"(
		struct wide { int all [ 5 ]; };
		struct counter { int total; int bump ( int by ) { __try { total += by; total += *nowhere; } __except ( total == by ? 1 : 0 ) { total += 1000; } return ++total; } };
		wide filled ( wide given, int by ) { wide made = { }; for ( int i = 0; i < 5; i++ ) { __try { made.all [ i ] = given.all [ i ]; if ( i % 2 ) made.all [ i ] += *nowhere; } __except ( 1 ) { made.all [ i ] = given.all [ i ] * by; } } return made; }
		double floats ( double a, double b ) { double c = a * b; __try { c += a; c += *nowhere; } __except ( 1 ) { c = c * 2 + b; } return c; }
		int picked ( int k ) { return k * 100 + ( k > 1 ? filled ( { { 1, 2, 3, 4, 5 } }, 10 ).all [ k ] : 7 ); }
		void act ( ) { counter c = { 0 }; say ( c.bump ( 4 ) ); say ( picked ( 3 ) ); say ( picked ( 2 ) ); say ( ( int ) floats ( 3, 5 ) ); }
	)";

	guards_check ( letters, " 1005 340 203 41", "this, a class passed by address, the place of the result and a loop's counter are still there after a fault", report );

}

void tests::guards_are_refused_with_reasons ( check& report ) {

	conform_refused ( "void f ( ) {\n\t__try { }\n}\n", "__try needs __except or __finally after its block", 3, 1, report );
	conform_refused ( "void f ( ) {\n\t__leave;\n}\n", "__leave is not inside the block of a __try", 2, 2, report );
	conform_refused ( "int f ( ) {\n\treturn ( int ) _exception_code ( );\n}\n", "this can only be asked in __except", 2, 17, report );
	conform_refused ( "void f ( ) {\n\t__try { } __except ( 1 ) { _exception_info ( ); }\n}\n", "this can only be asked in the parentheses of __except", 2, 29, report );
	conform_refused ( "void f ( ) {\n\t__try { _abnormal_termination ( ); } __finally { }\n}\n", "this can only be asked in a __finally block", 2, 10, report );

}

void tests::guards_tests ( suite& into ) {

	into.add ( "guards_catch_faults_and_raised_codes", guards_catch_faults_and_raised_codes );
	into.add ( "guards_ask_every_filter_in_order", guards_ask_every_filter_in_order );
	into.add ( "guards_finish_on_every_way_out", guards_finish_on_every_way_out );
	into.add ( "guards_finish_while_unwinding", guards_finish_while_unwinding );
	into.add ( "guards_leave_a_finally_that_was_called", guards_leave_a_finally_that_was_called );
	into.add ( "guards_let_a_filter_repair_and_continue", guards_let_a_filter_repair_and_continue );
	into.add ( "guards_keep_what_the_function_was_given", guards_keep_what_the_function_was_given );
	into.add ( "guards_are_refused_with_reasons", guards_are_refused_with_reasons );

}