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

void tests::library_code_tests ( suite& into ) {

	into.add ( "references_and_deduced_names_take_parentheses_and_braces", references_and_deduced_names_take_parentheses_and_braces );

}