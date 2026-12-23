#include "tests/dividing_tests/dividing_tests.h"
#include "tests/operands_tests/operands_tests.h"

void tests::divisions_by_constants_match_the_processor ( check& report ) {

	const char* types [ ] = { "int", "unsigned int", "long long", "unsigned long long" };
	const int64_t divisors [ ] = { 2, 3, 4, 5, 6, 7, 9, 10, 11, 12, 25, 60, 64, 88, 100, 125, 641, 1000, 1024, 10000, 65535, 65537, 1000003, 1 << 30, 2147483647 };
	const int64_t numbers [ ] = { 0, 1, 2, 3, 6, 7, 8, 63, 64, 99, 100, 641, 999, 4095, 65535, 65536, 1000002, 1000003, 2147483646, 2147483647, -1, -2, -3, -7, -8, -64, -100, -65537, -2147483647, -2147483648ll, 4294967295ll, 4294967296ll, 6700417ll * 641, 9223372036854775807ll, -9223372036854775807ll, -9223372036854775807ll - 1, 0x0123456789ABCDEFll, -0x0123456789ABCDEFll };
	stock::writer letters;

	for ( int32_t k = 0; k < 4; k++ ) {

		letters.add ( "extern \"C\" bool same" ).number ( k ).add ( " ( long long given ) { " ).add ( types [ k ] ).add ( " x = ( " ).add ( types [ k ] ).add ( " ) given; bool fine = true; volatile " ).add ( types [ k ] ).add ( " by;\n" );

		for ( int64_t divisor : divisors )
			letters.add ( "\tby = " ).number ( divisor ).add ( "; fine = fine && x / " ).number ( divisor ).add ( " == x / by && x % " ).number ( divisor ).add ( " == x % by;\n" );

		letters.add ( "\treturn fine; }\n" );

	}

	letters.add ( "extern \"C\" long long large ( long long x ) { return x / 10000000019 * 1000 + x % 10000000019; }\n" );

	back_program program;

	if ( back_build ( letters.get ( ), program, report ) ) {

		for ( int32_t k = 0; k < 4; k++ ) {

			stock::writer name;

			name.add ( "same" ).number ( k );

			bool ( *same ) ( int64_t ) = reinterpret_cast < bool ( * ) ( int64_t ) > ( back_function ( program, name.get ( ) ) );

			for ( int64_t number : numbers )
				if ( !same ( number ) )
					report.same ( number, 0, types [ k ] );

		}

		int64_t ( *large ) ( int64_t ) = reinterpret_cast < int64_t ( * ) ( int64_t ) > ( back_function ( program, "large" ) );

		report.same ( large ( 70000000135ll ), 7002, "7 times and 2 left" );
		report.same ( large ( -70000000135ll ), -7002, "the same below 0" );

	}

	back_release ( program );

}

void tests::divisions_by_constants_do_not_divide ( check& report ) {

	back_program program;

	if ( back_build ( R"(
		extern "C" int half ( int x ) { return x / 2; }
		extern "C" int left ( int x ) { return x % 10; }
		extern "C" unsigned tenth ( unsigned x ) { return x / 10; }
		extern "C" long long apart ( const char* a, const char* b ) { struct item { char room [ 88 ]; }; return ( const item* ) a - ( const item* ) b; }
		extern "C" int by ( int x, int y ) { return x / y; }
	)", program, report ) ) {

		int32_t ( *half ) ( int32_t ) = reinterpret_cast < int32_t ( * ) ( int32_t ) > ( back_function ( program, "half" ) );
		int64_t ( *apart ) ( const char*, const char* ) = reinterpret_cast < int64_t ( * ) ( const char*, const char* ) > ( back_function ( program, "apart" ) );
		const char room [ 265 ] = { };

		report.same ( half ( -7 ) * 10 + half ( 7 ), -27, "-3 and 3: a quotient is cut towards 0" );
		report.same ( apart ( room + 264, room ) * 10 + apart ( room, room + 88 ), 29, "3 items on, 1 back" );

		const char* names [ ] = { "half", "left", "tenth", "apart" };

		for ( const char* name : names )
			report.same ( operands_count ( program, name, code::machine_op::IDIV ) + operands_count ( program, name, code::machine_op::DIV ), 0, name );

		report.same ( operands_count ( program, "by", code::machine_op::IDIV ), 1, "an unknown divisor needs the instruction" );

	}

	back_release ( program );

}

void tests::dividing_tests ( suite& into ) {

	into.add ( "divisions_by_constants_match_the_processor", divisions_by_constants_match_the_processor );
	into.add ( "divisions_by_constants_do_not_divide", divisions_by_constants_do_not_divide );

}