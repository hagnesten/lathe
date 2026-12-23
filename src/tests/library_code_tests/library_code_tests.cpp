#include "tests/library_code_tests/library_code_tests.h"
#include "tests/compile_back_tests/compile_back_tests.h"

void tests::library_code_same ( const char* letters, const library_code_call ( & calls ) [ LIBRARY_CODE_MOST_CALLS ], check& report ) {

	for ( int32_t optimized = 0; optimized < 2; optimized++ ) {

		back_program program;

		if ( back_build ( letters, program, report, optimized == 1 ) )
			for ( const library_code_call& one : calls )
				if ( one.name )
					report.same ( reinterpret_cast < int32_t ( * ) ( int32_t ) > ( back_function ( program, one.name ) ) ( 0 ), one.wanted, one.message );

		back_release ( program );

	}

}

void tests::classes_inside_templates_are_made_when_used ( check& report ) {

	const char* letters = R"(
		namespace later {
			struct absent;
			template < typename type > struct box {
				struct holds { type value; };
				struct pair { int a = 3; int b = 4; int sum ( ) const { return a + b; } friend int total ( const pair& one ) { return one.a * one.b; } static int kept; enum { third = 5 }; };
				struct deep { struct deeper { static constexpr int value = 6; }; pair both; };
				struct outside { int read ( ); };
				struct whole;
				holds* none = nullptr;
				int size ( ) { return sizeof ( holds ); }
			};
			template < typename type > int box < type >::outside::read ( ) { return 7; }
			template < typename type > struct box < type >::whole { int value = 8; };
			template < typename type > int box < type >::pair::kept = 9;
			template < > struct box < char >::pair { int sum ( ) { return 10; } };
			template struct box < short >;
		}
		int named ( int k ) { later::box < later::absent > one; return ( one.none == nullptr ) + k; }
		int sized ( int k ) { later::box < int > one; return one.size ( ) + k; }
		int joined ( int k ) { later::box < int >::pair one; return one.sum ( ) * 100 + total ( one ) + k; }
		int deep ( int k ) { later::box < int >::deep one; return one.both.a * 10 + later::box < int >::deep::deeper::value + k; }
		int outside ( int k ) { return later::box < int >::outside ( ).read ( ) * 10 + later::box < int >::whole ( ).value + k; }
		int kept ( int k ) { return later::box < int >::pair::kept * 10 + later::box < long >::pair::third + k; }
		int own ( int k ) { return later::box < char >::pair ( ).sum ( ) + k; }
	)";
	const library_code_call calls [ LIBRARY_CODE_MOST_CALLS ] = {
		{ "named(int)", 1, "a class inside a template that nobody uses may hold an unfinished type" },
		{ "sized(int)", 4, "sizeof makes the class" },
		{ "joined(int)", 712, "a value makes it: 3 + 4, and a friend found through it: 3 * 4" },
		{ "deep(int)", 36, "a class two levels down is made on its own" },
		{ "outside(int)", 78, "functions and whole classes written outside belong to it" },
		{ "kept(int)", 95, "so do its variables, and its enumerators are there" },
		{ "own(int)", 10, "one inner class can be written anew for one argument" }
	};

	library_code_same ( letters, calls, report );

}

void tests::references_and_deduced_names_take_parentheses_and_braces ( check& report ) {

	const char* letters = R"(
		struct point { int x; int y; };
		const point& fixed_point = { 3, 4 };
		auto counted { 5 };
		auto wrapped ( 6 );
		int number = 7;
		int& named { number };
		constexpr const point& known { 8, 9 };
		constexpr const int& six = 6;
		static_assert ( known.x * 10 + known.y == 89 && six == 6 );
		int& held ( int& one ) { static int& kept ( one ); return kept; }
		int rounded ( int k ) { int here = 1; int& round ( here ); round += 10; return here + k; }
		int braced ( int k ) { int here = 1; int& brace { here }; brace += 20; return here + k; }
		int listed ( int k ) { const int& two = { 2 }; int&& three { 3 }; return two * 10 + three + k; }
		int deduced ( int k ) { auto four ( 4 ); auto five { 5 }; return four * 10 + five + k; }
		int whole ( int k ) { const point& made { 6, 7 }; return made.x * 10 + made.y + k; }
		int kept ( int k ) { static int one = 8; held ( one ) = 9; return one + k; }
		int outer ( int k ) { named = 2; return number * 10000 + fixed_point.x * 1000 + fixed_point.y * 100 + counted * 10 + wrapped + k; }
	)";
	const library_code_call calls [ LIBRARY_CODE_MOST_CALLS ] = {
		{ "rounded(int)", 11, "int& a ( b ) refers to b" },
		{ "braced(int)", 21, "int& a { b } refers to b as well" },
		{ "listed(int)", 23, "a reference started with a number keeps it" },
		{ "deduced(int)", 45, "auto a ( 4 ) and auto a { 5 } are ints" },
		{ "whole(int)", 67, "a reference started with a list keeps an object made from it" },
		{ "kept(int)", 9, "a static reference refers to what it was first given" },
		{ "outer(int)", 23456, "the same holds outside functions" }
	};

	library_code_same ( letters, calls, report );

}

void tests::built_in_type_changes_follow_the_standard_ones ( check& report ) {

	const char* letters = R"(
		template < typename one, typename other > constexpr bool same = false;
		template < typename one > constexpr bool same < one, one > = true;
		int number = 7;
		int& named = number;
		static_assert ( same < __remove_const ( const int ), int > && same < __remove_volatile ( volatile int ), int > && same < __remove_cv ( const volatile int ), int > );
		static_assert ( same < __remove_reference_t ( int&& ), int > && same < __remove_cvref ( const int& ), int > && same < __remove_pointer ( int* const ), int > );
		static_assert ( same < __remove_extent ( int [ 2 ] [ 3 ] ), int [ 3 ] > && same < __remove_all_extents ( int [ 2 ] [ 3 ] ), int > );
		static_assert ( same < __add_pointer ( int& ), int* > && same < __add_lvalue_reference ( int&& ), int& > && same < __add_rvalue_reference ( int& ), int& > && same < __add_lvalue_reference ( void ), void > );
		static_assert ( same < __decay ( const int [ 4 ] ), const int* > && same < __decay ( int ( int ) ), int ( * ) ( int ) > && same < __decay ( const int& ), int > );
		static_assert ( same < __typeof__ ( number + 1L ), long > && same < __typeof ( char ), char > );
		template < typename type > struct plain { using made = __remove_cvref ( type ); };
		static_assert ( same < plain < const char& >::made, char > );
		int kept ( int k ) { __typeof__ ( named ) one = named; one++; return number * 10 + one + k; }
	)";
	const library_code_call calls [ LIBRARY_CODE_MOST_CALLS ] = {
		{ "kept(int)", 78, "__typeof__ drops the reference, so the first number stays" }
	};

	library_code_same ( letters, calls, report );

}

void tests::templates_of_a_real_library_are_understood ( check& report ) {

	const char* letters = R"(
		template < typename type > struct item { type value; int twice ( ) const; };
		template < typename type > struct holder { type value; int twice ( ) const; };
		template < typename type > int item < type >::twice ( ) const { return value * 2; }
		template < typename type > struct holder < item < type >> { item < type > value; int twice ( ) const; };
		template < typename type > int holder < item < type >>::twice ( ) const { return value.twice ( ) * 2; }
		template < typename type, typename other > int measured ( type one );
		template < typename type, typename other = long long > int measured ( type one ) { return sizeof ( type ) * 10 + sizeof ( other ); }
		template < typename type, bool wide > concept fits = requires { requires ( wide ? sizeof ( type ) == 8 : sizeof ( type ) == 4 ); };
		template < typename type > struct listed { typedef type kept; typedef kept* place; listed ( place one, int count ) : sum ( 0 ) { for ( int i = 0; i < count; i++ ) sum += one [ i ]; } type sum; };
		template < typename type > struct shown;
		template < typename other > struct shown { static int read ( ) { return sizeof ( other ); } };
		int outside ( int k ) { return holder < item < int >> { { 3 } }.twice ( ) + k; }
		int defaulted ( int k ) { return measured < int > ( 1 ) + k; }
		int chosen ( int k ) { return fits < int, false > + fits < int, true > * 2 + fits < long long, true > * 4 + k; }
		int guided ( int k ) { int three [ 3 ] = { 1, 2, 4 }; listed made ( three, 3 ); return made.sum + k; }
		int renamed ( int k ) { return shown < short >::read ( ) + k; }
	)";
	const library_code_call calls [ LIBRARY_CODE_MOST_CALLS ] = {
		{ "outside(int)", 12, "a member of a class whose name ends in >> is defined outside: 3 * 2 * 2" },
		{ "defaulted(int)", 48, "a default argument given in a later declaration counts" },
		{ "chosen(int)", 5, "a constraint can choose with ?:" },
		{ "guided(int)", 7, "a constructor whose parameter uses a typedef of the class deduces: 1 + 2 + 4" },
		{ "renamed(int)", 2, "a later declaration can rename the parameter" }
	};

	library_code_same ( letters, calls, report );

}

void tests::library_code_tests ( suite& into ) {

	into.add ( "classes_inside_templates_are_made_when_used", classes_inside_templates_are_made_when_used );
	into.add ( "references_and_deduced_names_take_parentheses_and_braces", references_and_deduced_names_take_parentheses_and_braces );
	into.add ( "built_in_type_changes_follow_the_standard_ones", built_in_type_changes_follow_the_standard_ones );
	into.add ( "templates_of_a_real_library_are_understood", templates_of_a_real_library_are_understood );

}