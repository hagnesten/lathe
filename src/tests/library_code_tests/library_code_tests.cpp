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

void tests::built_in_questions_about_real_numbers ( check& report ) {

	const char* letters = R"(
		double zero = 0.0;
		int kinds ( double one ) { return __builtin_isnan ( one ) + __builtin_isinf ( one ) * 2 + __builtin_isfinite ( one ) * 4 + __builtin_isnormal ( one ) * 8 + ( __builtin_signbit ( one ) != 0 ) * 16; }
		int classed ( double one ) { return __builtin_fpclassify ( 1, 2, 3, 4, 5, one ); }
		int plain ( int k ) { return kinds ( 1.5 ) + k; }
		int minus ( int k ) { return kinds ( -1.5 ) + k; }
		int none ( int k ) { return kinds ( zero / zero ) % 16 + k; }
		int endless ( int k ) { return kinds ( 1.0 / zero ) + k; }
		int nothing ( int k ) { return kinds ( zero ) + k; }
		int least ( int k ) { return kinds ( 0x1p-1060 ) + k; }
		int signs ( int k ) { return __builtin_isinf_sign ( -1.0 / zero ) * 10 + __builtin_isinf_sign ( 1.0 / zero ) + k; }
		int classes ( int k ) { return classed ( zero / zero ) * 10000 + classed ( 1.0 / zero ) * 1000 + classed ( 2.0 ) * 100 + classed ( 0x1p-1060 ) * 10 + classed ( zero ) + k; }
		int ordered ( int k ) { double none = zero / zero; return __builtin_isgreater ( 2.0, 1.0 ) + __builtin_isless ( 2.0, none ) * 2 + __builtin_isunordered ( 1.0, none ) * 4 + __builtin_islessgreater ( 1.0, 2.0f ) * 8 + __builtin_isgreaterequal ( 1.0, 1 ) * 16 + __builtin_islessequal ( none, none ) * 32 + k; }
		int sized ( int k ) { return static_cast < int > ( __builtin_fabs ( -3.5 ) * 10 + __builtin_fabsf ( -2.0f ) ) + k; }
	)";
	const library_code_call calls [ LIBRARY_CODE_MOST_CALLS ] = {
		{ "plain(int)", 12, "1.5 is finite and normal" },
		{ "minus(int)", 28, "-1.5 has its sign bit set too" },
		{ "none(int)", 1, "0 / 0 is no number" },
		{ "endless(int)", 2, "1 / 0 is infinite" },
		{ "nothing(int)", 4, "0 is finite and not normal" },
		{ "least(int)", 4, "a number below the normal range is finite" },
		{ "signs(int)", -9, "-10 for minus infinity and 1 for infinity" },
		{ "classes(int)", 12345, "the five classes in their order" },
		{ "ordered(int)", 29, "1, 4, 8 and 16 hold; comparing with no number does not" },
		{ "sized(int)", 37, "35 and 2" }
	};

	library_code_same ( letters, calls, report );

}

void tests::alloca_takes_memory_from_the_stack ( check& report ) {

	const char* letters = R"(
		int filled ( char* room, int size ) { for ( int i = 0; i < size; i++ ) room [ i ] = static_cast < char > ( i ); int sum = 0; for ( int i = 0; i < size; i++ ) sum += static_cast < unsigned char > ( room [ i ] ); return sum; }
		int small ( int k ) { return filled ( static_cast < char* > ( __builtin_alloca ( 16 ) ), 16 ) + k; }
		int large ( int k ) { int size = 100000 + k; return filled ( static_cast < char* > ( __builtin_alloca ( size ) ), size ); }
		int many ( int k ) { int* last = nullptr; for ( int i = 1; i <= 10; i++ ) { int** made = static_cast < int** > ( __builtin_alloca ( 8 + k ) ); *made = last; last = reinterpret_cast < int* > ( made ); } int count = 0; for ( ; last != nullptr; last = *reinterpret_cast < int** > ( last ) ) count++; return count; }
		int aligned ( int k ) { int wrong = 0; for ( int i = 1; i < 40; i++ ) wrong += ( reinterpret_cast < unsigned long long > ( __builtin_alloca ( i + k ) ) & 15 ) != 0; return wrong; }
	)";
	const library_code_call calls [ LIBRARY_CODE_MOST_CALLS ] = {
		{ "small(int)", 120, "0 to 15 added" },
		{ "large(int)", 12742320, "100,000 bytes: 390 times 32,640, and 12,720" },
		{ "many(int)", 10, "each turn of a loop keeps its own memory" },
		{ "aligned(int)", 0, "every address is a multiple of 16" }
	};

	library_code_same ( letters, calls, report );

}

void tests::built_in_atomics_take_whole_objects ( check& report ) {

	const char* letters = R"(
		struct pair { int a; int b; };
		int added ( int k ) { int one = 5; int before = __atomic_fetch_add ( &one, 3, 5 ); return before * 100 + __atomic_add_fetch ( &one, 2, 0 ) * 10 + __atomic_load_n ( &one, 2 ) - one + k; }
		int bits ( int k ) { int one = 12; int before = __atomic_fetch_or ( &one, 3, 5 ); int after = __atomic_and_fetch ( &one, 6, 5 ); return before * 100 + after * 10 + __atomic_fetch_xor ( &one, 1, 5 ) + one * 1000 + k; }
		int whole ( int k ) { pair one = { 1, 2 }; pair two = { 3, 4 }; pair kept; __atomic_exchange ( &one, &two, &kept, 5 ); pair seen; __atomic_load ( &one, &seen, 5 ); return kept.a * 1000 + kept.b * 100 + seen.a * 10 + seen.b + k; }
		int compared ( int k ) { int one = 5; int wanted = 4; bool first = __atomic_compare_exchange_n ( &one, &wanted, 9, false, 5, 5 ); bool second = __atomic_compare_exchange_n ( &one, &wanted, 9, false, 5, 5 ); return one * 1000 + wanted * 100 + first * 10 + second + k; }
		int flagged ( int k ) { bool one = false; int before = __atomic_test_and_set ( &one, 5 ); int after = __atomic_test_and_set ( &one, 5 ); __atomic_clear ( &one, 5 ); return before * 100 + after * 10 + one + k; }
		int free ( int k ) { return __atomic_always_lock_free ( 8, 0 ) + __atomic_is_lock_free ( 4, nullptr ) * 2 + k; }
	)";
	const library_code_call calls [ LIBRARY_CODE_MOST_CALLS ] = {
		{ "added(int)", 600, "5 before, 10 after both" },
		{ "bits(int)", 8266, "12, then 15 with 6 is 6, then 7" },
		{ "whole(int)", 1234, "the old pair and the new one" },
		{ "compared(int)", 9501, "the first try reports 5, the second stores 9" },
		{ "flagged(int)", 10, "clear before, set after, and clear again" },
		{ "free(int)", 3, "8 and 4 bytes need no lock" }
	};

	library_code_same ( letters, calls, report );

}

void tests::built_in_places_name_the_caller ( check& report ) {

	const char* letters = R"(
		int written ( int line = __builtin_LINE ( ), const char* name = __builtin_FUNCTION ( ) ) { return line * 10 + ( name [ 0 ] == 'p' ); }
		int placed ( int k ) {
			int one = written ( );
			return written ( ) - one + k;
		}
		int named ( int k ) { return written ( ) % 10 + k; }
		int known ( int k ) { return __builtin_constant_p ( 3 * 4 ) * 10 + __builtin_constant_p ( k ) + k; }
	)";
	const library_code_call calls [ LIBRARY_CODE_MOST_CALLS ] = {
		{ "placed(int)", 10, "two calls one line apart" },
		{ "named(int)", 0, "the name is the caller's, which starts with n" },
		{ "known(int)", 10, "3 * 4 is known, a parameter is not" }
	};

	library_code_same ( letters, calls, report );

}

void tests::library_code_tests ( suite& into ) {

	into.add ( "classes_inside_templates_are_made_when_used", classes_inside_templates_are_made_when_used );
	into.add ( "references_and_deduced_names_take_parentheses_and_braces", references_and_deduced_names_take_parentheses_and_braces );
	into.add ( "built_in_type_changes_follow_the_standard_ones", built_in_type_changes_follow_the_standard_ones );
	into.add ( "templates_of_a_real_library_are_understood", templates_of_a_real_library_are_understood );
	into.add ( "built_in_questions_about_real_numbers", built_in_questions_about_real_numbers );
	into.add ( "alloca_takes_memory_from_the_stack", alloca_takes_memory_from_the_stack );
	into.add ( "built_in_atomics_take_whole_objects", built_in_atomics_take_whole_objects );
	into.add ( "built_in_places_name_the_caller", built_in_places_name_the_caller );

}