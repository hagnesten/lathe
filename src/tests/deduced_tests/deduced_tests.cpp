#include "tests/deduced_tests/deduced_tests.h"
#include "tests/compile_link_tests/compile_link_tests.h"
#include "tests/conformance_tests/conformance_tests.h"

void tests::decltype_keeps_the_type_and_the_value_category ( check& report ) {

	language_runs ( R"(
		template < class a, class b > constexpr bool same = false;
		template < class a > constexpr bool same < a, a > = true;
		#define IS( e, ... ) static_assert ( same < decltype ( e ), __VA_ARGS__ > )
		struct s { int a; int& r; const int c = 3; static int st; mutable int m; };
		s& ref ( ); s val ( ); s&& mov ( ); const s& cref ( ); int fn ( int ) noexcept;
		template < class t > t&& any ( ) noexcept;
		enum color { red };
		int arr [ 3 ]; s* ptr; int x; int& y = x; int&& z = static_cast < int&& > ( x ); const int k = 5; constexpr int w = 6;
		IS ( x, int ); IS ( ( x ), int& ); IS ( y, int& ); IS ( z, int&& ); IS ( ( z ), int& ); IS ( k, const int ); IS ( ( k ), const int& ); IS ( w, const int );
		IS ( x + 1, int ); IS ( +x, int ); IS ( ++x, int& ); IS ( x++, int ); IS ( x = 1, int& ); IS ( ( x, val ( ) ), s ); IS ( !x, bool ); IS ( x == 1, bool );
		IS ( ref ( ), s& ); IS ( val ( ), s ); IS ( mov ( ), s&& ); IS ( cref ( ), const s& );
		IS ( ref ( ).a, int ); IS ( ( ref ( ).a ), int& ); IS ( ( mov ( ).a ), int&& ); IS ( ( cref ( ).a ), const int& ); IS ( ( cref ( ).m ), int& ); IS ( ref ( ).r, int& ); IS ( ref ( ).c, const int );
		IS ( ptr->a, int ); IS ( ( ptr->a ), int& ); IS ( *ptr, s& ); IS ( &x, int* ); IS ( arr, int [ 3 ] ); IS ( ( arr ), int ( & ) [ 3 ] ); IS ( arr [ 0 ], int& );
		IS ( fn, int ( int ) noexcept ); IS ( ( fn ), int ( & ) ( int ) noexcept ); IS ( &fn, int ( * ) ( int ) noexcept ); IS ( fn ( 1 ), int );
		IS ( s::a, int ); IS ( s::st, int ); IS ( sizeof ( s::a ), __SIZE_TYPE__ ); IS ( red, color ); IS ( "ab", const char ( & ) [ 3 ] );
		IS ( static_cast < int&& > ( x ), int&& ); IS ( static_cast < int& > ( x ), int& ); IS ( ( int& ) x, int& ); IS ( any < int& > ( ), int& ); IS ( ( any < s > ( ).a ), int&& );
		IS ( true ? x : x, int& ); IS ( true ? x : 1, int ); IS ( true ? k : k, const int& );
		int failed ( ) {
			int l = 1;
			auto copied = [ l ] { return same < decltype ( l ), int > && same < decltype ( ( l ) ), const int& >; };
			return copied ( ) ? 0 : 1;
		}
	)", "[dcl.type.decltype] a name gives its declared type, any other expression its type with & or && for its value category", report );

}

void tests::decltype_auto_returns_what_it_names ( check& report ) {

	language_runs ( R"(
		template < class a, class b > constexpr bool same = false;
		template < class a > constexpr bool same < a, a > = true;
		int x = 1;
		int& y = x;
		decltype ( auto ) by_reference ( ) { return ( x ); }
		decltype ( auto ) by_value ( ) { return x; }
		auto trailing ( ) -> decltype ( auto ) { return y; }
		template < class t > decltype ( auto ) pass ( t&& given ) { return static_cast < t&& > ( given ); }
		template < int part > decltype ( auto ) chosen ( ) { if constexpr ( part == 0 ) return ( x ); else return 2.5; }
		template < class t > auto size_of ( const t& given ) -> decltype ( given.size ( ) ) { return given.size ( ); }
		struct sized { short size ( ) const { return 4; } };
		static_assert ( same < decltype ( by_reference ( ) ), int& > && same < decltype ( by_value ( ) ), int > && same < decltype ( trailing ( ) ), int& > );
		static_assert ( same < decltype ( pass ( x ) ), int& > && same < decltype ( pass ( 3 ) ), int&& > && same < decltype ( size_of ( sized ( ) ) ), short > );
		static_assert ( same < decltype ( chosen < 0 > ( ) ), int& > && same < decltype ( chosen < 1 > ( ) ), double > );
		int failed ( ) {
			by_reference ( ) = 9;
			if ( x != 9 || chosen < 1 > ( ) != 2.5 ) return 1;
			int l = 1;
			decltype ( auto ) alias = ( l );
			decltype ( auto ) copy = l;
			alias = 4;
			copy = 5;
			return l == 4 && size_of ( sized ( ) ) == 4 ? 0 : 2;
		}
	)", "[dcl.type.auto.deduct] decltype ( auto ) keeps references, and a branch if constexpr leaves out does not set the result", report );

}

void tests::auto_takes_patterns_and_functions ( check& report ) {

	language_runs ( R"(
		template < class a, class b > constexpr bool same = false;
		template < class a > constexpr bool same < a, a > = true;
		int twice ( int a ) { return a * 2; }
		int over ( int a ) { return a; }
		int over ( double ) { return -1; }
		using shape = int ( int );
		shape& give ( ) { return twice; }
		int ( &shared ) ( int ) = twice;
		auto held = twice;
		int g = 3;
		auto* gp = &g;
		const auto* gq = &g;
		static_assert ( same < decltype ( held ), int ( * ) ( int ) > && same < decltype ( gp ), int* > && same < decltype ( gq ), const int* > );
		template < class t > auto* where ( t& given ) { return &given; }
		template < class f > int call ( f& given, int v ) { return given ( v ); }
		template < class f > int forward ( f&& given, int v ) { return given ( v ); }
		int failed ( ) {
			int i = 1;
			const int k = 2;
			int list [ 3 ] = { 1, 2, 3 };
			auto* p = &i;
			auto* r = &k;
			auto** deep = &p;
			auto& whole = list;
			auto&& named = i;
			auto&& kept = 5;
			auto decayed = list;
			auto* const fixed = list;
			static_assert ( same < decltype ( p ), int* > && same < decltype ( r ), const int* > && same < decltype ( deep ), int** > && same < decltype ( whole ), int ( & ) [ 3 ] > );
			static_assert ( same < decltype ( named ), int& > && same < decltype ( kept ), int&& > && same < decltype ( decayed ), int* > && same < decltype ( fixed ), int* const > );
			shape& a = twice;
			shape& b = over;
			shape* pointer = twice;
			shape& c = *pointer;
			auto& d = twice;
			if ( a ( 1 ) != 2 || b ( 2 ) != 2 || c ( 3 ) != 6 || &c != pointer || d ( 5 ) != 10 || shared ( 8 ) != 16 || give ( ) ( 10 ) != 20 ) return 1;
			if ( call ( twice, 4 ) != 8 || forward ( twice, 5 ) != 10 || forward ( c, 6 ) != 12 || held ( 7 ) != 14 ) return 2;
			for ( auto&& one : list ) one++;
			*where ( i ) = 8;
			return list [ 2 ] == 4 && **deep == 8 && kept == 5 && *gq == 3 ? 0 : 3;
		}
	)", "[dcl.type.auto.deduct] auto inside pointers and references, and references to functions", report );
	conform_refused ( "int f ( int a );\nint f ( double a );\nvoid g ( ) {\n\tauto one = f;\n}\n", "auto cannot tell which of these functions is meant", 4, 7, report );
	conform_refused ( "void g ( ) {\n\tauto* one = 5;\n}\n", "this value does not fit the type written with auto", 2, 8, report );

}

void tests::deduction_converts_pointers_and_bases ( check& report ) {

	language_runs ( R"(
		template < class t, int n = 1 > struct root { t v; };
		struct middle : root < int, 3 > { };
		struct leaf : middle { int own; };
		template < class t > struct wrap : root < t, 9 > { };
		template < class t > int size ( const t* ) { return sizeof ( t ); }
		template < class t > int deep ( const t* const* ) { return sizeof ( t ); }
		template < class t, int n > int from ( const root < t, n >& r ) { return sizeof ( t ) * 100 + n * 10 + static_cast < int > ( r.v ); }
		template < class t, int n > int pointed ( root < t, n >* ) { return sizeof ( t ) * 100 + n; }
		template < class t, int n > int copied ( root < t, n > r ) { return static_cast < int > ( r.v ) + n; }
		int failed ( ) {
			int i = 0;
			int* p = &i;
			double** reals = nullptr;
			leaf l { };
			wrap < short > w;
			l.v = 5;
			w.v = 7;
			if ( size ( p ) != 4 || deep ( reals ) != 8 || deep ( &p ) != 4 ) return 1;
			if ( from ( l ) != 435 || pointed ( &l ) != 403 || copied ( l ) != 8 ) return 2;
			return from ( w ) == 297 && pointed ( &w ) == 209 && copied ( w ) == 16 ? 0 : 3;
		}
	)", "[temp.deduct.call] a parameter may be more const than its argument, or a base of the argument's class", report );

}

void tests::packs_deduce_inside_patterns ( check& report ) {

	language_runs ( R"(
		template < class... t > struct list { };
		template < class a, class b > struct two { a first; b second; };
		template < int... v > struct numbers { };
		template < int v > struct one { };
		template < class t, t... v > struct values { };
		template < int... v > using plain = values < int, v... >;
		template < class t > struct sum { static constexpr int value = 0; };
		template < class... a, class... b > struct sum < list < two < a, b >... > > { static constexpr int value = ( sizeof ( a ) + ... + 0 ) * 10 + ( sizeof ( b ) + ... + 0 ); };
		template < class... a > struct sum < list < a*... > > { static constexpr int value = 1000 + ( sizeof ( a ) + ... + 0 ); };
		template < int... v > struct sum < list < one < v >... > > { static constexpr int value = 5000 + ( v + ... + 0 ); };
		template < int first, int... rest > struct sum < numbers < first, rest... > > { static constexpr int value = first * 100 + ( rest + ... + 0 ); };
		static_assert ( sum < list < two < int, char >, two < short, double > > >::value == 69 && sum < list < int*, char* > >::value == 1005 );
		static_assert ( sum < list < one < 3 >, one < 4 > > >::value == 5007 && sum < numbers < 7, 1, 2 > >::value == 703 && sum < numbers < 7 > >::value == 700 && sum < int >::value == 0 );
		template < class... a, class... b > constexpr int pairs ( two < a, b >... given ) { return ( ( given.first * given.second ) + ... + 0 ) + 100 * int ( sizeof... ( a ) ); }
		template < int... v > constexpr int ones ( one < v >... ) { return ( v + ... + 0 ); }
		template < int... v, class... t > constexpr int zip ( numbers < v... >, two < t, char >... given ) { return ( ( v * given.first ) + ... ); }
		template < class t, t... v > constexpr t total ( values < t, v... > ) { return ( v + ... ); }
		template < int... v > constexpr int count ( plain < v... > ) { return sizeof... ( v ); }
		template < class r, class... a > constexpr int bytes ( r ( * ) ( a*... ) ) { return ( sizeof ( a ) + ... + 0 ); }
		int taken ( int*, short* );
		static_assert ( pairs ( two < int, char > { 3, 4 }, two < long, short > { 5, 6 } ) == 242 && pairs ( ) == 0 );
		static_assert ( ones ( one < 4 > { }, one < 5 > { } ) == 9 && zip ( numbers < 2, 3 > { }, two < int, char > { 10, 0 }, two < short, char > { 100, 0 } ) == 320 );
		static_assert ( total ( values < long, 4, 5, 6 > { } ) == 15 && count ( plain < 7, 8, 9 > { } ) == 3 && bytes ( taken ) == 6 );
		int failed ( ) { return 0; }
	)", "[temp.deduct.type] a pack is deduced from every element of a pattern that ends in ..., several packs and values too", report );

}
void tests::template_parameters_that_are_templates_deduce ( check& report ) {

	language_runs ( R"(
		template < class... t > struct list { };
		template < class t > struct box { t value; };
		template < class t > struct first { static constexpr int size = 0; };
		template < template < class... > class holder, class head, class... rest > struct first < holder < head, rest... > > { static constexpr int size = sizeof ( head ) + 100 * sizeof... ( rest ); };
		static_assert ( first < list < double, int, int > >::size == 208 && first < box < short > >::size == 2 && first < int >::size == 0 );
		template < template < class > class holder, class t > constexpr holder < t* > rewrap ( holder < t > given, t* to ) { return { to }; }
		template < class a, class b > constexpr bool same_template = false;
		template < template < class... > class holder, class... a, class... b > constexpr bool same_template < holder < a... >, holder < b... > > = true;
		static_assert ( same_template < list < int >, list < char, char > > && !same_template < list < int >, box < int > > );
		int failed ( ) { int x = 5; return *rewrap ( box < int > { 1 }, &x ).value == 5 ? 0 : 1; }
	)", "[temp.deduct.type] a template template parameter is deduced from an instance", report );

}
void tests::bindings_name_tuple_elements ( check& report ) {

	language_runs ( R"(
		namespace std { template < class t > struct tuple_size; template < unsigned long long i, class t > struct tuple_element; }
		namespace n {
			struct couple { int a = 1; long b = 2; };
			template < unsigned long long i > auto& get ( couple& x ) { if constexpr ( i == 0 ) return x.a; else return x.b; }
			template < unsigned long long i > const auto& get ( const couple& x ) { if constexpr ( i == 0 ) return x.a; else return x.b; }
			template < unsigned long long i > auto&& get ( couple&& x ) { if constexpr ( i == 0 ) return static_cast < int&& > ( x.a ); else return static_cast < long&& > ( x.b ); }
			struct own { template < unsigned long long i > int get ( ) const { return i * 10 + 7; } };
		}
		template < > struct std::tuple_size < n::couple > { static constexpr unsigned long long value = 2; };
		template < > struct std::tuple_size < const n::couple > { static constexpr unsigned long long value = 2; };
		template < > struct std::tuple_element < 0, n::couple > { using type = int; };
		template < > struct std::tuple_element < 1, n::couple > { using type = long; };
		template < unsigned long long i > struct std::tuple_element < i, const n::couple > { using type = const typename tuple_element < i, n::couple >::type; };
		template < > struct std::tuple_size < n::own > { static constexpr unsigned long long value = 3; };
		template < unsigned long long i > struct std::tuple_element < i, n::own > { using type = int; };
		template < class a, class b > constexpr bool same = false;
		template < class a > constexpr bool same < a, a > = true;
		int failed ( ) {
			n::couple x;
			auto [ a, b ] = x;
			a = 5;
			b = 6;
			if ( x.a != 1 || x.b != 2 || a + b != 11 ) return 1;
			auto& [ c, e ] = x;
			c = 7;
			e = 8;
			const auto& [ f, g ] = x;
			static_assert ( same < decltype ( a ), int > && same < decltype ( e ), long > && same < decltype ( f ), const int > );
			if ( x.a != 7 || x.b != 8 || f != 7 || g != 8 ) return 2;
			auto [ first, second, third ] = n::own { };
			return first == 7 && second == 17 && third == 27 ? 0 : 3;
		}
	)", "[dcl.struct.bind] a class with std::tuple_size is taken apart by get, a member or one found by its arguments", report );

}

void tests::bindings_copy_or_refer_to_the_whole ( check& report ) {

	language_runs ( R"(
		int alive = 0;
		int copies = 0;
		struct counted {
			int v;
			counted ( int a ) : v ( a ) { alive++; }
			counted ( const counted& o ) : v ( o.v ) { alive++; copies++; }
			~counted ( ) { alive--; }
		};
		struct two { counted a; counted b; };
		struct base { int x, y; };
		struct kid : base { };
		struct bits { int a : 3; int b : 5; };
		two make ( ) { return { 1, 2 }; }
		int failed ( ) {
			{
				auto [ p, q ] = make ( );
				const auto& [ r, s ] = make ( );
				auto&& [ t, u ] = make ( );
				if ( alive != 6 || copies != 0 || p.v + q.v + r.v + s.v + t.v + u.v != 9 ) return 1;
				auto [ m, n ] = static_cast < two&& > ( t.v == 1 ? *reinterpret_cast < two* > ( &p ) : make ( ) );
			}
			if ( alive != 0 ) return 2;
			{
				two whole { 3, 4 };
				auto [ p, q ] = whole;
				p.v = 9;
				if ( whole.a.v != 3 || p.v != 9 || q.v != 4 ) return 3;
			}
			if ( alive != 0 ) return 4;
			kid k;
			k.x = 1;
			k.y = 2;
			auto& [ kx, ky ] = k;
			ky = 5;
			bits w { 1, 2 };
			auto& [ ba, bb ] = w;
			bb = 9;
			ba = -1;
			if ( k.y != 5 || w.a != -1 || w.b != 9 ) return 5;
			int list [ 2 ] = { 1, 2 };
			auto [ r, s ] = list;
			r = 9;
			auto [ l1, l2 ] ( k );
			auto [ m1, m2 ] { k };
			return list [ 0 ] == 1 && r + s == 11 && l1 + l2 == 6 && m1 + m2 == 6 && [ & ] { return kx + ky; } ( ) == 6 ? 0 : 6;
		}
	)", "[dcl.struct.bind] bindings share one hidden object, a copy or a reference, that lives as long as they do", report );

}

void tests::dependent_names_reach_member_templates ( check& report ) {

	language_runs ( R"(
		template < bool b > struct choose { template < class t > using type = unsigned; }; template < > struct choose < false > { template < class t > using type = t*; };
		template < class t > using picked = choose < sizeof ( t ) == 1 >::template type < t >;
		template < class t > int width ( t, typename choose < sizeof ( t ) == 1 >::template type < t > v ) { return sizeof ( v ); }
		template < class t > int same ( t, picked < t > v ) { return sizeof ( v ); }
		template < class... > using nothing = void; struct yes { template < class t > struct rebind { t v; }; };
		template < class t, class u, class = void > struct rebinds { static constexpr int is = 0; };
		template < class t, class u > struct rebinds < t, u, nothing < typename t::template rebind < u >>> { static constexpr int is = 1; };
		template < class t, class u > struct range { using size = choose < sizeof ( t ) == 1 >::template type < t >; range ( t, u ) { } }; template < class t, class u > range ( t, u ) -> range < t, u >;
		template < class t, class u = t > struct pair; template < class first, class second > struct pair { first a; second b; }; template < class x, class y > struct pair;
		int two ( int ) { return 1; } template < class t > int two ( t ) { return 2; } template < class t > typename t::none two ( t, int );
		int failed ( ) {
			int k = 3; range r ( &k, 2 ); pair < int > p { 4, 5 };
			static_assert ( rebinds < yes, int >::is == 1 && rebinds < int, int >::is == 0 && sizeof ( decltype ( r )::size ) == 8 );
			return width ( 'a', 1u ) == 4 && width ( 1, &k ) == 8 && same ( 'a', 1u ) == 4 && same ( 1, &k ) == 8 && p.a + p.b == 9 && two ( 'a' ) == 2 ? 0 : 1;
		}
	)", "[temp.names] a dependent class is followed through ::template, also where >> or >>> ends the list", report );

}

void tests::bindings_refuse_the_wrong_count ( check& report ) {

	conform_refused ( "struct s { int a, b; };\nvoid f ( s& x ) {\n\tauto [ one ] = x;\n}\n", "the number of names does not match the class's fields", 3, 2, report );
	conform_refused ( "void f ( ) {\n\tint a [ 2 ] = { };\n\tauto [ x, y, z ] = a;\n}\n", "the number of names does not match the array", 3, 2, report );
	conform_refused ( "void f ( int x ) {\n\tauto [ a ] = x;\n}\n", "structured bindings need an array or a class", 2, 2, report );

}

void tests::noexcept_of_a_function_type_is_deduced ( check& report ) {

	const char* shared =
		"template < class R, bool N > constexpr bool quiet ( R ( * ) ( ) noexcept ( N ) ) { return N; }\n"
		"struct s { int a ( int ) noexcept; int b ( int ) const; };\n"
		"template < class T > struct shape;\n"
		"template < class R, class C, class... A, bool N > struct shape < R ( C::* ) ( A... ) noexcept ( N ) > { static const int v = 1 + N; };\n"
		"template < class R, class C, class... A, bool N > struct shape < R ( C::* ) ( A... ) const noexcept ( N ) > { static const int v = 3 + N; };\n"
		"template < class R, class... A, bool N > struct shape < R ( A... ) noexcept ( N ) > { static const int v = 5 + N; };\n"
		"void f ( ) noexcept;\nvoid g ( );\n"
		"static_assert ( quiet ( f ) && !quiet ( g ) );\n"
		"static_assert ( shape < decltype ( &s::a ) >::v == 2 && shape < decltype ( &s::b ) >::v == 3 );\n"
		"static_assert ( shape < void ( ) noexcept >::v == 6 && shape < int ( int, int ) >::v == 5 );\n"
		"template < class T, bool N > void out ( void ( * ) ( T ) noexcept ( N ), T ( * ) ( ) noexcept ) { }\n"
		"void h ( int ) noexcept { }\nint i ( ) noexcept { return 1; }\nvoid* use ( ) { out ( h, i ); return reinterpret_cast < void* > ( &out < int, true > ); }\n";
	const char* const names [ 2 ] = { "??$out@H$00@@YAXP6AXH@_EP6AHX_E@Z", "_Z3outIiLb1EEvPDOT0_EFvT_EPDoFS0_vE" };

	for ( int32_t i = 0; i < 2; i++ ) {

		code::coff_object made;
		bool named = false;

		if ( !link_compile ( shared, "asks.cpp", made, report, i == 0 ? os::system_kind::WINDOWS : os::system_kind::LINUX ) )
			continue;

		for ( const code::coff_symbol& one : made.symbols )
			named = named || one.name == names [ i ];

		report.expect ( named, "[temp.deduct.type] a bool parameter takes whether the function throws, and the name says so as clang's does" );

	}

}

void tests::deduced_tests ( suite& into ) {

	into.add ( "decltype_keeps_the_type_and_the_value_category", decltype_keeps_the_type_and_the_value_category );
	into.add ( "decltype_auto_returns_what_it_names", decltype_auto_returns_what_it_names );
	into.add ( "auto_takes_patterns_and_functions", auto_takes_patterns_and_functions );
	into.add ( "deduction_converts_pointers_and_bases", deduction_converts_pointers_and_bases );
	into.add ( "packs_deduce_inside_patterns", packs_deduce_inside_patterns );
	into.add ( "template_parameters_that_are_templates_deduce", template_parameters_that_are_templates_deduce );
	into.add ( "bindings_name_tuple_elements", bindings_name_tuple_elements );
	into.add ( "bindings_copy_or_refer_to_the_whole", bindings_copy_or_refer_to_the_whole );
	into.add ( "dependent_names_reach_member_templates", dependent_names_reach_member_templates );
	into.add ( "bindings_refuse_the_wrong_count", bindings_refuse_the_wrong_count );
	into.add ( "noexcept_of_a_function_type_is_deduced", noexcept_of_a_function_type_is_deduced );

}