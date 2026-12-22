#include "tests/constraint_tests/constraint_tests.h"
#include "tests/conformance_tests/conformance_tests.h"
#include "tests/language_tests/language_tests.h"

void tests::constraints_order_function_templates ( check& report ) {

	language_runs ( R"(
		template < class t > concept small = sizeof ( t ) <= 4;
		template < class t > concept tiny = small < t > && sizeof ( t ) <= 2;
		template < class t > concept uneven = tiny < t > || sizeof ( t ) == 8;
		namespace outer { namespace inner { template < class t, int least = 1 > concept wide = sizeof ( t ) > least; } }
		template < small t > constexpr int named ( t ) { return 1; }
		template < tiny t > constexpr int named ( t ) { return 2; }
		template < class t > constexpr int named ( t ) { return 3; }
		static_assert ( named ( 1 ) == 1 && named ( short ( 1 ) ) == 2 && named ( 1.0 ) == 3 );
		template < class t > requires small < t > constexpr int clause ( t ) { return 1; }
		template < class t > requires small < t > && ( sizeof ( t ) == 1 ) constexpr int clause ( t ) { return 2; }
		template < class t > constexpr int clause ( t ) requires ( !small < t > ) { return 3; }
		static_assert ( clause ( 1 ) == 1 && clause ( 'a' ) == 2 && clause ( 1.0 ) == 3 );
		template < class t > constexpr int either ( t ) requires uneven < t > { return 1; }
		template < class t > constexpr int either ( t ) requires tiny < t > { return 2; }
		static_assert ( either ( 1.0 ) == 1 && either ( 'a' ) == 2 );
		template < outer::inner::wide t > constexpr int qualified ( t ) { return 1; }
		template < ::outer::inner::wide < 4 > t > constexpr int qualified ( t ) { return 2; }
		constexpr int qualified ( ... ) { return 3; }
		static_assert ( qualified ( 1 ) == 1 && qualified ( 'a' ) == 3 );
		template < class t > requires small < t > constexpr int both ( t ) requires ( sizeof ( t ) == 4 ) { return 1; }
		constexpr int both ( ... ) { return 2; }
		static_assert ( both ( 1 ) == 1 && both ( 'a' ) == 2 && both ( 1.0 ) == 2 );
		int failed ( ) { return 0; }
	)", "[temp.constr.order] the more constrained of two equal templates is called, through concepts, && and ||", report );

	conform_refused ( "template < class t > requires ( sizeof ( t ) > 1 ) int f ( t ) { return 1; }\ntemplate < class t > requires ( sizeof ( t ) > 1 ) int f ( t ) requires ( sizeof ( t ) > 1 ) { return 2; }\nint x = f ( 1 );\n", "the call to f is ambiguous", 3, 11, report );

}

void tests::constraints_choose_class_and_variable_templates ( check& report ) {

	language_runs ( R"(
		template < class t > concept small = sizeof ( t ) <= 4;
		template < class t > concept tiny = small < t > && sizeof ( t ) <= 2;
		template < class t > struct kind { static constexpr int value = 1; };
		template < class t > requires small < t > struct kind < t > { static constexpr int value = 2; };
		template < class t > struct kind < t* > { static constexpr int value = 3; };
		template < tiny t > struct kind < t* > { static constexpr int value = 4; };
		static_assert ( kind < double >::value == 1 && kind < int >::value == 2 && kind < int* >::value == 3 && kind < char* >::value == 4 );
		template < class t > constexpr int number = 1;
		template < small t > constexpr int number < t > = 2;
		template < class t > requires tiny < t > constexpr int number < t > = 3;
		static_assert ( number < double > == 1 && number < int > == 2 && number < char > == 3 );
		template < small t > struct only { };
		template < small t > using pointer = t*;
		template < class t > constexpr int holds ( only < t >* ) { return 1; }
		template < class t > constexpr int holds ( ... ) { return 0; }
		template < class t > constexpr int points ( pointer < t > ) { return 1; }
		template < class t > constexpr int points ( ... ) { return 0; }
		static_assert ( holds < int > ( nullptr ) == 1 && holds < double > ( nullptr ) == 0 && points < int > ( nullptr ) == 1 && points < double > ( nullptr ) == 0 );
		int failed ( ) { return 0; }
	)", "[temp.spec.partial.order] constraints choose among partial specializations and drop classes and aliases from a call", report );

}

void tests::constraints_choose_member_functions ( check& report ) {

	language_runs ( R"(
		template < class t > concept small = sizeof ( t ) <= 4;
		template < class t > concept tiny = small < t > && sizeof ( t ) <= 2;
		template < class t > struct box {
			int size ( ) { return 1; }
			int size ( ) requires small < t > { return 2; }
			int size ( ) requires tiny < t > { return 3; }
			int later ( ) const requires small < t >;
			int later ( ) const requires ( !small < t > );
		};
		template < class t > int box < t >::later ( ) const requires small < t > { return 10; }
		template < class t > int box < t >::later ( ) const requires ( !small < t > ) { return 20; }
		int failed ( ) {
			if ( box < double > ( ).size ( ) != 1 || box < int > ( ).size ( ) != 2 || box < char > ( ).size ( ) != 3 ) return 1;
			return box < int > ( ).later ( ) == 10 && box < double > ( ).later ( ) == 20 ? 0 : 2;
		}
	)", "[over.match.best] a member function whose constraint fails is left out, and the most constrained of the rest is called", report );

}

void tests::constraints_refuse_what_they_exclude ( check& report ) {

	conform_refused ( "template < class t > concept small = sizeof ( t ) <= 4;\ntemplate < small t > struct box { };\nbox < double > x;\n", "the arguments of box do not meet its constraints", 3, 1, report );
	conform_refused ( "template < class t > requires ( sizeof ( t ) == 1 ) constexpr int size = 1;\nint x = size < int >;\n", "the arguments of size do not meet its constraints", 2, 9, report );

}

void tests::constraint_tests ( suite& into ) {

	into.add ( "constraints_order_function_templates", constraints_order_function_templates );
	into.add ( "constraints_choose_class_and_variable_templates", constraints_choose_class_and_variable_templates );
	into.add ( "constraints_choose_member_functions", constraints_choose_member_functions );
	into.add ( "constraints_refuse_what_they_exclude", constraints_refuse_what_they_exclude );

}