#include "tests/guide_tests/guide_tests.h"
#include "tests/conformance_tests/conformance_tests.h"

void tests::constructor_templates_deduce_and_forward ( check& report ) {

	language_runs ( R"(
		template < class type > type&& forward ( type& given ) { return static_cast < type&& > ( given ); }
		struct counted {
			int copies = 0, moves = 0;
			counted ( ) { }
			counted ( const counted& given ) : copies ( given.copies + 1 ), moves ( given.moves ) { }
			counted ( counted&& given ) : copies ( given.copies ), moves ( given.moves + 1 ) { }
		};
		template < class first, class second > struct pair {
			first a;
			second b;
			template < class one, class two > pair ( one&& x, two&& y ) : a ( forward < one > ( x ) ), b ( forward < two > ( y ) ) { }
			template < class one, class two > pair ( const pair < one, two >& given );
		};
		template < class first, class second > template < class one, class two > pair < first, second >::pair ( const pair < one, two >& given ) : a ( static_cast < first > ( given.a ) ), b ( static_cast < second > ( given.b ) ) { }
		struct any { int size; template < class type > any ( const type& ) : size ( sizeof ( type ) ) { } };
		int measure ( any given ) { return given.size; }
		int failed ( ) {
			counted kept;
			pair < counted, int > held ( kept, 7 );
			if ( held.a.copies != 1 || held.a.moves != 0 || held.b != 7 ) return 1;
			pair < counted, int > moved ( counted ( ), 7 );
			if ( moved.a.copies != 0 || moved.a.moves != 1 ) return 2;
			pair < int, char > small ( 3, 'x' );
			pair < double, int > wide ( small );
			if ( wide.a != 3.0 || wide.b != 'x' ) return 3;
			return measure ( 2.5 ) == 8 && measure ( 'x' ) == 1 ? 0 : 4;
		}
	)", "[class.ctor] constructor templates in the class and after it, and as conversions of arguments", report );

}

void tests::conversion_templates_follow_the_target ( check& report ) {

	language_runs ( R"(
		struct zero { template < class type > operator type* ( ) const { return nullptr; } template < class type > explicit operator type ( ) const { return type ( 9 ); } };
		int read ( const int* given ) { return given ? 1 : 2; }
		int failed ( ) {
			zero none;
			const char* text = none;
			if ( text != nullptr || read ( none ) != 2 ) return 1;
			return static_cast < int > ( none ) == 9 ? 0 : 2;
		}
	)", "[temp.deduct.conv] conversion function templates", report );

}

void tests::class_arguments_come_from_constructors ( check& report ) {

	language_runs ( R"(
		alignas ( 16 ) char heap [ 64 ];
		void* operator new ( decltype ( sizeof ( 0 ) ) ) { return heap; }
		void operator delete ( void* ) noexcept { }
		int calls = 0;
		template < class work > struct later { work run; explicit later ( work given ) : run ( given ) { } ~later ( ) { run ( ); } };
		template < class type, int size > struct view {
			using value_type = type;
			const value_type* first;
			static constexpr int count = size;
			view ( const value_type ( &given ) [ size ] ) : first ( given ) { }
		};
		template < class type = short > struct box { type held; box ( ) : held ( 1 ) { } template < class other > box ( type a, other b ) : held ( static_cast < type > ( a + b ) ) { } };
		int failed ( ) {
			{ later guard ( [ ] { calls++; } ); }
			if ( calls != 1 ) return 1;
			const int values [ 3 ] = { 5, 6, 7 };
			view seen ( values );
			if ( seen.count != 3 || seen.first [ 2 ] != 7 ) return 2;
			static box shared ( 4.5, 1 );
			box plain;
			const box copied = box ( 2, 1.0 );
			auto made = new box { 3, 4 };
			int held = made->held;
			delete made;
			if ( sizeof ( plain ) != 2 || copied.held != 3 || held != 7 ) return 3;
			box again { copied };
			return again.held == 3 && shared.held == 5.5 ? 0 : 4;
		}
	)", "[over.match.class.deduct] class template arguments from constructors", report );

}

void tests::class_arguments_come_from_guides_and_fields ( check& report ) {

	language_runs ( R"(
		struct text { const char* letters; };
		template < class type > struct holder { type held; holder ( type given ) : held ( given ) { } holder ( const char* given, int ) : held { given } { } };
		holder ( const char*, int ) -> holder < text >;
		template < class type > holder ( type* ) -> holder < long long >;
		template < class type > struct place { type x, y; int layer = 2; };
		template < class... types > struct joined : types... { using types::operator ( )...; };
		template < class... types > joined ( types... ) -> joined < types... >;
		int failed ( ) {
			holder named ( "abc", 0 );
			if ( named.held.letters [ 1 ] != 'b' ) return 1;
			static_assert ( sizeof ( holder ( 3 ) ) == 4 );
			place here { 1.5, 2.5 };
			if ( here.y != 2.5 || here.layer != 2 ) return 2;
			joined both { [ ] ( int given ) { return given + 1; }, [ ] ( const char* given ) { return given [ 0 ] + 0; } };
			return both ( 4 ) == 5 && both ( "a" ) == 'a' ? 0 : 3;
		}
	)", "[temp.deduct.guide] deduction guides, and the fields of a class without constructors", report );

}

void tests::class_arguments_need_values ( check& report ) {

	conform_refused ( "template < class T > struct box { box ( ) { } };\nvoid f ( ) {\n\tbox made;\n}\n", "the template arguments of box cannot be worked out", 3, 6, report );
	conform_refused ( "template < class T > struct box { box ( T, T ) { } };\nvoid f ( ) {\n\tbox made ( 1, 2.0 );\n}\n", "(int, double)", 3, 6, report );

}

void tests::noexcept_asks_what_an_expression_calls ( check& report ) {

	language_runs ( R"(
		void loud ( );
		void calm ( ) noexcept;
		void other ( ) noexcept ( false );
		void old ( ) throw ( );
		template < class type > struct held {
			type value;
			held ( ) noexcept ( noexcept ( type ( ) ) ) { }
			void swap ( held& with ) noexcept ( noexcept ( with.value.work ( ) ) );
			~held ( ) { }
		};
		struct safe { safe ( ) noexcept { } void work ( ) noexcept; };
		struct risky { risky ( ) { } void work ( ); };
		template < class type > void run ( type given ) noexcept ( sizeof ( type ) > 4 );
		static_assert ( noexcept ( calm ( ) ) && !noexcept ( loud ( ) ) && !noexcept ( other ( ) ) && noexcept ( old ( ) ) && noexcept ( 1 + 2 ) );
		static_assert ( noexcept ( held < safe > ( ) ) && !noexcept ( held < risky > ( ) ) );
		static_assert ( noexcept ( run ( 1.0 ) ) && !noexcept ( run ( 1 ) ) );
		int failed ( ) {
			held < safe > a, b;
			held < risky > c, d;
			void ( *pointer ) ( ) = calm;
			return noexcept ( a.swap ( b ) ) && !noexcept ( c.swap ( d ) ) && !noexcept ( pointer ( ) ) ? 0 : 1;
		}
	)", "[expr.unary.noexcept] the noexcept operator and conditions", report );

}

void tests::parameters_are_seen_after_their_list ( check& report ) {

	language_runs ( R"(
		template < class one, class two > auto add ( one a, two b ) -> decltype ( a + b ) { return a + b; }
		auto same ( int given ) -> decltype ( given ) { return given; }
		struct limits { static int ( min ) ( ) { return -5; } static int ( max ) ( ) { return 5; } };
		int failed ( ) {
			static_assert ( sizeof ( add ( 1, 2.0 ) ) == 8 );
			return add ( 1, 2.5 ) == 3.5 && same ( 4 ) == 4 && ( limits::max ) ( ) == 5 && limits::min ( ) == -5 ? 0 : 1;
		}
	)", "[dcl.fct] parameters named in a trailing return type, and declared names in ( )", report );

}

void tests::class_arguments_are_deduced_through_aliases ( check& report ) {

	language_runs ( R"(
		template < class T > struct plain { };
		template < class T > struct pooled { int id = 0; };
		template < class T, class A = plain < T > > struct row {
			T first;
			int size;
			row ( T a, int n ) : first ( a ), size ( n ) { }
			row ( T a, int n, A from ) : first ( a ), size ( n ) { }
		};
		template < class T, class U > struct two { T a; U b; };
		template < class T, class U > struct tagged { T held; tagged ( T a ) : held ( a ) { } };
		template < class... T > struct many { many ( T... ) { } };
		template < class T > struct span { T* at; template < class I > span ( I from, I to ) : at ( from ) { } };
		template < class I > span ( I*, I* ) -> span < I >;

		namespace pool { template < class T > using row = ::row < T, pooled < T > >; }
		template < class T > using same = two < T, T >;
		template < class T > using marked = tagged < T, char >;
		template < class A, class... T > using lead = many < A, T... >;
		template < class T > using view = span < T >;

		int failed ( ) {

			pool::row a ( 1.5, 2 );
			pool::row b ( a );
			pool::row c { a };
			pool::row d ( 'x', 2, pooled < char > ( ) );
			same e { 1, 2 };
			marked f = 3;
			lead g ( 1, 2.0, 'a' );
			int numbers [ 2 ] = { 7, 8 };
			view h ( numbers + 1, numbers + 2 );

			static_assert ( __is_same ( decltype ( a ), row < double, pooled < double > > ) );
			static_assert ( __is_same ( decltype ( b ), decltype ( a ) ) && __is_same ( decltype ( c ), decltype ( a ) ) );
			static_assert ( __is_same ( decltype ( d ), row < char, pooled < char > > ) );
			static_assert ( __is_same ( decltype ( e ), two < int, int > ) );
			static_assert ( __is_same ( decltype ( f ), tagged < int, char > ) );
			static_assert ( __is_same ( decltype ( g ), many < int, double, char > ) );
			static_assert ( __is_same ( decltype ( h ), span < int > ) );

			auto made = marked ( 2.5 );
			static_assert ( __is_same ( decltype ( new marked ( 4 ) ), tagged < int, char >* ) );

			return made.held == 2.5 && *h.at == 8 && c.first == 1.5 && c.size == 2 ? 0 : 1;

		}
	)", "[over.match.class.deduct] the alias decides the arguments its values do not", report );
	conform_refused ( "template < class T > struct box { box ( T ) { } };\ntemplate < class T > using none = T;\nnone x ( 3 );\n", "none needs its template arguments here, as it does not stand for a class template", 3, 6, report );
	conform_refused ( "template < class T > struct box { box ( T, int ) { } };\ntemplate < class T > using mine = box < T >;\nmine x ( 3 );\n", "the template arguments of mine cannot be worked out from these values: (int)", 3, 6, report );

}

void tests::class_arguments_come_from_bases ( check& report ) {

	language_runs ( R"(
		template < class... types > struct joined : types... { using types::operator ( )...; };
		template < class type > struct base { type value; };
		template < class type, class last > struct held : base < type > { last end; };
		constexpr int power ( int n ) { int made = 1; while ( n-- > 0 ) made *= 10; return made; }
		template < int count > struct sized { };
		template < class type > struct clock {
			static constexpr int digits = [ ] { return 2; } ( );
			using steps = sized < power ( digits ) >;
			type value;
			clock ( ) : value ( 1 ) { }
			explicit clock ( type given ) : value ( given ) { }
		};
		int failed ( ) {
			joined calls { [ ] ( int a ) { return a + 1; }, [ ] ( const char* text ) { return text [ 0 ] - 'a'; } };
			if ( calls ( 4 ) != 5 || calls ( "c" ) != 2 ) return 1;
			held two { base < long long > { 7 }, 'x' };
			if ( two.value != 7 || two.end != 'x' || sizeof ( two ) != 16 ) return 2;
			clock now ( 3.5 );
			return sizeof ( now ) == 8 && now.value == 3.5 ? 0 : 3;
		}
	)", "[over.match.class.deduct] arguments from the bases of an aggregate, packs of them included, and past an alias that needs a value of the class", report );

}

void tests::constraints_wait_until_the_arguments_fit ( check& report ) {

	language_runs ( R"(
		template < class type > struct size_of_list;
		template < class... types > struct list { };
		template < class... types > struct size_of_list < list < types... > > { static constexpr int value = sizeof... ( types ); };
		template < class type > constexpr int size_of_list_v = size_of_list < type >::value;
		template < int count > struct span {
			int made = 0;
			template < class type, int... places > requires ( size_of_list_v < type > == count ) constexpr span ( int*, const type&, list < char [ places ]... >* ) : made ( 1 ) { }
			template < class... types > constexpr span ( int*, types... ) : made ( 2 ) { }
		};
		int failed ( ) {
			int value = 0;
			span < 2 > one ( &value, 3, 4 );
			span < 1 > two ( &value, 3 );
			return one.made == 2 && two.made == 2 ? 0 : 1;
		}
	)", "[over.match.viable] a constraint is looked at only when the call has as many arguments as the function needs", report );

}

void tests::guide_tests ( suite& into ) {

	into.add ( "constructor_templates_deduce_and_forward", constructor_templates_deduce_and_forward );
	into.add ( "conversion_templates_follow_the_target", conversion_templates_follow_the_target );
	into.add ( "class_arguments_come_from_constructors", class_arguments_come_from_constructors );
	into.add ( "class_arguments_come_from_guides_and_fields", class_arguments_come_from_guides_and_fields );
	into.add ( "class_arguments_need_values", class_arguments_need_values );
	into.add ( "noexcept_asks_what_an_expression_calls", noexcept_asks_what_an_expression_calls );
	into.add ( "parameters_are_seen_after_their_list", parameters_are_seen_after_their_list );
	into.add ( "class_arguments_are_deduced_through_aliases", class_arguments_are_deduced_through_aliases );
	into.add ( "class_arguments_come_from_bases", class_arguments_come_from_bases );
	into.add ( "constraints_wait_until_the_arguments_fit", constraints_wait_until_the_arguments_fit );

}