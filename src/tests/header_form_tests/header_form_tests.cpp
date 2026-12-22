#include "tests/header_form_tests/header_form_tests.h"
#include "tests/conformance_tests/conformance_tests.h"

void tests::partials_are_declared_before_they_are_defined ( check& report ) {

	language_runs ( R"(
		template < class a, class b > struct v { static constexpr int k = 1; };
		template < class b > struct v < int, b >; using early = v < int, char >;
		template < class b > struct v < int, b > { static constexpr int k = 2; int f ( ); }; template < class b > struct v < int, b >;
		template < class b > int v < int, b >::f ( ) { return 20; }
		template < class a > concept big = sizeof ( a ) > 4;
		template < class b > struct v < b, float > { static constexpr int k = 3; int g ( ); }; template < class b > requires big < b > struct v < b, float > { static constexpr int k = 4; int g ( ); };
		template < class b > int v < b, float >::g ( ) { return 30; } template < class b > requires big < b > int v < b, float >::g ( ) { return 40; }
		template < class t, class u > constexpr bool less = sizeof ( t ) < sizeof ( u );
		template < class t, class u > struct side { static constexpr int k = 0; }; template < class t, class u > requires ( less < t, u > ) struct side < t*, u > { static constexpr int k = 1; }; template < class u, class t > requires ( less < t, u > ) struct side < u*, t > { static constexpr int k = 2; };
		int failed ( ) {
			early e; v < char, float > c; v < double, float > d;
			if ( e.k != 2 || e.f ( ) != 20 || v < char, char >::k != 1 ) return 1;
			if ( c.k != 3 || c.g ( ) != 30 || d.k != 4 || d.g ( ) != 40 ) return 2;
			return side < char*, int >::k == 1 && side < int*, char >::k == 2 && side < int*, int >::k == 0 ? 0 : 3;
		}
	)", "[temp.spec.partial] partial specializations declared first, and told apart by their constraints", report );
	conform_refused ( "template < class a > struct v { };\ntemplate < class a > struct v < a* > { };\ntemplate < class b > struct v < b* > { };\n", "this partial specialization is defined twice", 3, 29, report );

}

void tests::specializations_outlive_a_later_template_body ( check& report ) {

	language_runs ( R"(
		template < class a > constexpr a low ( ) noexcept; template < > constexpr char low < char > ( ) noexcept { return 7; } template < > constexpr short low < short > ( ) noexcept { return 8; }
		int early ( ) { return low < int > ( ); }
		template < class a > constexpr a low ( ) noexcept { return 9; }
		int failed ( ) { return early ( ) == 9 && low < char > ( ) == 7 && low < short > ( ) == 8 ? 0 : 1; }
	)", "[temp.expl.spec] a template defined after its specializations", report );

}

void tests::auto_takes_a_braced_value ( check& report ) {

	language_runs ( R"(
		struct s { static constexpr auto most { static_cast < unsigned > ( -1 ) }; static inline auto letter { 'c' }; };
		auto wide { 2.5 }; const auto three ( 3 ); int second = 5; static auto& same { second }; constexpr decltype ( auto ) exact { ( second ) };
		static_assert ( s::most == 0xFFFFFFFFu && sizeof ( s::letter ) == 1 && sizeof ( wide ) == 8 );
		int failed ( ) { static auto kept { 9 }; auto local { 10 }; same = 6; return second == 6 && &exact == &second && kept + local + three == 22 && wide == 2.5 ? 0 : 1; }
	)", "[dcl.type.auto.deduct] auto started by { } and ( )", report );
	conform_refused ( "auto x { 1, 2 };\n", "auto needs one value to take its type from", 1, 6, report );

}

void tests::namespaces_have_other_names ( check& report ) {

	language_runs ( R"(
		namespace a { namespace b { const int v = 7; int f ( int x ) { return x + 1; } struct t { int k = 3; }; } } namespace c = a::b; namespace d { namespace e = ::a; namespace e = ::a; int g = e::b::v; }
		int failed ( ) { namespace q = d::e; using namespace c; c::t one; return c::f ( 1 ) == 2 && d::g == 7 && q::b::v == 7 && v == 7 && one.k == 3 ? 0 : 1; }
	)", "[namespace.alias] a namespace named again", report );
	conform_refused ( "int v;\nnamespace a = v;\n", "a namespace alias needs a namespace", 2, 15, report );

}

void tests::linkage_without_braces_only_declares ( check& report ) {

	language_runs ( R"(
		extern "C" int linked_outer; extern "C++" int linked_second; struct whole { constexpr whole ( int a ) : v ( a ) { } int v; }; extern "C++" whole linked_third;
		extern "C" { int linked_outer = 4; } int linked_second = 5; whole linked_third ( 6 ); extern "C" int linked_fourth = 7;
		int failed ( ) { return linked_outer == 4 && linked_second == 5 && linked_third.v == 6 && linked_fourth == 7 ? 0 : 1; }
	)", "[dcl.link] a declaration behind extern \"C\" is one, not a definition", report );

}

void tests::parameters_carry_attributes ( check& report ) {

	language_runs ( R"(
		template < class a > constexpr int pick ( [[maybe_unused]] const a x, [[maybe_unused]] int y = 2 ) { return y; } template < class t > using after = t*;
		int plain ( [[maybe_unused]] const int x ) { return 4; } struct has { int m ( [[maybe_unused]] int x ) const { return 6; } };
		int failed ( ) { int two = pick ( 1 ); after < int > p = &two; return *p == 2 && plain ( 1 ) == 4 && has { }.m ( 1 ) == 6 ? 0 : 1; }
	)", "[dcl.fct] attributes in front of the first parameter", report );

}

void tests::typename_starts_a_value_parameter ( check& report ) {

	language_runs ( R"(
		template < class a > struct rule { template < class b, class c > using when = int; using number = long long; };
		struct box { using mine = rule < box >; int v; template < class t, typename mine::template when < t, box > = 0 > box ( t given ) : v ( given ) { } };
		template < typename rule < int >::number n, typename = void > constexpr int width = sizeof ( n ); static_assert ( width < 5 > == 8 );
		template < class t > struct cell { cell& operator = ( const cell& ); cell& operator = ( int ); int v = 1; }; namespace inner { template < class t > struct out { out& operator = ( int ); int v = 0; };
			template < class t > out < t >& out < t >::operator = ( int given ) { v = given; return *this; } }
		int failed ( ) { box b ( 3 ); inner::out < int > o; o = 8; return b.v == 3 && o.v == 8 ? 0 : 1; }
	)", "[temp.param] a value parameter whose type starts with typename", report );

}

void tests::closing_angles_end_two_lists ( check& report ) {

	language_runs ( R"(
		template < bool b, class x, class y > struct choose { using type = x; }; template < class x, class y > struct choose < false, x, y > { using type = y; };
		template < class... t > constexpr bool some = sizeof... ( t ) > 0; template < class b, class... t > struct first { static constexpr int k = 1; }; template < class b, class... t > struct second { static constexpr int k = 2 + sizeof... ( t ); };
		template < class b, class... t > using made = typename choose<some<t...>, first<b, t...>, choose<some<b, t...>, second<b, t...>, first<b, t...>>>::type;
		static_assert ( made < int, char >::k == 1 && made < int >::type::k == 2 );
		int failed ( ) { return 0; }
	)", "[temp.names] >> closing two lists after an expanded pack", report );

}

void tests::vector_calls_are_a_type_of_their_own ( check& report ) {

	language_runs ( R"(
		int __vectorcall over ( int a, float b ) { return a * static_cast < int > ( b ); }
		struct s { int k = 3; int __vectorcall m ( double x ) const noexcept { return k + static_cast < int > ( x ); } static double __vectorcall twice ( double x ) { return x * 2; } };
		template < class f > constexpr int which = 0; template < class r, class... a > constexpr int which < r ( __vectorcall* ) ( a... ) > = 1; template < class r, class... a > constexpr int which < r ( __cdecl* ) ( a... ) > = 2;
		template < class r, class c, class... a > constexpr int which < r ( __vectorcall c::* ) ( a... ) const noexcept > = 3; template < class r, class c, class... a > constexpr int which < r ( c::* ) ( a... ) const noexcept > = 4;
		static_assert ( which < decltype ( &over ) > == 1 && which < int ( * ) ( int ) > == 2 && which < decltype ( &s::m ) > == 3 && which < decltype ( &s::twice ) > == 1 );
		int through ( int ( __vectorcall* f ) ( int, float ) ) { return f ( 4, 5 ); }
		int failed ( ) { s x; auto m = &s::m; return through ( over ) == 20 && ( x.*m ) ( 4 ) == 7 && s::twice ( 1.5 ) == 3 ? 0 : 1; }
	)", "functions called with __vectorcall", report );
	conform_refused ( "double __vectorcall f ( int, int, int, int, double );\ndouble x ( ) { return f ( 1, 2, 3, 4, 5 ); }\n", "__vectorcall with classes of floats or floats past the fourth parameter is not supported", 2, 25, report );

}

void tests::header_form_tests ( suite& into ) {

	into.add ( "partials_are_declared_before_they_are_defined", partials_are_declared_before_they_are_defined );
	into.add ( "specializations_outlive_a_later_template_body", specializations_outlive_a_later_template_body );
	into.add ( "auto_takes_a_braced_value", auto_takes_a_braced_value );
	into.add ( "namespaces_have_other_names", namespaces_have_other_names );
	into.add ( "linkage_without_braces_only_declares", linkage_without_braces_only_declares );
	into.add ( "parameters_carry_attributes", parameters_carry_attributes );
	into.add ( "typename_starts_a_value_parameter", typename_starts_a_value_parameter );
	into.add ( "closing_angles_end_two_lists", closing_angles_end_two_lists );
	into.add ( "vector_calls_are_a_type_of_their_own", vector_calls_are_a_type_of_their_own );

}