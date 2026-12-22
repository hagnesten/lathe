#include "tests/member_tests/member_tests.h"
#include "tests/conformance_tests/conformance_tests.h"

void tests::bitfields_hold_their_bits ( check& report ) {

	language_runs ( R"(
		enum class tone : unsigned char { low, mid, high };
		struct packed { unsigned a : 3; unsigned b : 5; int c : 4; unsigned long long d : 40; bool e : 1; tone f : 2; short g : 9; };
		packed kept { 1, 2, -4, 0xABCDEF0123ull, true, tone::high, -200 };
		constexpr packed fixed { .b = 31, .d = 7, .g = 255 };
		static_assert ( fixed.a == 0 && fixed.b == 31 && fixed.d == 7 && fixed.g == 255 );
		struct started { int low : 4 = -3; unsigned high : 4 { 9 }; };
		int failed ( ) {
			packed x { 5, 17, -3, 0x123456789ull, true, tone::mid, 255 };
			if ( ++x.a != 6 || x.a++ != 6 || x.a != 7 || ++x.a != 0 ) return 1;
			if ( ( x.b |= 2 ) != 19 || x.b != 19 || x.e != true ) return 2;
			x.c -= 6;
			if ( x.c != 7 || x.d != 0x123456789ull ) return 3;
			x.d = ~0ull;
			if ( x.d != 0xFFFFFFFFFFull || x.c != 7 || x.f != tone::mid ) return 4;
			x.g++;
			if ( x.g != -256 || ( x.a = 13 ) != 5 ) return 5;
			if ( kept.a != 1 || kept.b != 2 || kept.c != -4 || kept.d != 0xABCDEF0123ull || !kept.e || kept.f != tone::high || kept.g != -200 ) return 6;
			started made;
			packed copy = x;
			packed* through = &copy;
			through->b = 0;
			if ( made.low != -3 || made.high != 9 || copy.a != 5 || copy.c != 7 || x.b != 19 ) return 7;
			packed blank { };
			return blank.a + blank.b + blank.c + static_cast < int > ( blank.d ) + blank.g == 0 ? 0 : 8;
		}
	)", "[class.bit] reading, writing, stepping and initializing bit-fields of every kind, with the neighbors left alone", report );

}

void tests::bitfields_share_units_by_the_rules_of_the_system ( check& report ) {

	language_runs ( R"(
		struct a1 { int a : 3; char b : 2; int c : 4; };
		struct a2 { int a : 30; int b : 3; };
		struct a3 { int a : 3; unsigned b : 29; char c; };
		struct a4 { char a : 3; int : 0; char b : 2; };
		struct a5 { int : 0; char a; };
		struct a6 { char a : 5; char b : 4; short c : 9; };
		struct a7 { long long a : 1; int b : 1; };
		union a8 { int a : 3; long long b : 40; char c; };
		struct a9 { char a; int : 5; int b : 2; };
		#pragma pack ( push, 1 )
		struct a10 { char a; int b : 5; long long c : 60; };
		#pragma pack ( pop )
		#ifdef _WIN32
		constexpr int sizes [ 11 ] = { 12, 8, 8, 8, 4, 1, 4, 16, 8, 8, 13 };
		constexpr int late = 4;
		#else
		constexpr int sizes [ 11 ] = { 4, 8, 8, 5, 1, 1, 4, 8, 8, 4, 10 };
		constexpr int late = 1;
		#endif
		static_assert ( sizeof ( a1 ) == sizes [ 0 ] && sizeof ( a2 ) == sizes [ 1 ] && sizeof ( a3 ) == sizes [ 2 ] && sizeof ( a4 ) == sizes [ 3 ] && alignof ( a4 ) == sizes [ 4 ] );
		static_assert ( sizeof ( a5 ) == sizes [ 5 ] && sizeof ( a6 ) == sizes [ 6 ] && sizeof ( a7 ) == sizes [ 7 ] && sizeof ( a8 ) == sizes [ 8 ] && sizeof ( a9 ) == sizes [ 9 ] && sizeof ( a10 ) == sizes [ 10 ] );
		int bits ( const void* from, int at ) { return static_cast < const unsigned char* > ( from ) [ at ]; }
		int failed ( ) {
			a9 nine { 1, 3 };
			a4 four { 3, 1 };
			a8 eight;
			eight.b = 0x1234567890ll;
			if ( bits ( &nine, 0 ) != 1 || ( bits ( &nine, late ) & 0x60 ) != 0x60 ) return 1;
			if ( ( bits ( &four, 0 ) & 7 ) != 3 || ( bits ( &four, 4 ) & 3 ) != 1 ) return 2;
			return eight.a == 0 && bits ( &eight, 4 ) == 0x12 ? 0 : 3;
		}
	)", "[class.bit] units shared, closed and aligned the way the system lays them out", report );

}

void tests::bitfields_convert_and_compare_as_values ( check& report ) {

	language_runs ( R"(
		struct pair { unsigned a : 4; unsigned b : 32; unsigned long long c : 33; bool operator== ( const pair& ) const = default; };
		template < class left, class right > constexpr bool same = false;
		template < class type > constexpr bool same < type, type > = true;
		static_assert ( same < decltype ( +pair ( ).a ), int > && same < decltype ( +pair ( ).b ), unsigned > && same < decltype ( +pair ( ).c ), unsigned long long > );
		int take ( const unsigned& given ) { return static_cast < int > ( given ); }
		int failed ( ) {
			pair x { 9, 1, 2 };
			pair y = x;
			if ( x.a - 10 >= 0 || x.b - 10 < 0 ) return 1;
			if ( !( x == y ) ) return 2;
			y.a = 8;
			if ( x == y || take ( x.a ) != 9 ) return 3;
			unsigned other = 77;
			if ( ( other > 5 ? x.a : other ) != 9 || ( x.a > 9 ? x.a : y.a ) != 8 ) return 4;
			auto [ first, second, third ] = x;
			auto& [ low, wide, last ] = x;
			low = 3;
			auto grab = [ first ] ( ) { return first + 1u; };
			return first == 9 && second == 1 && third == 2 && x.a == 3 && x.b == 1 && grab ( ) == 10 ? 0 : 5;
		}
	)", "[conv.prom] bit-fields promote by their width, copy into const references, compare member by member and bind to names", report );

}

void tests::nameless_members_reach_their_fields ( check& report ) {

	language_runs ( R"(
		union mixed { int whole; float real; struct { short low, high; }; };
		struct tagged { int kind; union { int number; double real; struct { char first; char second : 4; }; }; int after = 6; };
		struct vector { union { struct { float x, y, z; }; float each [ 3 ]; }; float sum ( ) const { return x + y + z; } };
		static_assert ( sizeof ( tagged ) == 24 && __builtin_offsetof ( tagged, first ) == 8 && __builtin_offsetof ( vector, z ) == 8 );
		tagged shared { 4, { 9 } };
		constexpr vector ones { 1, 2, 3 };
		static_assert ( ones.y == 2 );
		int failed ( ) {
			mixed one;
			one.whole = 0x00020001;
			if ( one.low != 1 || one.high != 2 ) return 1;
			tagged two { .kind = 1, .real = 2.5, .after = 3 };
			if ( two.real != 2.5 || two.after != 3 ) return 2;
			two.second = 5;
			if ( two.second != 5 || shared.number != 9 || shared.after != 6 ) return 3;
			vector three { .x = 1, .y = 2, .z = 4 };
			if ( three.sum ( ) != 7 || three.each [ 2 ] != 4 ) return 4;
			union { int bits; float value; };
			value = 1.0f;
			return bits == 0x3F800000 ? 0 : 5;
		}
	)", "[class.union.anon] members of nameless unions and structs found, named by designators and laid out in place", report );

}

void tests::constructors_name_bases_and_nameless_members ( check& report ) {

	language_runs ( R"(
		namespace deep { template < class type > struct held { type value; held ( type given ) : value ( given ) { } }; struct plain { int a; int b; }; }
		struct cell : deep::held < int >, deep::plain {
			using parent = deep::held < int >;
			union { int whole; float real; };
			struct { int left; int right = 8; };
			cell ( int given ) : parent ( given ), deep::plain { 1, 2 }, whole ( given * 2 ), left ( 3 ) { }
			cell ( float given ) : deep::held < int > ( 7 ), real ( given ) { }
			cell ( ) : cell ( 5 ) { right = 1; }
		};
		struct choice { union { int number = 4; char letter; }; choice ( ) { } choice ( char given ) : letter ( given ) { } };
		int failed ( ) {
			cell one ( 6 );
			cell two ( 0.5f );
			cell three;
			if ( one.value != 6 || one.a != 1 || one.b != 2 || one.whole != 12 || one.left != 3 || one.right != 8 ) return 1;
			if ( two.value != 7 || two.real != 0.5f || two.right != 8 ) return 2;
			if ( three.value != 5 || three.right != 1 || three.left != 3 ) return 3;
			return choice ( ).number == 4 && choice ( 'q' ).letter == 'q' ? 0 : 4;
		}
	)", "[class.base.init] bases by qualified, template and alias names, and members of nameless unions and structs", report );

}

void tests::base_lists_expand_packs ( check& report ) {

	language_runs ( R"(
		template < int at, class type > struct slot { type value; slot ( type given ) : value ( given ) { } int place ( ) const { return at; } };
		struct one { int a = 1; };
		struct two { int b = 2; };
		template < class... bases > struct joined : bases... { int count = sizeof... ( bases ); };
		template < class... types > struct row : slot < sizeof ( types ), types >... {
			row ( types... given ) : slot < sizeof ( types ), types > ( given )... { }
			int total ( ) const { return ( 0 + ... + static_cast < int > ( slot < sizeof ( types ), types >::value ) ); }
		};
		int failed ( ) {
			joined < one, two > both;
			joined < > none;
			row < int, double, char > three ( 10, 20.5, 'a' );
			if ( both.a != 1 || both.b != 2 || both.count != 2 || none.count != 0 ) return 1;
			return three.total ( ) == 10 + 20 + 97 && three.slot < 8, double >::place ( ) == 8 ? 0 : 2;
		}
	)", "[temp.variadic] packs of bases and of the initializers of those bases", report );

}

void tests::friends_belong_to_the_namespace_around ( check& report ) {

	language_runs ( R"(
		namespace parts {
			template < class type > struct vector {
				type x, y;
				static constexpr int width = 2;
				friend vector operator+ ( vector a, vector b ) { return { a.x + b.x, a.y + b.y }; }
				friend bool operator== ( const vector&, const vector& ) = default;
				template < class other > friend int mixed ( const vector& a, const vector < other >& b ) { return static_cast < int > ( a.x + b.x ) * width; }
			};
			class account {
				int kept = 3;
				friend class auditor;
				friend int peek ( const account& );
				friend constexpr int twice ( const account&, int by ) { return by * 2; }
			};
			class auditor { public: int look ( const account& given ) { return given.kept; } };
			int peek ( const account& given ) { return given.kept + 1; }
			struct number { int held; number ( int given ) : held ( given ) { } friend int unwrap ( number given ) { return given.held; } };
		}
		int unwrap ( long given ) { return -1; }
		int failed ( ) {
			parts::vector < int > a { 1, 2 }, b { 3, 4 };
			if ( !( a + b == parts::vector < int > { 4, 6 } ) || a == b ) return 1;
			if ( mixed ( a, parts::vector < double > { 2.5, 0 } ) != 6 ) return 2;
			parts::account mine;
			if ( parts::auditor ( ).look ( mine ) != 3 || parts::peek ( mine ) != 4 || twice ( mine, 5 ) != 10 ) return 3;
			return unwrap ( 4 ) == -1 && unwrap ( parts::number ( 7 ) ) == 7 ? 0 : 4;
		}
	)", "[class.friend] friends defined in their class, found through their arguments and written with the class's names", report );

}

void tests::later_declarations_keep_default_arguments ( check& report ) {

	language_runs ( R"(
		template < class value, class other = value*, int count = sizeof ( value ) > struct held;
		template < class first, class second, int size > struct held { second kept; static constexpr int total = size; };
		int failed ( ) {
			int one = 5;
			held < int > made { &one };
			return *made.kept == 5 && held < short >::total == 2 && held < char, int, 9 >::total == 9 ? 0 : 1;
		}
	)", "[temp.param] default arguments given by an earlier declaration under other names", report );

}

void tests::bitfields_have_no_address ( check& report ) {

	conform_refused ( "struct s { int a : 3; };\nint* f ( s& v ) {\n\treturn &v.a;\n}\n", "a bit-field has no address", 3, 9, report );
	conform_refused ( "struct s { int a : 3; };\nint& f ( s& v ) {\n\treturn v.a;\n}\n", "bit-field", 3, 9, report );
	conform_refused ( "struct s {\n\tint a : 33;\n};\n", "wider than its type", 2, 6, report );
	conform_refused ( "struct s {\n\tint a : 0;\n};\n", "needs at least one bit", 2, 6, report );
	conform_refused ( "struct s { int a : 3; };\nint f ( ) {\n\treturn __builtin_offsetof ( s, a );\n}\n", "no offset in bytes", 3, 33, report );

}

void tests::explicit_follows_its_condition ( check& report ) {

	language_runs ( R"(
		template < class type > struct box {
			type held;
			explicit ( sizeof ( type ) > 4 ) box ( type given ) : held ( given ) { }
			explicit __thiscall box ( type* given ) : held ( *given ) { }
			__thiscall ~box ( ) { }
		};
		int pick ( box < int > given ) { return given.held; }
		int pick ( ... ) { return -1; }
		int pick_wide ( box < long long > given ) { return static_cast < int > ( given.held ); }
		int pick_wide ( ... ) { return -1; }
		int failed ( ) {
			long long wide = 6;
			return pick ( 5 ) == 5 && pick_wide ( wide ) == -1 && box < long long > ( wide ).held == 6 ? 0 : 1;
		}
	)", "[dcl.fct.spec] explicit ( condition ) on constructors of a class template", report );

}

void tests::value_parameters_drop_candidates ( check& report ) {

	language_runs ( R"(
		namespace outer { struct tag { }; }
		int tagged ( int given, ::outer::tag const& ) { return given; }
		template < class type > constexpr bool whole = false;
		template < > constexpr bool whole < int > = true;
		template < bool on, class type = void > struct when { };
		template < class type > struct when < true, type > { using kind = type; };
		template < bool on, class type = void > using when_t = typename when < on, type >::kind;
		template < class type, when_t < whole < type >, int > = 0 > int pick ( type ) { return 1; }
		template < class type, when_t < !whole < type >, int > = 0 > int pick ( type ) { return 2; }
		template < class type, bool = whole < type >> struct named { static constexpr int kind = 3; };
		template < class type > struct named < type, false > { static constexpr int kind = 4; };
		int failed ( ) {
			if ( pick ( 1 ) != 1 || pick ( 1.0 ) != 2 ) return 1;
			if ( named < int >::kind != 3 || named < char >::kind != 4 ) return 2;
			return tagged ( 5, { } ) == 5 ? 0 : 3;
		}
	)", "[temp.deduct] a value parameter whose type does not substitute drops the candidate", report );

}

void tests::references_bind_in_calls_and_returns ( check& report ) {

	language_runs ( R"(
		int gone = 0;
		struct first { int one = 1; };
		struct middle { int two = 2; };
		struct last : first, middle { int narrow : 4 = 5; ~last ( ) { gone++; } };
		last kept;
		middle& inner ( last& given ) { return given; }
		const middle& held ( const last& given ) { return given; }
		int read ( const int& given ) { return given; }
		int seen ( const last& given ) { return given.two + gone; }
		int failed ( ) {
			if ( &inner ( kept ) != static_cast < middle* > ( &kept ) || held ( kept ).two != 2 ) return 1;
			if ( read ( kept.narrow ) != 5 ) return 2;
			int during = seen ( last ( ) );
			if ( during != 2 || gone != 1 ) return 3;
			const last& longer = last ( );
			return longer.two == 2 && gone == 1 ? 0 : 4;
		}
	)", "[dcl.init.ref] returned bases, bit-fields read through const references and the life of argument temporaries", report );

}

void tests::member_tests ( suite& into ) {

	into.add ( "bitfields_hold_their_bits", bitfields_hold_their_bits );
	into.add ( "bitfields_share_units_by_the_rules_of_the_system", bitfields_share_units_by_the_rules_of_the_system );
	into.add ( "bitfields_convert_and_compare_as_values", bitfields_convert_and_compare_as_values );
	into.add ( "nameless_members_reach_their_fields", nameless_members_reach_their_fields );
	into.add ( "constructors_name_bases_and_nameless_members", constructors_name_bases_and_nameless_members );
	into.add ( "base_lists_expand_packs", base_lists_expand_packs );
	into.add ( "references_bind_in_calls_and_returns", references_bind_in_calls_and_returns );
	into.add ( "bitfields_have_no_address", bitfields_have_no_address );
	into.add ( "explicit_follows_its_condition", explicit_follows_its_condition );
	into.add ( "value_parameters_drop_candidates", value_parameters_drop_candidates );
	into.add ( "friends_belong_to_the_namespace_around", friends_belong_to_the_namespace_around );
	into.add ( "later_declarations_keep_default_arguments", later_declarations_keep_default_arguments );

}