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

void tests::constraints_read_each_condition_alone ( check& report ) {

	language_runs ( R"(
		namespace about { struct pair { int a; int b; }; template < class t > consteval pair of ( ) { return { sizeof ( t ), 1 }; } template < class t, class u = int > constexpr pair facts = of < t > ( ); struct holder { template < bool on > static constexpr bool same = on; }; }
		template < class t > concept wide = t::missing || about::facts < t, int&& >.a > 4 || sizeof ( t ) == 1;
		template < class t > concept both = about::facts < t >.b == 1 && about::holder::same < sizeof ( t ) == 4 && true > && !( sizeof ( t ) == 1 || false );
		static_assert ( wide < double > && wide < char > && !wide < int > && both < int > && !both < char > && !both < double > );
		struct call { template < class t > requires ( about::facts < t >.b != 0 ) constexpr int operator ( ) ( t&& v ) const { return 1; } }; constexpr call go;
		template < class t > concept same_as_int = __is_same ( t, int ); template < class t > concept moved = __is_same ( t, int&& );
		int&& give ( int& x ) { return static_cast < int&& > ( x ); } int plain ( );
		static_assert ( requires ( int& x ) { { give ( x ) } -> moved; { plain ( ) } -> same_as_int; } && !requires ( int& x ) { { x } -> moved; } );
		struct locked { ~locked ( ) = delete; locked ( int ); }; template < class t > concept fresh = requires { new t; }; template < class t > concept freed = requires ( t* p ) { delete p; };
		static_assert ( fresh < int > && !fresh < locked > && freed < int > && !freed < void ( ) > );
		int failed ( ) { int v = 3; return go ( v ) == 1 && go ( 4 ) == 1 ? 0 : 1; }
	)", "[temp.constr.atomic] each condition is worked out alone, with variables of templates, members and values made by calls", report );

}

void tests::constraints_drop_types_that_cannot_be_formed ( check& report ) {

	language_runs ( R"(
		template < class t > int pointer ( t* ) { return 1; } template < class t > int pointer ( ... ) { return 2; }
		template < class t > int rows ( t ( * ) [ 2 ] ) { return 1; } template < class t > int rows ( ... ) { return 2; }
		template < class t > int called ( t ( *p ) ( int ) ) { return p ? 3 : 1; } template < class t > int called ( ... ) { return 2; }
		template < class t > int bound ( t& ( * ) ( ) ) { return 1; } template < class t > int bound ( ... ) { return 2; }
		int failed ( ) {
			if ( pointer < int& > ( 0 ) != 2 || pointer < int > ( 0 ) != 1 || rows < int& > ( 0 ) != 2 || rows < int > ( 0 ) != 1 || rows < void > ( 0 ) != 2 ) return 1;
			return called < int [ 2 ] > ( 0 ) == 2 && called < int& > ( 0 ) == 1 && bound < void > ( 0 ) == 2 && bound < int > ( 0 ) == 1 ? 0 : 2;
		}
	)", "[temp.deduct.general] pointers to references, arrays of references or void and references to void drop a function template", report );
	conform_refused ( "typedef int& r;\nr two [ 2 ];\n", "an array holds objects, not references, functions or void", 2, 3, report );
	conform_refused ( "typedef int& r;\nr* p;\n", "there are no pointers to references", 2, 2, report );
	conform_refused ( "void f ( void& );\n", "there are no references to void", 1, 14, report );

}

void tests::constraints_refuse_what_they_exclude ( check& report ) {

	conform_refused ( "template < class t > concept small = sizeof ( t ) <= 4;\ntemplate < small t > struct box { };\nbox < double > x;\n", "the arguments of box do not meet its constraints", 3, 1, report );
	conform_refused ( "template < class t > requires ( sizeof ( t ) == 1 ) constexpr int size = 1;\nint x = size < int >;\n", "the arguments of size do not meet its constraints", 2, 9, report );

}

void tests::constraint_tests ( suite& into ) {

	into.add ( "constraints_order_function_templates", constraints_order_function_templates );
	into.add ( "constraints_choose_class_and_variable_templates", constraints_choose_class_and_variable_templates );
	into.add ( "constraints_choose_member_functions", constraints_choose_member_functions );
	into.add ( "constraints_read_each_condition_alone", constraints_read_each_condition_alone );
	into.add ( "constraints_drop_types_that_cannot_be_formed", constraints_drop_types_that_cannot_be_formed );
	into.add ( "constraints_refuse_what_they_exclude", constraints_refuse_what_they_exclude );

}