#include "tests/list_tests/list_tests.h"
#include "tests/conformance_tests/conformance_tests.h"

void tests::lists_run ( const char* letters, const char* clause, check& report ) {

	stock::writer whole;

	whole.add ( "namespace std { template < class e > class initializer_list { public: constexpr initializer_list ( ) : a ( nullptr ), b ( nullptr ) { } constexpr const e* begin ( ) const { return a; } constexpr const e* end ( ) const { return b; } constexpr unsigned long long size ( ) const { return b - a; } private: const e* a; const e* b; }; }\ntemplate < class e > using il = std::initializer_list < e >;\n" ).add ( letters );
	language_runs ( whole.get ( ), clause, report );

}

void tests::lists_are_built_from_braces ( check& report ) {

	lists_run ( R"(
		int sum ( il < int > l ) { int s = 0; for ( int x : l ) s += x; return s; }
		struct holds { il < int > l; int k; }; template < class... a > int packed ( a... x ) { return sum ( { x..., 100 } ); }
		il < int > twice ( il < int > l ) { return l; } int seven ( ) { return 7; }
		int failed ( ) {
			int a = 5; holds h = { { 1, 2, 3 }, 4 }; il < int > copy { h.l }; il < unsigned char > bytes = { 1, 255 }; il < float > parts = { 1, 2.5f };
			if ( sum ( { 1, 2, 3 } ) != 6 || sum ( { a, a + 1, seven ( ) } ) != 18 || sum ( { } ) != 0 || sum ( { 4, } ) != 4 ) return 1;
			if ( h.l.size ( ) != 3 || h.l.begin ( ) [ 2 ] != 3 || h.k != 4 || copy.begin ( ) != h.l.begin ( ) ) return 2;
			if ( packed ( 1, 2 ) != 103 || packed ( ) != 100 || twice ( { 8, 9 } ).size ( ) != 2 ) return 3;
			return bytes.begin ( ) [ 1 ] == 255 && parts.begin ( ) [ 0 ] == 1.0f && parts.begin ( ) [ 1 ] == 2.5f ? 0 : 4;
		}
	)", "[dcl.init.list] braces make an initializer_list of arguments, locals, members and results", report );

}

void tests::lists_choose_constructors_first ( check& report ) {

	lists_run ( R"(
		struct box {
			int kind; int n = 0; box ( ) : kind ( 1 ) { } box ( int a, int b ) : kind ( 2 ), n ( a + b ) { } box ( il < int > l ) : kind ( 3 ), n ( (int) l.size ( ) ) { }
			box ( il < int > l, int k ) : kind ( 4 ), n ( (int) l.size ( ) + k ) { } box& operator = ( il < int > l ) { kind = 5; n = (int) l.size ( ); return *this; } box& operator += ( il < int > l ) { kind = 6; n += (int) l.size ( ); return *this; }
			int is ( ) const { return kind * 10 + n; }
		};
		struct bare { int n; bare ( il < int > l ) : n ( (int) l.size ( ) ) { } }; struct word { const char* p; word ( const char* s ) : p ( s ) { } };
		struct words { int n; words ( il < word > l ) : n ( (int) l.size ( ) ) { } words ( const char*, const char* ) : n ( -1 ) { } }; struct from : box { from ( ) : box { 1, 2, 3, 4 } { } }; struct keeps { box a, b { 1, 2, 3 }; keeps ( ) : a { 4, 5 } { } };
		box give ( ) { return { 1, 2, 3 }; }
		int failed ( ) {
			box a { 1, 2 }, b ( 1, 2 ), c { }, e { { } }, f { { 1, 2, 3 }, 9 }, g = { 4 }, h ( { 1, 2 } );
			if ( a.is ( ) != 32 || b.is ( ) != 23 || c.is ( ) != 10 || f.is ( ) != 52 || g.is ( ) != 31 || h.is ( ) != 32 ) return 1;
			a = { 1, 2, 3 }; b += { 1, 2 }; c = { }; if ( a.is ( ) != 53 || b.is ( ) != 65 || c.is ( ) != 50 ) return 2;
			if ( bare { }.n != 0 || bare { 1 }.n != 1 || words { "a", "b" }.n != 2 || give ( ).is ( ) != 33 || e.kind != 3 ) return 3;
			box fresh { 1, 2, 3, 4, 5 }; keeps k; return fresh.is ( ) == 35 && from ( ).is ( ) == 34 && k.a.is ( ) == 32 && k.b.is ( ) == 33 ? 0 : 4;
		}
	)", "[over.match.list] a constructor that takes a list comes before the others, except for { } with a default constructor", report );

}

void tests::lists_rank_by_their_worst_value ( check& report ) {

	lists_run ( R"(
		int f ( il < int > ) { return 1; } int f ( il < double > ) { return 2; } int g ( il < long > ) { return 1; } int g ( int ) { return 2; } int k ( int ) { return 1; } int k ( double ) { return 2; }
		struct any { any ( il < int > ) { } }; struct word { word ( const char* ) { } }; int h ( const any& ) { return 1; } int h ( il < word > ) { return 2; }
		int failed ( ) { return f ( { 1, 2 } ) == 1 && f ( { 1.0, 2.0 } ) == 2 && g ( { 1 } ) == 1 && k ( { 1 } ) == 1 && k ( { 1.5 } ) == 2 && h ( { 1, 2 } ) == 1 && h ( { "a", "b" } ) == 2 ? 0 : 1; }
	)", "[over.ics.list] a list ranks as its worst value and comes before other types that rank the same", report );

}

void tests::lists_give_template_arguments ( check& report ) {

	lists_run ( R"(
		template < class t > int of ( std::initializer_list < t > l ) { return (int) l.size ( ) * 100 + (int) sizeof ( t ); } template < class t, unsigned long long n > int row ( const t ( &x ) [ n ] ) { int s = 0; for ( auto& e : x ) s += (int) e; return s * 100 + (int) n; }
		template < class t > struct vec { int n; template < class i > vec ( i, i ) : n ( -1 ) { } vec ( std::initializer_list < t > l ) : n ( (int) l.size ( ) ) { } vec ( int c, t ) : n ( c ) { } vec ( const vec& ) = default; };
		int failed ( ) {
			if ( of ( { 1, 2, 3 } ) != 304 || of ( { 'a', 'b' } ) != 201 || of ( { "a", "bcd" } ) != 208 || row ( { 1, 2, 3 } ) != 603 || row ( { 'a', 'b' } ) != 19502 ) return 1;
			vec v { 1, 2, 3 }; vec w ( 3, 4 ); vec u { v }; vec x = { 1.5, 2.5 }; auto l = { 1.5, 2.5 }; const auto c = { 1, 2 };
			static_assert ( __is_same ( decltype ( v ), vec < int > ) && __is_same ( decltype ( u ), vec < int > ) && __is_same ( decltype ( x ), vec < double > ) && __is_same ( decltype ( l ), std::initializer_list < double > ) && __is_same ( decltype ( c ), const std::initializer_list < int > ) );
			return v.n == 3 && w.n == 3 && u.n == 3 && x.n == 2 && l.size ( ) == 2 && c.begin ( ) [ 1 ] == 2 ? 0 : 2;
		}
	)", "[temp.deduct.call] braces deduce the element of a list, the length of an array and the arguments of a class template", report );

}

void tests::lists_keep_their_values_alive ( check& report ) {

	lists_run ( R"(
		int made = 0; int gone = 0; int copies = 0; struct loud { int v; loud ( int x ) : v ( x ) { made++; } loud ( const loud& o ) : v ( o.v ) { copies++; } ~loud ( ) { gone++; } };
		int total ( il < loud > l ) { int s = 0; for ( const loud& x : l ) s += x.v; return s * 10 + gone; } struct pair { il < loud > l; };
		int failed ( ) {
			int first = total ( { 1, 2, loud ( 3 ) } ); if ( first != 60 || made != 3 || gone != 3 || copies != 0 ) return 1;
			{ il < loud > kept = { 10, 11 }; auto more = { loud ( 12 ) }; pair in = { { 13 } }; if ( gone != 3 || made != 7 || kept.begin ( ) [ 1 ].v != 11 || more.begin ( )->v != 12 || in.l.begin ( )->v != 13 ) return 2; }
			if ( gone != 7 ) return 3; int seen = 0; for ( auto& one : { loud ( 20 ), loud ( 21 ) } ) seen += one.v + gone; return seen == 55 && gone == 9 && copies == 0 ? 0 : 4;
		}
	)", "[dcl.init.list] the values of a named list live as long as it does, of any other until the expression ends, and each is built once", report );

}

void tests::lists_of_globals_are_data ( check& report ) {

	lists_run ( R"(
		int seven ( ) { return 7; } constexpr int sum ( il < int > l ) { int s = 0; for ( int x : l ) s += x; return s; }
		il < int > plain = { 1, 2, 3 }; static const il < il < int > > nested = { { 1, 2 }, { 3 }, { } }; constexpr il < int > fixed = { 4, 5, 6 };
		il < const char* > words = { "one", "two" }; struct word { const char* p; word ( const char* s ) : p ( s ) { } ~word ( ) { } };
		static_assert ( sum ( { 1, 2, 3 } ) == 6 && sum ( fixed ) == 15 && fixed.size ( ) == 3 && fixed.begin ( ) [ 1 ] == 5 );
		int failed ( ) {
			static il < int > local = { seven ( ), 1 }; static il < word > built = { "three", "four" }; if ( sum ( plain ) != 6 || sum ( local ) != 8 || nested.size ( ) != 3 || sum ( nested.begin ( ) [ 0 ] ) != 3 || nested.begin ( ) [ 2 ].size ( ) != 0 ) return 1;
			return words.begin ( ) [ 1 ] [ 1 ] == 'w' && built.begin ( ) [ 1 ].p [ 0 ] == 'f' && built.size ( ) == 2 ? 0 : 2;
		}
	)", "[dcl.init.list] lists of globals, constants and constexpr calls", report );

}

void tests::lists_may_hold_a_length ( check& report ) {

	language_runs ( R"(
		namespace std { template < class e > struct initializer_list { const e* first; unsigned long long length; }; }
		std::initializer_list < int > held = { 7, 8, 9 };
		int last ( std::initializer_list < int > l ) { return l.first [ l.length - 1 ] * 10 + (int) l.length; }
		int failed ( ) { int a = 4; return held.length == 3 && held.first [ 2 ] == 9 && last ( { a, 5 } ) == 52 && last ( { 1, 2, 3, 4 } ) == 44 ? 0 : 1; }
	)", "[support.initlist] a list laid out as a pointer and a length, as libstdc++ lays it out", report );

}

void tests::lists_are_checked ( check& report ) {

	conform_refused ( "void f ( ) { auto x = { 1, 2 }; }\n", "include <initializer_list>", 1, 23, report );
	conform_refused ( "namespace std { template < class e > struct initializer_list { const e* a; unsigned long long n; }; }\nvoid f ( ) { auto x = { 1, 2.5 }; }\n", "auto needs values of one type in { }", 2, 23, report );
	conform_refused ( "namespace std { template < class e > struct initializer_list { const e* a; unsigned long long n; }; }\nvoid f ( ) { std::initializer_list < int > x = { 1, \"a\" }; }\n", "a value in this list does not convert to int", 2, 53, report );
	conform_refused ( "namespace std { template < class e > struct initializer_list { const e* a; unsigned long long n; }; }\nvoid g ( std::initializer_list < int > );\nvoid f ( ) { g ( { 1, 2.5 } ); }\n", "does not always fit int", 3, 23, report );
	conform_refused ( "namespace std { template < class e > struct initializer_list { const e* a; unsigned long long n; }; }\nstruct a { explicit a ( std::initializer_list < int > ); };\nvoid f ( ) { a x = { 1, 2 }; }\n", "is explicit, so = does not use it", 3, 16, report );

}

void tests::lists_only_read_for_their_type_call_nothing ( check& report ) {

	lists_run ( R"(
		template < class t > constexpr bool never = false; template < class t > t&& given ( ) noexcept { static_assert ( never < t > ); } template < class t > t sink ( t ( && ) [ 1 ] );
		template < class t, class u > using made = decltype ( sink < t > ( { given < u > ( ) } ) ); template < class t > struct one { template < class u > auto operator ( ) ( t, u&& ) -> made < t, u >; };
		struct both : one < int >, one < float > { using one < int >::operator ( ); using one < float >::operator ( ); };
		int failed ( ) { return __is_same ( decltype ( both { } ( given < int > ( ), given < int > ( ) ) ), int ) ? 0 : 1; }
	)", "[dcl.init.list] a value that may not fit is looked at without building the function it comes from", report );

}

void tests::list_tests ( suite& into ) {

	into.add ( "lists_are_built_from_braces", lists_are_built_from_braces );
	into.add ( "lists_choose_constructors_first", lists_choose_constructors_first );
	into.add ( "lists_rank_by_their_worst_value", lists_rank_by_their_worst_value );
	into.add ( "lists_give_template_arguments", lists_give_template_arguments );
	into.add ( "lists_keep_their_values_alive", lists_keep_their_values_alive );
	into.add ( "lists_of_globals_are_data", lists_of_globals_are_data );
	into.add ( "lists_may_hold_a_length", lists_may_hold_a_length );
	into.add ( "lists_are_checked", lists_are_checked );
	into.add ( "lists_only_read_for_their_type_call_nothing", lists_only_read_for_their_type_call_nothing );

}