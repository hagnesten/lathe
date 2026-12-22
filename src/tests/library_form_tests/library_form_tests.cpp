#include "tests/library_form_tests/library_form_tests.h"
#include "tests/conformance_tests/conformance_tests.h"
#include "code/compile/front/translate/translate.h"

void tests::several_packs_follow_each_other ( check& report ) {

	language_runs ( R"(
		template < class... x > struct list { };
		template < class... a > struct both { template < class... b > both ( list < b... >, const a&... first, b&&... second ) : v ( ( 0 + ... + first ) * 100 + ( 0 + ... + second ) * 10 + sizeof... ( first ) - sizeof... ( second ) ) { } int v; };
		template < class... a > struct outer { template < class... b > static int count ( a... first, b... second ) { return sizeof... ( first ) * 10 + ( 0 + ... + second ); } };
		template < class f, class... a > auto apply ( f&& g, a&&... given ) noexcept ( noexcept ( g ( given... ) ) ) -> decltype ( g ( given... ) ) { return g ( given... ); }
		int sum ( int x, int y ) noexcept { return x + y; } double half ( double x ) { return x / 2; }
		static_assert ( __is_same ( decltype ( apply ( half, 3.0 ) ), double ) && noexcept ( apply ( sum, 1, 2 ) ) && !noexcept ( apply ( half, 3.0 ) ) );
		int failed ( ) { return outer < int, char >::count ( 1, 'a', 4, 5 ) == 29 && apply ( sum, 3, 4 ) == 7 && both < int, int > ( list < int > { }, 1, 2, 3 ).v == 331 ? 0 : 1; }
	)", "[temp.variadic] functions with more than one parameter pack, and packs named after ->", report );

}

void tests::fixed_conditions_drop_the_other_branch ( check& report ) {

	language_runs ( R"(
		template < class a, class b > constexpr bool same = __is_same ( a, b ); struct tag { }; struct yes { constexpr operator bool ( ) const { return true; } };
		constexpr int size ( int n ) { return n * 2; }
		template < class... t > int pick ( t&&... given ) { if constexpr ( sizeof... ( t ) == 1 && ( same < tag, t > && ... ) ) return ( given.missing + ... ); else if constexpr ( size ( sizeof... ( t ) ) == 4 ) return 2; else return 3; }
		template < class t > int held ( t x ) { if constexpr ( yes { } ) return 5; else return x.missing; }
		template < class t > int started ( ) { if constexpr ( constexpr int n = sizeof ( t ); n > 4 ) return n; else return t::missing; }
		int failed ( ) { return pick ( 1 ) == 3 && pick ( 1, 2 ) == 2 && held ( 1 ) == 5 && started < double > ( ) == 8 ? 0 : 1; }
	)", "[stmt.if] conditions of if constexpr made of folds, calls and classes", report );
	conform_refused ( "int f ( int x ) { if constexpr ( x > 1 ) return 1; return 0; }\n", "if constexpr needs a constant condition", 1, 32, report );

}

void tests::constructors_hold_constraints ( check& report ) {

	language_runs ( R"(
		template < class t > concept small = sizeof ( t ) <= 4;
		template < class t > struct box { int which; box ( ) requires small < t > : which ( 1 ) { } box ( ) requires ( !small < t > ) : which ( 2 ) { } explicit operator int ( ) const requires small < t > { return 9; } };
		static_assert ( __is_constructible ( int, box < char > ) && !__is_constructible ( int, box < double > ) );
		int failed ( ) { box < char > a; box < double > b; return a.which == 1 && b.which == 2 && static_cast < int > ( a ) == 9 ? 0 : 1; }
	)", "[dcl.decl] requires after constructors and conversion functions", report );

}

void tests::unions_start_only_an_initialized_member ( check& report ) {

	language_runs ( R"(
		int built = 0; struct part { int v; part ( int x ) : v ( x ) { built++; } }; struct counted { int v = 7; counted ( ) { built += 10; } }; template < class t > struct wrap { t v; };
		struct bare { union { wrap < part > held; }; bare ( ) { } }; struct named { union { counted held; int k; }; named ( ) { k = 3; } }; struct chosen { union { wrap < part > held; int k; }; chosen ( ) : held { part ( 4 ) } { } };
		union second { int k; float f = 2.5f; }; struct inside { union { int k; int j = 9; }; int z = 4; }; struct deep { union { struct { int a = 6; int b = 8; }; long long c; }; };
		int failed ( ) {
			bare a; named b; if ( built != 0 || b.k != 3 ) return 1;
			chosen c; if ( built != 1 || c.held.v.v != 4 ) return 2;
			second d; second e { }; inside f; inside g { }; deep h; return d.f == 2.5f && e.f == 2.5f && f.j == 9 && g.j == 9 && f.z == 4 && h.a == 6 && h.b == 8 ? 0 : 3;
		}
	)", "[class.base.init] members of unions without an initializer stay unbuilt", report );

}

void tests::decltype_starts_a_name ( check& report ) {

	language_runs ( R"(
		struct s { using type = int; static constexpr int v = 6; static int twice ( int x ) { return x * 2; } struct in { char c; }; }; s held;
		template < class t > t make ( ); template < class t > struct of { using type = typename decltype ( make < t > ( ) )::type; static constexpr int n = decltype ( make < t > ( ) )::v + 1; };
		static_assert ( __is_same ( of < s >::type, int ) && of < s >::n == 7 );
		int failed ( ) { decltype ( held )::type x = decltype ( held )::v; decltype ( held )::in y { 'c' }; return x == 6 && decltype ( held )::twice ( 4 ) == 8 && y.c == 'c' ? 0 : 1; }
	)", "[expr.prim.id.qual] decltype ( ) in front of ::", report );
	conform_refused ( "int x;\ndecltype ( x )::type y;\n", "this type has no members to name with ::", 2, 1, report );

}

void tests::templates_are_arguments ( check& report ) {

	language_runs ( R"(
		template < class... t > struct one { }; template < class... t > struct two { };
		template < template < class... > class > constexpr int which = 1; template < > constexpr int which < two > = 2; static_assert ( which < one > == 1 && which < two > == 2 );
		template < template < class... > class a, template < class... > class b > constexpr bool same = false; template < template < class... > class a > constexpr bool same < a, a > = true; static_assert ( same < one, one > && !same < one, two > );
		template < class, class, template < class... > class > struct fill; template < class t, int... i > struct counts { }; template < class t, int > using always = t;
		template < class t, int... i, template < class... > class into > struct fill < t, counts < int, i... >, into > { using type = into < always < t, i >... >; }; static_assert ( __is_same ( fill < char, counts < int, 0, 1 >, two >::type, two < char, char > ) );
		template < class t, template < class... > class of > constexpr bool made_from = false; template < template < class... > class of, class... a > constexpr bool made_from < of < a... >, of > = true;
		template < template < class > class of > int number ( ) { return 5; }
		template < class t > struct self { static constexpr bool plain = made_from < int, self >, nested = made_from < self < int >, self >, own = made_from < self, self >; static int called ( ) { return number < self > ( ); } };
		static_assert ( !self < int >::plain && self < int >::nested && self < int >::own );
		int failed ( ) { return self < char >::called ( ) == 5 ? 0 : 1; }
	)", "[temp.arg.template] templates deduced, compared, and named by the class itself", report );

}

void tests::null_pointers_are_arguments ( check& report ) {

	language_runs ( R"(
		struct s { int a; void f ( ); }; template < int* p = nullptr > constexpr bool empty ( ) { return p == nullptr; } template < int s::* m > constexpr bool no_field ( ) { return m == nullptr; } template < void ( s::* m ) ( ) > constexpr bool no_function ( ) { return !m; }
		static_assert ( empty < > ( ) && empty < nullptr > ( ) && no_field < nullptr > ( ) && no_function < nullptr > ( ) );
		template < int n, int ( * ) [ n != 0 ] = nullptr > int pick ( int ) { return 1; } template < int n, int ( * ) [ n == 0 ] = nullptr > int pick ( int ) { return 2; }
		template < class t, int t::* = nullptr > int kind ( t ) { return 1; } int kind ( ... ) { return 2; } template < int n > int either ( ) { return n; } template < int* p > int either ( ) { return 2; }
		int failed ( ) { return pick < 1 > ( 0 ) == 1 && pick < 0 > ( 0 ) == 2 && kind ( s { } ) == 1 && kind ( 3 ) == 2 && either < nullptr > ( ) == 2 ? 0 : 1; }
	)", "[temp.arg.nontype] nullptr for a pointer parameter", report );
	conform_refused ( "template < int* p > struct s { };\ns < 0 > x;\n", "a pointer parameter does not take a number", 2, 3, report );
	conform_refused ( "template < int n > struct s { };\ns < nullptr > x;\n", "nullptr is an argument only for a parameter that is a pointer", 2, 3, report );

}

void tests::null_member_pointers_match_msvc ( check& report ) {

	language_runs ( R"(
		struct plain { int a; }; struct table { virtual void g ( ) { } int q; }; struct derived : table { int t; }; struct joined : plain, table { int z; }; struct shares : virtual plain { int z; }; struct holds { int table::* p; int plain::* q; };
		#ifdef _WIN32
		typedef int plain_bits; constexpr int with_table = 0; constexpr long long shared = -4294967296ll;
		#else
		typedef long long plain_bits; constexpr int with_table = -1; constexpr long long shared = -1;
		#endif
		template < class t > plain_bits bits ( t m ) { return __builtin_bit_cast ( plain_bits, m ); } int derived::* moved ( int table::* m ) { return m; }
		int failed ( ) {
			int plain::* a = nullptr; int table::* b = nullptr; int derived::* c = nullptr; int joined::* d = nullptr; int shares::* e = nullptr; holds h { };
			if ( bits ( a ) != -1 || bits ( b ) != with_table || bits ( c ) != with_table || bits ( d ) != with_table || __builtin_bit_cast ( long long, e ) != shared ) return 1;
			if ( bits ( h.p ) != with_table || bits ( h.q ) != -1 || h.p || moved ( b ) ) return 2;
			b = &table::q; return bits ( b ) == 8 && b && moved ( b ) == &derived::q && ( d = b ) != nullptr ? 0 : 3;
		}
	)", "a null pointer to a data member is 0 in a class with virtual functions on Windows and -1 everywhere else", report );

}

void tests::friend_templates_are_told_apart_by_their_spelling ( check& report ) {

	language_runs ( R"(
		template < unsigned n, class... t > struct at; template < class a, class... t > struct at < 0, a, t... > { using type = a; }; template < unsigned n, class a, class... t > struct at < n, a, t... > : at < n - 1, t... > { };
		template < class... t > class row; template < unsigned n, class... t > constexpr typename at < n, t... >::type& get ( row < t... >& r ) noexcept; template < unsigned n, class... t > constexpr const typename at < n, t... >::type& get ( const row < t... >& r ) noexcept;
		template < class... t > class row { int kept = 4; template < unsigned n, class... u > friend constexpr typename at < n, u... >::type& get ( row < u... >& r ) noexcept; template < unsigned n, class... u > friend constexpr const typename at < n, u... >::type& get ( const row < u... >& r ) noexcept; };
		template < unsigned n, class... t > constexpr typename at < n, t... >::type& get ( row < t... >& r ) noexcept { return r.kept; } template < unsigned n, class... t > constexpr const typename at < n, t... >::type& get ( const row < t... >& r ) noexcept { return r.kept; }
		int failed ( ) { row < int > a; const row < char, int > b; get < 0 > ( a ) = 6; return get < 0 > ( a ) == 6 && get < 1 > ( b ) == 4 ? 0 : 1; }
	)", "[temp.over.link] two templates that differ only in a type worked out later", report );

}

void tests::unmade_results_need_no_definition ( check& report ) {

	language_runs ( R"(
		template < class... t > struct names; template < int n, class t > auto collect ( t ( && ) [ 1 ] ) -> names < t, char [ n ] >; template < class t > t&& given ( ); struct later;
		later promised ( ); template < class a, class b > constexpr bool same = __is_same ( a, b );
		static_assert ( same < decltype ( collect < 2, int > ( { given < int > ( ) } ) ), names < int, char [ 2 ] > > && same < decltype ( promised ( ) ), later > );
		struct later { int v; }; later promised ( ) { return { 3 }; } int failed ( ) { return promised ( ).v == 3 ? 0 : 1; }
	)", "[dcl.type.decltype] calls that decltype asks about may give a class not yet defined", report );
	conform_refused ( "struct later;\nlater promised ( );\nvoid f ( ) { promised ( ); }\n", "the type later is declared but not defined", 3, 23, report );

}

void tests::library_built_ins_are_found_everywhere ( check& report ) {

	language_runs ( R"(
		struct fixed { const int a; }; struct view { const char* p; unsigned long long n; }; int calls = 0; bool counted ( ) { calls++; return true; }
		template < class t, unsigned long long n > constexpr t pick ( const t ( &x ) [ n ], t k ) { return x [ n - 1 ] + k; }
		int failed ( ) {
			fixed one { 3 }; __assume ( one.a == 3 ); __builtin_assume ( counted ( ) ); int values [ ] = { 1, 2 };
			view from { "ab", 2 }; unsigned char bytes [ 16 ]; for ( int i = 0; i < 16; i++ ) bytes [ i ] = reinterpret_cast < unsigned char* > ( &from ) [ i ];
			view back = __builtin_bit_cast ( view, bytes );
			return ::__builtin_launder ( &one )->a == 3 && calls == 0 && back.n == 2 && back.p == from.p && pick ( values, 4 ) == 6 ? 0 : 1;
		}
	)", "[ptr.launder] built-in functions may be named after ::, assumptions run nothing, and arrays of bytes turn into objects", report );
	conform_refused ( "int f ( void* p ) { __builtin_launder ( p ); return 0; }\n", "__builtin_launder needs a pointer to an object", 1, 21, report );

}

void tests::class_templates_are_deduced_whatever_came_before ( check& report ) {

	int32_t good = 0;

	for ( int32_t before = 0; before < 40; before++ ) {

		stock::writer letters;
		code::translation* unit = stock::create < code::translation > ( );
		code::unit_settings settings;
		code::problems problems;

		for ( int32_t i = 0; i < before; i++ )
			letters.add ( "template < class t > struct other" ).number ( i ).add ( " { t a; };\n" );

		letters.add ( "template < class t > struct v { template < class i > v ( i ) { } v ( t, int ) { } };\nint size = sizeof ( v < int > );\nvoid f ( ) { v made ( 4, 5 ); }\n" );
		good += code::translate_text ( "before.cpp", letters.get ( ), letters.size ( ), settings, *unit, problems ) ? 1 : 0;
		stock::destroy ( unit );

	}

	report.same ( good, 40, "the constructors of a class template are found with any number of templates before it" );

}

void tests::static_data_of_imported_classes_is_imported ( check& report ) {

	const char* letters = "template < class t > struct __declspec ( dllimport ) kind { static int id; };\ntemplate < > struct __declspec ( dllimport ) kind < char > { static int id; };\nstruct plain { static int id; };\nint main ( ) { return kind < char >::id + plain::id; }\n";
	code::translation* unit = stock::create < code::translation > ( );
	code::unit_settings settings;
	code::problems problems;
	bool read = code::translate_text ( "kinds.cpp", letters, stock::length ( letters ), settings, *unit, problems );
	int32_t imported = 0;
	int32_t plain = 0;

	for ( const code::ir_symbol& one : unit->module.symbols ) {

		imported += one.name == "__imp_?id@?$kind@D@@2HA" ? 1 : 0;
		plain += one.name == "?id@plain@@2HA" ? 1 : 0;

	}

	report.expect ( read && problems.errors == 0, "the unit is read" );
	report.expect ( imported == 1 && plain == 1, "static data of a dllimport class is reached through the import table, other static data by its own name" );
	stock::destroy ( unit );

}

void tests::library_form_tests ( suite& into ) {

	into.add ( "several_packs_follow_each_other", several_packs_follow_each_other );
	into.add ( "fixed_conditions_drop_the_other_branch", fixed_conditions_drop_the_other_branch );
	into.add ( "constructors_hold_constraints", constructors_hold_constraints );
	into.add ( "unions_start_only_an_initialized_member", unions_start_only_an_initialized_member );
	into.add ( "decltype_starts_a_name", decltype_starts_a_name );
	into.add ( "templates_are_arguments", templates_are_arguments );
	into.add ( "null_pointers_are_arguments", null_pointers_are_arguments );
	into.add ( "null_member_pointers_match_msvc", null_member_pointers_match_msvc );
	into.add ( "friend_templates_are_told_apart_by_their_spelling", friend_templates_are_told_apart_by_their_spelling );
	into.add ( "unmade_results_need_no_definition", unmade_results_need_no_definition );
	into.add ( "library_built_ins_are_found_everywhere", library_built_ins_are_found_everywhere );
	into.add ( "class_templates_are_deduced_whatever_came_before", class_templates_are_deduced_whatever_came_before );
	into.add ( "static_data_of_imported_classes_is_imported", static_data_of_imported_classes_is_imported );

}