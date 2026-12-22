#include "tests/closure_tests/closure_tests.h"
#include "tests/conformance_tests/conformance_tests.h"
#include "tests/language_tests/language_tests.h"

void tests::closures_reach_through_lambdas ( check& report ) {

	language_runs ( R"(
		struct holder {
			int v = 7;
			int two ( ) { auto a = [ this ] { return [ this ] { return v; } ( ); }; return a ( ); }
			int deep ( ) { return [ & ] { return [ & ] ( auto k ) { return [ = ] { return v + k; } ( ); } ( 3 ); } ( ); }
			int copy ( ) { auto a = [ *this ] ( ) mutable { v++; return v; }; a ( ); return a ( ) * 10 + v; }
			int plus = [ this ] { return v + 1; } ( );
		};
		int failed ( ) {
			int a = 1, b = 2, c = 3; holder h;
			auto nested = [ & ] { auto in = [ &, b ] ( int k ) mutable { b += k; a += b; return [ = ] { return a * 10 + b + c; } ( ); }; return in ( 4 ); };
			if ( nested ( ) != 79 || a != 7 || b != 2 ) return 1;
			auto copied = [ = ] { return [ & ] { return [ a ] { return a * 2; } ( ) + b; } ( ); }; a = 50;
			if ( copied ( ) != 16 || sizeof ( copied ) != 8 ) return 2;
			return h.two ( ) == 7 && h.deep ( ) == 10 && h.copy ( ) == 97 && h.plus == 8 ? 0 : 3;
		}
	)", "[expr.prim.lambda.capture] a lambda inside a lambda reaches the locals and the object of every function around it", report );

}

void tests::closures_start_their_own_captures ( check& report ) {

	language_runs ( R"(
		int copies = 0, moves = 0;
		struct watch { int v; watch ( int a ) : v ( a ) { } watch ( const watch& o ) : v ( o.v ) { copies++; } watch ( watch&& o ) : v ( o.v ) { o.v = -1; moves++; } };
		template < class... t > int packs ( t... v ) {
			auto sum = [ v... ] { return ( 0 + ... + v ); }; auto raise = [ &v... ] { ( ( v += 1 ), ... ); }; raise ( );
			auto held = [ ...w = v ] { return ( 0 + ... + w ); }; auto all = [ & ] { return ( v * ... * 1 ); };
			return sum ( ) * 10000 + held ( ) * 100 + all ( );
		}
		int failed ( ) {
			int a = 1, b = 2; watch w ( 5 );
			auto next = [ x = a + 1, &r = b, y { 5 }, z ( 6 ) ] ( ) mutable { r = 20; return ++x + y + z; };
			if ( next ( ) != 14 || next ( ) != 15 || b != 20 ) return 1;
			auto taken = [ q = static_cast < watch&& > ( w ) ] { return q.v; };
			if ( taken ( ) != 5 || w.v != -1 || copies != 0 || moves != 1 ) return 2;
			auto again = taken;
			if ( again ( ) != 5 || copies != 1 ) return 3;
			auto inner = [ f = [ a ] ( int k ) { return a + k; } ] { return f ( 8 ); };
			return packs ( 1, 2, 3 ) == 60924 && packs ( ) == 1 && inner ( ) == 9 ? 0 : 4;
		}
	)", "[expr.prim.lambda.capture] captures with a value of their own, packs included, are built in place once", report );

}

void tests::closures_with_templates_call_like_members ( check& report ) {

	language_runs ( R"(
		template < class t > auto maker ( t a ) { return [ a ] ( auto b ) { return [ a, b ] ( auto c ) { return a * 100 + b * 10 + c; }; }; }
		template < class... f > struct over : f... { using f::operator ( )...; }; template < class... f > over ( f... ) -> over < f... >;
		int failed ( ) {
			int a = 1; short s [ 5 ] = { };
			auto self = [ ] ( auto& me, int n ) -> int { return n < 2 ? n : me ( me, n - 1 ) + me ( me, n - 2 ); };
			over o { [ ] ( int ) { return 1; }, [ ] ( double ) { return 2; }, [ ] ( auto* ) { return 3; } };
			if ( maker ( 1 ) ( 2 ) ( 3 ) != 123 || self ( self, 10 ) != 55 || o ( 1 ) != 1 || o ( 1.0 ) != 2 || o ( &a ) != 3 ) return 1;
			auto length = [ ] < class t, int n > ( t ( &x ) [ n ] ) { return n * sizeof ( t ); };
			auto four = [ ] < class t > requires ( sizeof ( t ) == 4 ) ( t x ) noexcept -> long { return x; };
			if ( length ( s ) != 10 || !noexcept ( four ( 1 ) ) || four.operator ( ) < int > ( 5 ) != 5 || requires { four ( 1.0 ); } ) return 2;
			auto sum = [ ] ( auto... xs ) { return ( xs + ... ); }; auto scaled = [ ] ( int x, int y = 5 ) { return x * y; };
			auto pass = [ & ] ( auto&& f, auto&&... xs ) -> decltype ( auto ) { return f ( static_cast < decltype ( xs )&& > ( xs )... ); };
			auto either = [ a ] ( auto k ) { if constexpr ( sizeof ( k ) == 4 ) return a + k; else return k; };
			return sum ( 1, 2, 3 ) == 6 && scaled ( 3 ) == 15 && pass ( sum, 4, 5 ) == 9 && either ( 1 ) == 2 && either ( 2.5 ) == 2.5 ? 0 : 3;
		}
	)", "[expr.prim.lambda.closure] a lambda with auto or template parameters has a member template to call", report );

}

void tests::closures_live_outside_functions ( check& report ) {

	language_runs ( R"(
		auto triple = [ ] ( int x ) { return x * 3; }; auto size = [ ] ( auto x ) { return sizeof ( x ); }; int ( *entry ) ( int ) = [ ] ( int x ) { return x + 100; };
		static auto held = [ k = triple ( 2 ) ] { return k; }; template < class t > constexpr auto wide = [ ] ( t x ) { return x + sizeof ( t ); };
		int waits ( int ( *f ) ( ) = [ ] { return 44; } ) { return f ( ); } using shape = decltype ( [ ] ( int x ) static { return x + 1; } );
		static_assert ( [ ] ( int x ) { return x * 2; } ( 4 ) == 8 );
		int failed ( ) {
			int a = 9; static auto kept = [ a ] { return a; }; static int once = [ & ] { return a + 1; } ( );
			if ( triple ( 4 ) != 12 || size ( 'c' ) != 1 || entry ( 1 ) != 101 || held ( ) != 6 ) return 1;
			return wide < char > ( 1 ) == 2 && wide < int > ( 1 ) == 5 && waits ( ) == 44 && shape { } ( 1 ) == 2 && kept ( ) == 9 && once == 10 ? 0 : 2;
		}
	)", "[expr.prim.lambda] lambdas stand in globals, variable templates, default arguments, types and static locals", report );

}

void tests::closures_refuse_wrong_captures ( check& report ) {

	conform_refused ( "int f ( int x ) { return [ x, x ] { return x; } ( ); }\n", "x is captured twice", 1, 31, report );
	conform_refused ( "int f ( int x ) { return [ =, x ] { return x; } ( ); }\n", "x is captured already by [ = ]", 1, 31, report );
	conform_refused ( "int f ( int x ) { return [ x ] ( int x ) { return x; } ( 1 ); }\n", "x is both captured and a parameter", 1, 28, report );
	conform_refused ( "auto f = [ & ] { return 1; };\n", "a lambda outside functions has no locals to capture; write [ ]", 1, 10, report );
	conform_refused ( "int f ( int x ) { return [ x ] ( ) static { return 1; } ( ); }\n", "a static lambda cannot capture", 1, 26, report );
	conform_refused ( "void f ( int x ) { [ x ] { [ ] { return x; }; }; }\n", "the lambda does not capture x; name it in [ ] or use [ & ]", 1, 41, report );
	conform_refused ( "int f ( ) { return [ this ] { return 1; } ( ); }\n", "this can only be captured inside a member function", 1, 22, report );

}

void tests::closure_tests ( suite& into ) {

	into.add ( "closures_reach_through_lambdas", closures_reach_through_lambdas );
	into.add ( "closures_start_their_own_captures", closures_start_their_own_captures );
	into.add ( "closures_with_templates_call_like_members", closures_with_templates_call_like_members );
	into.add ( "closures_live_outside_functions", closures_live_outside_functions );
	into.add ( "closures_refuse_wrong_captures", closures_refuse_wrong_captures );

}