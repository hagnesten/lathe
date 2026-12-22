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

void tests::functions_with_auto_parameters_are_templates ( check& report ) {

	language_runs ( R"(
		template < class... t > int sum ( t... v ) { return ( 0 + ... + v ); }
		int all ( auto first, auto... rest ) { return sum ( rest... ) * 10 + first; } int scaled ( const auto& a, int b ) { return a * b; } int later ( auto x ); int early = 0; int asks ( ) { return later ( 7 ); } int later ( auto x ) { return x + 1; }
		struct tool { template < class t > int operator ( ) ( t a, auto b ) { return sizeof ( t ) * 10 + sizeof ( b ); } int next ( auto z ) const; static auto same ( auto x ) { return x; } tool ( auto x ) : v ( x ) { } int v; friend int join ( tool a, auto b ) { return a.v + b; } };
		int tool::next ( auto z ) const { return z + v; }
		template < class t > struct box { int f ( auto x ) { return sizeof ( t ) * 10 + x; } int g ( auto* p, t k ); auto h ( auto x ) -> decltype ( x + 1.0 ) { return x; } }; template < class t > int box < t >::g ( auto* p, t k ) { return *p + k; }
		int failed ( ) {
			tool one ( 5 ); box < int > wide; box < char > thin; int four = 4; int ( *chosen ) ( int ) = later;
			if ( all ( 1, 2, 3 ) != 51 || all ( 5 ) != 5 || scaled ( 2, 3 ) != 6 || asks ( ) != 8 || later < char > ( 1 ) != 2 || chosen ( 2 ) != 3 ) return 1;
			if ( one ( 1, static_cast < char > ( 2 ) ) != 41 || one.next ( 3 ) != 8 || tool::same ( 2 ) != 2 || join ( one, 5 ) != 10 ) return 2;
			return wide.f ( 1 ) == 41 && thin.f ( 2 ) == 12 && wide.g ( &four, 3 ) == 7 && sizeof ( wide.h ( 1 ) ) == 8 ? 0 : 3;
		}
	)", "[dcl.fct] a parameter written with auto makes a template, in functions, members, constructors and friends", report );

}

void tests::constraints_check_what_auto_stands_for ( check& report ) {

	language_runs ( R"(
		namespace about { template < class t > concept small = sizeof ( t ) <= 4; } using about::small; template < class t, class u > concept same = __is_same ( t, u );
		int size ( small auto x ) { return 1; } int size ( auto x ) { return 2; } int ints ( same < int > auto... x ) { return sizeof... ( x ); } int ints ( ... ) { return -1; } small auto half ( int x ) { return x / 2; }
		int failed ( ) {
			small auto a = 5; const same < int > auto& r = a; about::small auto b = 'c'; int total = 0; int many [ ] = { 1, 2, 3 }; for ( small auto c : many ) total += c;
			if ( small auto h = half ( 9 ); h != 4 || r != 5 || b != 'c' || total != 6 ) return 1;
			return size ( 1 ) == 1 && size ( 2.0 ) == 2 && ints ( 1, 2 ) == 2 && ints ( 1, 2.0 ) == -1 ? 0 : 2;
		}
	)", "[dcl.spec.auto] a constraint before auto is checked for parameters, variables, loops and results", report );
	conform_refused ( "template < class t > concept small = sizeof ( t ) <= 4;\nsmall auto x = 5.0;\n", "this value is double, which does not meet small", 2, 1, report );
	conform_refused ( "template < class t > concept small = sizeof ( t ) <= 4;\nsmall auto f ( double x ) { return x; }\nint main ( ) { return f ( 1.0 ) > 0; }\n", "this value is double, which does not meet small", 2, 1, report );

}

void tests::constraints_name_the_parameters ( check& report ) {

	language_runs ( R"(
		template < class t > concept any = true; template < class t > concept small = sizeof ( t ) < 4;
		struct less {
			template < class a, class b > auto operator ( ) ( const a& l, const b& r ) const requires requires { { l < r } -> any; } { return l < r; }
			template < class a > static int size ( const a& v ) requires ( sizeof ( v ) == 1 ) { return 1; }
			template < class a > static int size ( const a& v ) requires ( sizeof ( v ) == 8 ) { return 8; }
		};
		struct odd { };
		template < class a, class b > constexpr bool ordered = requires ( a x, b y ) { less { } ( x, y ); };
		template < class... t > concept all = ( small < t > && ... );
		template < class... t > requires ( small < t > && ... ) int kind ( t... ) { return 1; } template < class... t > int kind ( t... ) { return 2; }
		int failed ( ) {
			static_assert ( ordered < int, double > && !ordered < int, odd > && all < char, short > && !all < char, int > );
			auto twice = [ ] ( auto v ) requires requires { v + v; } { return v + v; };
			return less { } ( 1, 2.5 ) && less::size ( 'a' ) == 1 && less::size ( 2.0 ) == 8 && twice ( 4 ) == 8 && kind ( 'a', 'b' ) == 1 && kind ( 'a', 1 ) == 2 ? 0 : 1;
		}
	)", "[temp.constr.decl] a requires clause after the declarator sees the parameters, and a fold in it is one condition", report );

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
	into.add ( "functions_with_auto_parameters_are_templates", functions_with_auto_parameters_are_templates );
	into.add ( "constraints_check_what_auto_stands_for", constraints_check_what_auto_stands_for );
	into.add ( "constraints_name_the_parameters", constraints_name_the_parameters );
	into.add ( "constraints_refuse_what_they_exclude", constraints_refuse_what_they_exclude );

}