#include "tests/suite/suite.h"
#include "stock/strings/writer/writer.h"

constinit tests::check* tests::check_now = nullptr;

void tests::check::skip ( const char* why ) {

	skipped = stock::text ( why && why [ 0 ] ? why : "skipped" );

}

void tests::skip_now ( const char* why ) {

	if ( check_now )
		check_now->skip ( why );

}

bool tests::check::expect ( bool passed, const char* what ) {

	if ( !passed )
		failures.push ( stock::text ( what ) );

	return passed;

}

bool tests::check::same ( int64_t got, int64_t wanted, const char* what ) {

	if ( got == wanted )
		return true;

	stock::writer line;

	line.add ( what ).add ( ": got " ).number ( got ).add ( ", wanted " ).number ( wanted );
	failures.push ( line.take ( ) );

	return false;

}

bool tests::check::same ( const stock::text& got, const char* wanted, const char* what ) {

	if ( got == wanted )
		return true;

	stock::writer line;

	line.add ( what ).add ( ": got \"" ).add ( got ).add ( "\", wanted \"" ).add ( wanted ).add ( "\"" );
	failures.push ( line.take ( ) );

	return false;

}

bool tests::check::close ( double got, double wanted, double slack, const char* what ) {

	double apart = got > wanted ? got - wanted : wanted - got;

	if ( apart <= slack )
		return true;

	stock::writer line;

	line.add ( what ).add ( ": got " ).fixed ( got, 9 ).add ( ", wanted " ).fixed ( wanted, 9 );
	failures.push ( line.take ( ) );

	return false;

}

void tests::suite::add ( const char* name, test run ) {

	entry made;

	made.name = name;
	made.run = run;
	entries.push ( made );

}

void tests::suite::add_timed ( const char* name, test run ) {

	add ( name, run );
	entries.back ( ).timed = true;

}