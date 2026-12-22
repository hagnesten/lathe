#include "tests/problem_tests/problem_tests.h"
#include "tests/compile_front_tests/compile_front_tests.h"

void tests::problems_expect ( const char* letters, const char* wanted, check& report ) {

	code::translation t;
	code::problems found;
	stock::writer said;

	front_translate ( letters, t, found );

	for ( const code::problem& one : found.items ) {

		said.add ( one.level == code::problem_level::NOTE ? "note " : "" ).number ( one.line ).letter ( ':' ).number ( one.column ).letter ( ' ' );
		said.add ( one.message ).letter ( '\n' );

	}

	report.expect ( stock::equal ( said.get ( ), wanted ), said.get ( ) );

}

void tests::problems_say_where_templates_are_used ( check& report ) {

	problems_expect ( R"(template < class T > struct box { T held; T* bad ( ) { return held; } };
template < class T > int measure ( T given ) {
	box < T > one { given };
	auto ask = [ & ] { return one.bad ( ) != nullptr; };
	return ask ( );
}
int first = 1;
int main ( ) { return measure ( 3 ); }
int plain ( int* p ) { return p; }
)", R"(9:31 cannot convert int* to int
1:63 cannot convert int to int*
note 4:36 in box<int>::bad(), which is used here
note 4:13 in lambda_0::operator()() const, which is used here
note 8:31 in measure<int>(int), which is used here
)", report );

}

void tests::problems_name_the_templates_being_made ( check& report ) {

	problems_expect ( R"(template < class T > struct part { T& many [ 2 ]; };
template < class T > struct whole { part < T > one; };
template < class T > constexpr T* number = T ( 4 );
int size = sizeof ( whole < int > );
int* four = number < int >;
)", R"(1:39 an array holds objects, not references, functions or void
note 2:51 while making part<int>
note 4:36 while making whole<int>
3:35 cannot convert int to int*
note 5:27 while making the template number
)", report );

}

void tests::problems_leave_out_long_trails ( check& report ) {

	problems_expect ( R"(template < int n > int down ( ) { if constexpr ( n == 0 ) { int* p = 5; return *p; } else { return down < n - 1 > ( ); } }
int main ( ) { return down < 20 > ( ); }
)", R"(1:66 cannot convert int to int*
note 1:115 in down<0>(), which is used here
note 1:115 in down<1>(), which is used here
note 1:115 in down<2>(), which is used here
note 1:115 in down<3>(), which is used here
note 1:115 in down<4>(), which is used here
note 1:115 in down<5>(), which is used here
)", report );

}

void tests::problem_tests ( suite& into ) {

	into.add ( "problems_say_where_templates_are_used", problems_say_where_templates_are_used );
	into.add ( "problems_name_the_templates_being_made", problems_name_the_templates_being_made );
	into.add ( "problems_leave_out_long_trails", problems_leave_out_long_trails );

}