#include "tests/names_tests/names_tests.h"
#include "stock/strings/writer/writer.h"

void tests::names_are_one_for_the_same_words ( check& report ) {

	stock::text path ( "art/names_test_crate.glb" );
	stock::name first ( path );
	stock::name again ( "art/names_test_crate.glb" );
	stock::name other ( "art/names_test_crate.gl" );

	report.expect ( first == again && first.at == again.at && !( first == other ), "the same words are one name wherever they come from, and other words another" );
	report.expect ( stock::text ( first.get ( ) ) == path && first.size ( ) == path.size ( ), "a name keeps its words" );
	report.expect ( stock::name ( ).empty ( ) && stock::name ( "" ).empty ( ) && stock::name ( stock::text ( ) ) == stock::name ( ) && !first.empty ( ), "no words are no name" );

}

void tests::names_run ( void* given ) {

	names_race& race = *static_cast < names_race* > ( given );

	for ( int32_t i = 0; i < NAMES_TEST_COUNT; i++ )
		race.made [ i ] = stock::name ( stock::writer ( ).add ( "names_test_" ).number ( i ).get ( ) );

}

void tests::names_agree_between_threads ( check& report ) {

	names_race races [ NAMES_TEST_THREADS ];
	os::thread runners [ NAMES_TEST_THREADS ];
	bool started = true;
	bool same = true;
	bool apart = true;

	for ( int32_t t = 0; t < NAMES_TEST_THREADS; t++ )
		started = runners [ t ].start ( names_run, &races [ t ] ) && started;

	for ( os::thread& runner : runners )
		runner.join ( );

	for ( int32_t i = 0; i < NAMES_TEST_COUNT; i++ ) {

		for ( int32_t t = 1; t < NAMES_TEST_THREADS; t++ )
			same = same && races [ t ].made [ i ] == races [ 0 ].made [ i ];

		apart = apart && !races [ 0 ].made [ i ].empty ( ) && ( i == 0 || !( races [ 0 ].made [ i ] == races [ 0 ].made [ i - 1 ] ) );

	}

	report.expect ( started && same && apart, "four threads naming the same 6,000 things at once agree on every one" );

}

void tests::names_tests ( suite& into ) {

	into.add ( "names_are_one_for_the_same_words", names_are_one_for_the_same_words );
	into.add ( "names_agree_between_threads", names_agree_between_threads );

}