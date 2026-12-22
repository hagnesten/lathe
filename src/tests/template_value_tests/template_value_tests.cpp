#include "tests/template_value_tests/template_value_tests.h"
#include "tests/conformance_tests/conformance_tests.h"

void tests::addresses_are_template_arguments ( check& report ) {

	language_runs ( R"(
		int count = 4; int row [ 3 ] = { 10, 20, 30 }; static int hidden = 6; constexpr char word [ ] = "word";
		struct node { int v; node* next; }; node last { 3, nullptr }; node first { 2, &last };
		struct button { int hits = 0; static int made; void press ( int n ) { hits += n; } int seen ( ) const { return hits; } virtual int size ( ) { return 8; } }; int button::made = 5;
		struct wide : button { int size ( ) override { return 9; } };
		int plus ( int n ) { return n + 1; } int twice ( int n ) { return n * 2; } int over ( int n ) { return n; } int over ( char n ) { return n + 100; }
		template < int* p > int at ( ) { return *p; } template < int& r > int& of ( ) { return r; } template < const char* p > char letter ( ) { return p [ 2 ]; }
		template < int ( *...f ) ( int ) > int chain ( int n ) { ( ( n = f ( n ) ), ... ); return n; } template < int ( &f ) ( char ) > int by_char ( ) { return f ( 1 ); }
		template < int button::*m > int& field ( button& b ) { return b.*m; } template < auto m, class c, class... a > auto call ( c& to, a... given ) { return ( to.*m ) ( given... ); }
		template < const node* n > struct walk { static constexpr int own = 1; static int sum ( ) { return n->v + n->next->v; } };
		template < class t > struct uses { template < t* p > static t get ( ) { return *p; } };
		int failed ( ) { button b; wide w;
			if ( at < &count > ( ) != 4 || at < row > ( ) != 10 || at < &row [ 2 ] > ( ) != 30 || at < &button::made > ( ) != 5 || at < &hidden > ( ) != 6 || at < &last.v > ( ) != 3 ) return 1;
			of < row [ 1 ] > ( ) = 25; of < count > ( )++;
			if ( row [ 1 ] != 25 || count != 5 || letter < word > ( ) != 'r' ) return 2;
			if ( chain < plus, &twice, plus > ( 3 ) != 9 || by_char < over > ( ) != 101 ) return 3;
			call < &button::press > ( b, 4 ); call < &button::press > ( b, 5 ); field < &button::hits > ( b ) *= 2;
			if ( call < &button::seen > ( b ) != 18 || call < &button::size > ( w ) != 9 ) return 4;
			return walk < &first >::sum ( ) == 5 && uses < int >::get < &count > ( ) == 5 ? 0 : 5; }
	)", "[temp.arg.nontype] addresses, references, functions and members as arguments", report );

}

void tests::classes_and_floats_are_template_arguments ( check& report ) {

	language_runs ( R"(
		template < class a, class b > constexpr bool same = false; template < class a > constexpr bool same < a, a > = true;
		struct range { int low; int high; }; struct options { bool loud = false; int level = 1; double scale = 1.0; range limits { 2, 7 }; const char* name = nullptr; };
		struct fixed { int raw; constexpr fixed ( int whole ) : raw ( whole * 256 ) { } constexpr fixed ( double part ) : raw ( static_cast < int > ( part * 256.0 ) ) { } };
		template < options o = { } > int run ( ) { if constexpr ( o.loud ) return o.level * 100 + o.limits.high; else return static_cast < int > ( o.level * o.scale * 10 ) + o.limits.low; }
		template < range r > struct within { static constexpr int width = r.high - r.low; static const range* where ( ) { return &r; } };
		template < fixed f > constexpr int raw = f.raw; template < double d > double half ( ) { return d / 2; } template < auto f > auto apply ( int n ) { return f ( n ); }
		constexpr range middle { 3, 5 }; struct empty { }; template < empty > constexpr int tagged = 3;
		int failed ( ) {
			if ( run ( ) != 12 || run < options { true, 5 } > ( ) != 507 || run < options { .level = 3, .scale = 2.5 } > ( ) != 77 || run < { false, 2 } > ( ) != 22 ) return 1;
			static_assert ( within < range { 3, 5 } >::width == 2 && same < within < middle >, within < range { 6 - 3, 5 } > > && !same < within < middle >, within < range { 3, 6 } > > );
			if ( within < middle >::where ( ) != within < range { 3, 5 } >::where ( ) || within < middle >::where ( )->high != 5 ) return 2;
			static_assert ( raw < 2 > == 512 && raw < 0.5 > == 128 && tagged < { } > == 3 );
			return half < 2.5 > ( ) == 1.25 && half < 3 > ( ) == 1.5 && apply < [ ] ( int n ) { return n + 100; } > ( 1 ) == 101 ? 0 : 3; }
	)", "[temp.param]/8 classes, lambdas and floating values as arguments, equal when every field is", report );

}

void tests::template_values_choose_partials_and_give_their_types ( check& report ) {

	language_runs ( R"(
		int a; int b; struct node { int v; short w; int get ( ) { return v; } };
		template < auto v > struct pick { static constexpr int kind = 0; }; template < auto* p > struct pick < p > { static constexpr int kind = 1; }; template < > struct pick < &a > { static constexpr int kind = 2; };
		template < class c, class t, t c::*m > struct pick < m > { static constexpr int kind = 3; using owner = c; static t& at ( c& of ) { return of.*m; } };
		template < auto... all > constexpr int count = sizeof... ( all ); template < auto > struct tag { };
		template < auto x, auto y > constexpr bool equal ( tag < x >, tag < y > ) { return x == y; } template < auto x > auto value ( tag < x > ) { return x; }
		template < class t, t v > struct holds { }; template < class t, t v > int size ( holds < t, v > ) { return sizeof ( v ); }
		template < decltype ( auto ) r > int& given ( ) { return r; }
		int failed ( ) { node n { 7, 8 }; a = 5; b = 6;
			static_assert ( pick < 1 >::kind == 0 && pick < 1.5 >::kind == 0 && pick < &b >::kind == 1 && pick < &a >::kind == 2 && pick < &node::v >::kind == 3 && sizeof ( pick < &node::w >::at ( n ) ) == 2 );
			static_assert ( count < 1, &a, 'c', nullptr, 2.5f, &node::get > == 6 && equal ( tag < &a > { }, tag < &a > { } ) && !equal ( tag < 3 > { }, tag < 4 > { } ) );
			pick < &node::v >::at ( n ) = 9; given < ( b ) > ( )++;
			return n.v == 9 && b == 7 && *value ( tag < &a > { } ) == 5 && size ( holds < short, 3 > { } ) == 2 && size ( holds < int*, &a > { } ) == 8 ? 0 : 1; }
	)", "[temp.deduct.type] partial specializations and parameters take the type of a value", report );

}

void tests::strings_name_types_through_literal_operators ( check& report ) {

	language_runs ( R"(
		template < int n > struct text { char letters [ n ] { }; constexpr text ( const char ( &from ) [ n ] ) { for ( int i = 0; i < n; i++ ) letters [ i ] = from [ i ]; } constexpr int size ( ) const { return n - 1; } };
		template < class a, class b > constexpr bool same = false; template < class a > constexpr bool same < a, a > = true;
		template < text t > struct named { static constexpr int size = t.size ( ); static constexpr char last = t.letters [ t.size ( ) - 1 ]; }; template < text t > int sum ( ) { int all = 0; for ( char one : t.letters ) all += one; return all; }
		template < text t > constexpr named < t > operator""_n ( ) { return { }; } constexpr int operator""_n ( const char*, unsigned long long size ) { return static_cast < int > ( size ) + 1000; }
		constexpr int operator""_len ( const char*, unsigned long long size ) { return static_cast < int > ( size ); }
		int failed ( ) {
			static_assert ( same < decltype ( "abc"_n ), named < "abc" > > && !same < named < "abc" >, named < "abd" > > && "four"_n.size == 4 && "four"_n.last == 'r' && "four"_len == 4 );
			return sum < "ab" > ( ) == 195 ? 0 : 1; }
	)", "[lex.ext]/5 a string as the argument of a literal operator template and of a class with deduced arguments", report );

}

void tests::template_values_are_named_as_msvc_names_them ( check& report ) {

	const char* names [ 14 ] = {
		"??$p@$1?x@@3HA@@YAXXZ", "??$p@$C1?row@@3PAHA02@@@YAXXZ", "??$p@$0A@@@YAXXZ", "??$r@$1?x@@3HA@@YAXXZ", "??$f@$1?fn@@YAHH@Z@@YAXXZ", "??$m@$03@@YAXXZ", "??$c@$1?f@s@@QEAAHXZ@@YAXXZ",
		"??$a@$MPEAH1?x@@3HA@@YAXXZ", "??$a@$MNBDPPIAAAAAAAAAAAA@@@YAXXZ", "??$a@$2Upair@@H00PEAHE?x@@3HA@@@YAXXZ", "??$a@$MPEQs@@H03@@YAXXZ", "??$l@$2Uline@@3H00@01@@MADPMAAAAA@@@@YAPEBUline@@XZ",
		"??__N2Uline@@3H00@01@@MADPMAAAAA@@@", "??$t@PEAH$1?x@@3HA@@YAXXZ"
	};

	conform_names (
		"int x; int row [ 4 ]; int fn ( int a ) { return a; } struct s { int a; int b; int f ( ) { return a; } }; struct pair { int n; int* p; }; struct line { int at [ 2 ]; float w; };\n"
		"template < int* v > void p ( ) { } template < int& v > void r ( ) { } template < int ( *v ) ( int ) > void f ( ) { } template < int s::*v > void m ( ) { } template < int ( s::*v ) ( ) > void c ( ) { } template < auto v > void a ( ) { } template < line v > const line* l ( ) { return &v; } template < class k, k v > void t ( ) { }\n"
		"void use ( ) { p < &x > ( ); p < &row [ 3 ] > ( ); p < nullptr > ( ); r < x > ( ); f < fn > ( ); m < &s::b > ( ); c < &s::f > ( ); a < &x > ( ); a < 1.5 > ( ); a < pair { 1, &x } > ( ); a < &s::b > ( ); l < line { { 1, 2 }, 1.5f } > ( ); t < int*, &x > ( ); }\n",
		names, 14, "functions instantiated with addresses, floating values and classes get the names clang gives them on Windows", report );

}

void tests::template_values_are_checked ( check& report ) {

	conform_refused ( "template < int* p > struct at { };\nint x [ 2 ];\nint* q = x;\nat < q > a;\n", "this template argument is not a constant: it reads a global that is not a constant", 4, 6, report );
	conform_refused ( "template < int* p > struct at { };\nint x;\nat < &x + 1 > a;\n", "a template argument points only to a variable or function that has a name, or to a part of one", 3, 6, report );
	conform_refused ( "template < const char* p > struct at { };\nat < \"text\" > a;\n", "a template argument points only to a variable or function that has a name, or to a part of one", 2, 6, report );
	conform_refused ( "template < int n > struct at { };\nat < 2.5 > a;\n", "a template argument does not convert from double to int", 2, 6, report );
	conform_refused ( "struct root { }; struct leaf : root { };\ntemplate < root* p > struct at { };\nleaf x;\nat < &x > a;\n", "a template argument does not convert from leaf* to root*", 4, 6, report );
	conform_refused ( "union either { int a; float b; };\ntemplate < either e > struct at { };\nat < either { 1 } > a;\n", "a union cannot be a template argument yet", 3, 4, report );
	conform_refused ( "template < int& r > struct at { };\nat < 3 > a;\n", "a reference that is not const needs a value of its own type", 2, 4, report );

}

void tests::template_value_tests ( suite& into ) {
	into.add ( "addresses_are_template_arguments", addresses_are_template_arguments );
	into.add ( "classes_and_floats_are_template_arguments", classes_and_floats_are_template_arguments );
	into.add ( "template_values_choose_partials_and_give_their_types", template_values_choose_partials_and_give_their_types );
	into.add ( "strings_name_types_through_literal_operators", strings_name_types_through_literal_operators );
	into.add ( "template_values_are_named_as_msvc_names_them", template_values_are_named_as_msvc_names_them );
	into.add ( "template_values_are_checked", template_values_are_checked );

}