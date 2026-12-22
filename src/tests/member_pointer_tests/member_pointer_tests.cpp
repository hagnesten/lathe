#include "tests/member_pointer_tests/member_pointer_tests.h"
#include "tests/conformance_tests/conformance_tests.h"

void tests::member_pointers_reach_fields_and_functions ( check& report ) {

	language_runs ( R"(
		struct one { int a, b; int f ( int k ) { return a + k; } virtual int v ( ) { return 10; } };
		struct two { long long pad; int c; int g ( ) const { return c; } virtual int w ( int k ) { return c * k; } };
		struct both : one, two { int d; int h ( ) noexcept { return d; } int v ( ) override { return 20; } int w ( int k ) override { return c * k + 1; } };
		struct wide { long long x [ 3 ]; };
		struct plain { int n; wide get ( int k ) const { return { { n, k, n + k } }; } };
		typedef int ( both::*call ) ( );
		#ifdef _WIN32
		static_assert ( sizeof ( int one::* ) == 4 && sizeof ( int ( one::* ) ( int ) ) == 8 && sizeof ( call ) == 16 );
		#else
		static_assert ( sizeof ( int one::* ) == 8 && sizeof ( int ( one::* ) ( int ) ) == 16 && sizeof ( call ) == 16 );
		#endif
		int both::*pick ( int k ) { return k == 0 ? &both::a : k == 1 ? static_cast < int both::* > ( &two::c ) : nullptr; }
		call choose ( int k ) { return k == 0 ? static_cast < call > ( &one::v ) : k == 1 ? &both::h : nullptr; }
		int ( both::*shared_call ) ( int ) = &two::w;
		int both::*shared_field = &two::c;
		struct holder { int x; int one::*p; };
		holder zeroed;
		int failed ( ) {
			both b;
			b.a = 1; b.b = 2; b.c = 3; b.d = 4;
			if ( b.*pick ( 0 ) != 1 || ( &b )->*pick ( 1 ) != 3 || pick ( 2 ) != nullptr || pick ( 2 ) ) return 1;
			if ( ( b.*choose ( 0 ) ) ( ) != 20 || ( b.*choose ( 1 ) ) ( ) != 4 || choose ( 2 ) ) return 2;
			if ( ( b.*shared_call ) ( 5 ) != 16 || b.*shared_field != 3 ) return 3;
			int ( two::*back ) ( int ) = static_cast < int ( two::* ) ( int ) > ( shared_call );
			two& part = b;
			if ( ( part.*back ) ( 2 ) != 7 ) return 4;
			const both& fixed = b;
			int ( two::*reads ) ( ) const = &two::g;
			b.*shared_field = 50;
			if ( ( fixed.*reads ) ( ) != 50 || b.c != 50 ) return 5;
			if ( zeroed.p != nullptr || holder ( ).p != nullptr || holder { 3 }.p != nullptr ) return 6;
			wide ( plain::*gives ) ( int ) const = &plain::get;
			plain nine { 9 };
			return ( nine.*gives ) ( 5 ).x [ 2 ] == 14 ? 0 : 7;
		}
	)", "[expr.mptr.oper] .* and ->* reach fields and functions, second bases, virtual functions and results in memory included", report );

}

void tests::member_pointers_cross_virtual_bases ( check& report ) {

	language_runs ( R"(
		struct root { int r; virtual int q ( ) { return 5; } };
		struct left : virtual root { int l; int ml ( ) { return l; } };
		struct right : virtual root { int z; int mr ( ) { return z; } int q ( ) override { return 6; } };
		struct joined : left, right { int j; int mj ( ) { return j; } int q ( ) override { return 7; } };
		static_assert ( sizeof ( int joined::* ) == 8 && sizeof ( int ( joined::* ) ( ) ) == 16 );
		int joined::*shared_field = &joined::j;
		int failed ( ) {
			joined s;
			s.r = 100; s.l = 101; s.z = 102; s.j = 103;
			int ( joined::*calls [ ] ) ( ) = { &joined::mj, &left::ml, &right::mr, &joined::q };
			int wanted [ ] = { 103, 101, 102, 7 };
			for ( int i = 0; i < 4; i++ ) if ( ( s.*calls [ i ] ) ( ) != wanted [ i ] ) return 1;
			int left::*narrow = &left::l;
			int joined::*widened = narrow;
			if ( s.*widened != 101 || s.*shared_field != 103 || widened == shared_field ) return 2;
			narrow = nullptr;
			widened = narrow;
			if ( widened != nullptr ) return 3;
			int ( left::*first ) ( ) = &left::ml;
			int ( joined::*moved ) ( ) = first;
			if ( ( s.*moved ) ( ) != 101 || moved != calls [ 1 ] || moved == calls [ 0 ] ) return 4;
			int ( root::*deepest ) ( ) = &root::q;
			return ( s.*deepest ) ( ) == 7 && ( static_cast < right& > ( s ).*deepest ) ( ) == 7 ? 0 : 5;
		}
	)", "[conv.mem] pointers to members of a base convert to a class that shares it as a virtual base", report );

}

void tests::member_pointers_choose_overloads_and_deduce ( check& report ) {

	language_runs ( R"(
		template < class a, class b > constexpr bool same = false;
		template < class a > constexpr bool same < a, a > = true;
		template < class t > struct parts { static constexpr int kind = 0; };
		template < class t, class c > struct parts < t c::* > { static constexpr int kind = 1; typedef t held; };
		template < class r, class c, class... a > struct parts < r ( c::* ) ( a... ) > { static constexpr int kind = 2, count = sizeof... ( a ); };
		template < class r, class c, class... a > struct parts < r ( c::* ) ( a... ) const > { static constexpr int kind = 3, count = sizeof... ( a ); };
		template < class r, class c, class... a > struct parts < r ( c::* ) ( a... ) const noexcept > { static constexpr int kind = 4, count = sizeof... ( a ); };
		template < class r, class c, class... a > struct parts < r ( c::* ) ( a..., ... ) > { static constexpr int kind = 5, count = sizeof... ( a ); };
		struct s {
			int a;
			const int k = 4;
			int f ( int x, char y ) { return a * 100 + x * 10 + y; }
			int g ( ) const { return 2; }
			int h ( long ) const noexcept { return 3; }
			int v ( int, ... ) { return 4; }
			int over ( int x ) { return x; }
			double over ( double x ) const { return x * 2; }
			static int still ( int x ) { return x + 1; }
			template < class t > t twice ( t x ) { return x + x + a; }
			int on ( ) & { return 1; }
			int on ( ) && { return 2; }
			int use ( int s::*p ) { return this->*p; }
		};
		static_assert ( parts < int >::kind == 0 && parts < decltype ( &s::a ) >::kind == 1 && parts < decltype ( &s::f ) >::kind == 2 && parts < decltype ( &s::f ) >::count == 2 );
		static_assert ( parts < decltype ( &s::g ) >::kind == 3 && parts < decltype ( &s::h ) >::kind == 4 && parts < decltype ( &s::h ) >::count == 1 && parts < decltype ( &s::v ) >::kind == 5 );
		static_assert ( same < parts < const int s::* >::held, const int > && same < decltype ( &s::k ), const int s::* > && same < decltype ( &s::still ), int ( * ) ( int ) > );
		static_assert ( !same < void ( * ) ( ) noexcept, void ( * ) ( ) > && !same < int ( ) const, int ( ) > );
		template < class r, class c, class... a > r invoke_on ( c& on, r ( c::*p ) ( a... ), a... given ) { return ( on.*p ) ( given... ); }
		template < class t, class c > t& reach ( c& on, t c::*p ) { return on.*p; }
		struct smart { s* held; template < class m > int operator->* ( m s::*p ) const { return held->*p + 1000; } };
		int failed ( ) {
			s x { 7 };
			int ( s::*whole ) ( int ) = &s::over;
			double ( s::*real ) ( double ) const = &s::over;
			int ( s::*made ) ( int ) = &s::twice;
			if ( ( x.*whole ) ( 5 ) != 5 || ( x.*real ) ( 1.5 ) != 3 || ( x.*made ) ( 4 ) != 15 || ( *&s::still ) ( 1 ) != 2 ) return 1;
			int ( s::*named ) ( ) & = &s::on;
			int ( s::*passing ) ( ) && = &s::on;
			if ( ( x.*named ) ( ) != 1 || ( s { 1 }.*passing ) ( ) != 2 ) return 2;
			reach ( x, &s::a ) = 9;
			if ( x.use ( &s::a ) != 9 || invoke_on ( x, &s::f, 1, '\2' ) != 912 ) return 3;
			int ( s::*open ) ( int, ... ) = &s::v;
			return ( x.*open ) ( 1, 2, 3.0 ) == 4 && smart { &x }->*&s::a == 1009 ? 0 : 4;
		}
	)", "[over.over] a pointer to member picks the overload its type names, and templates deduce its class, result and parameters", report );

}

void tests::member_pointers_are_constants ( check& report ) {

	language_runs ( R"(
		struct point { int x, y, z; int sum ( ) const { return x + y + z; } int first ( ) const { return x; } };
		constexpr int point::*axes [ 3 ] = { &point::x, &point::y, &point::z };
		constexpr point made { 5, 6, 7 };
		static_assert ( made.*axes [ 1 ] == 6 && ( &made )->*axes [ 2 ] == 7 && axes [ 0 ] != axes [ 1 ] && axes [ 0 ] != nullptr );
		constexpr int joined ( const point& p ) { int n = 0; for ( auto one : axes ) n = n * 10 + p.*one; return n; }
		static_assert ( joined ( made ) == 567 );
		struct row { const char* name; int ( point::*run ) ( ) const; };
		const row rows [ ] = { { "sum", &point::sum }, { "first", &point::first }, { "none", nullptr } };
		template < class t > struct outer { t v; t outer::*own = &outer::v; t get ( ) { return this->*own; } };
		int failed ( ) {
			if ( ( made.*rows [ 0 ].run ) ( ) != 18 || ( made.*rows [ 1 ].run ) ( ) != 5 || rows [ 2 ].run ) return 1;
			outer < int > one { 11 };
			return one.get ( ) == 11 ? 0 : 2;
		}
	)", "[expr.const] pointers to members work at compile time and as constant data", report );

}

void tests::member_pointers_refuse_what_they_cannot_reach ( check& report ) {

	conform_refused ( "struct s { int a; };\nstruct other { };\nint f ( other& x ) {\n\treturn x.*( &s::a );\n}\n", ".* needs an object and a pointer to one of its members, not other and int s::*", 4, 10, report );
	conform_refused ( "struct s { int a : 3; };\nauto p = &s::a;\n", "a bit-field has no address", 2, 11, report );
	conform_refused ( "struct s { int& r; };\nauto p = &s::r;\n", "no pointer can point to a reference member", 2, 11, report );
	conform_refused ( "struct a { int x; };\nstruct b : a { };\nint b::*p = &b::x;\nint a::*q = p;\n", "cannot convert int b::* to int a::*", 4, 9, report );

}

void tests::member_pointer_tests ( suite& into ) {

	into.add ( "member_pointers_reach_fields_and_functions", member_pointers_reach_fields_and_functions );
	into.add ( "member_pointers_cross_virtual_bases", member_pointers_cross_virtual_bases );
	into.add ( "member_pointers_choose_overloads_and_deduce", member_pointers_choose_overloads_and_deduce );
	into.add ( "member_pointers_are_constants", member_pointers_are_constants );
	into.add ( "member_pointers_refuse_what_they_cannot_reach", member_pointers_refuse_what_they_cannot_reach );

}