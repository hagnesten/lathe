#include "proof/suite/suite.h"
#include "base/writer/writer.h"

bool proof::check::expect ( bool passed, const char* what ) {

	if ( !passed )
		failures.push ( base::text ( what ) );

	return passed;

}

bool proof::check::same ( int64_t got, int64_t wanted, const char* what ) {

	if ( got == wanted )
		return true;

	base::writer line;

	line.add ( what ).add ( ": got " ).number ( got ).add ( ", wanted " ).number ( wanted );
	failures.push ( line.take ( ) );

	return false;

}

bool proof::check::same ( const base::text& got, const char* wanted, const char* what ) {

	if ( got == wanted )
		return true;

	base::writer line;

	line.add ( what ).add ( ": got \"" ).add ( got ).add ( "\", wanted \"" ).add ( wanted ).add ( "\"" );
	failures.push ( line.take ( ) );

	return false;

}

bool proof::check::close ( double got, double wanted, double slack, const char* what ) {

	double apart = got > wanted ? got - wanted : wanted - got;

	if ( apart <= slack )
		return true;

	base::writer line;

	line.add ( what ).add ( ": got " ).fixed ( got, 9 ).add ( ", wanted " ).fixed ( wanted, 9 );
	failures.push ( line.take ( ) );

	return false;

}

void proof::suite::add ( const char* name, test run ) {

	entry made;

	made.name = name;
	made.run = run;
	entries.push ( made );

}