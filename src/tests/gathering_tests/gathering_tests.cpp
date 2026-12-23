#include "tests/gathering_tests/gathering_tests.h"
#include "tests/repeats_tests/repeats_tests.h"
#include "code/compile/middle/gathering/gathering.h"

int32_t tests::gathering_writes ( const back_program& program, const char* name ) {

	code::ir_function gathered = repeats_function ( program, name );
	int32_t count = 0;

	code::gathering_run ( gathered );

	for ( const code::ir_block& block : gathered.blocks )
		for ( int32_t at : block.code )
			count += block.alive && gathered.values [ at ].op == code::ir_op::STORE ? 1 : 0;

	return count;

}

void tests::constant_writes_are_gathered ( check& report ) {

	back_program program;

	if ( back_build ( R"(
		struct item { int a, b; float c, d; long long e; short f, g; unsigned char h [ 4 ]; };
		extern "C" void cleared ( item* one ) { one->a = 0; one->b = 0; one->c = 0; one->d = 0; one->e = 0; one->f = 0; one->g = 0; one->h [ 0 ] = 0; one->h [ 1 ] = 0; one->h [ 2 ] = 0; one->h [ 3 ] = 0; }
		extern "C" void filled ( item* one ) { one->b = -1; one->a = -1; one->c = 1; one->d = 2; one->f = 3; one->g = 4; one->h [ 0 ] = 1; one->h [ 1 ] = 2; one->h [ 2 ] = 3; one->h [ 3 ] = 200; }
	)", program, report ) ) {

		void ( *cleared ) ( int32_t* ) = reinterpret_cast < void ( * ) ( int32_t* ) > ( back_function ( program, "cleared" ) );
		void ( *filled ) ( int32_t* ) = reinterpret_cast < void ( * ) ( int32_t* ) > ( back_function ( program, "filled" ) );
		alignas ( 8 ) int32_t words [ 9 ] = { 5, 5, 5, 5, 5, 5, 5, 5, 5 };
		int32_t sum = 0;

		cleared ( words );

		for ( int32_t word : words )
			sum += word;

		report.same ( sum, 5, "32 bytes are cleared and none after them" );
		filled ( words );
		report.expect ( words [ 0 ] == -1 && words [ 1 ] == -1 && words [ 2 ] == 0x3F800000 && words [ 3 ] == 0x40000000, "two numbers and the floats 1 and 2" );
		report.expect ( words [ 6 ] == 0x00040003 && words [ 7 ] == static_cast < int32_t > ( 0xC8030201 ) && words [ 8 ] == 5, "3 and 4, then 1, 2, 3 and 200" );
		report.same ( gathering_writes ( program, "cleared" ), 0, "one clear stands for all eleven writes" );
		report.same ( gathering_writes ( program, "filled" ), 5, "one write for a and b, one each for c and d, one for f and g, one for h" );

	}

	back_release ( program );

}

void tests::gathered_writes_keep_their_order ( check& report ) {

	back_program program;

	if ( back_build ( R"(
		extern "C" int between ( int* a, int* b ) { a [ 0 ] = 0; int seen = *b; a [ 1 ] = 0; return seen * 10 + *b; }
		extern "C" void over ( int* a, int* b ) { a [ 0 ] = 0; *b = 7; a [ 1 ] = 0; }
		extern "C" void twice ( int* a ) { a [ 0 ] = 1; a [ 1 ] = 0; a [ 0 ] = 0; }
		int shown; void show ( int* a ) { shown = shown * 10 + a [ 1 ]; }
		extern "C" int called ( int* a, void ( *seen ) ( int* ) ) { a [ 0 ] = 0; seen ( a ); a [ 1 ] = 0; seen ( a ); return shown; }
		extern "C" int start ( int* a ) { return called ( a, show ); }
	)", program, report ) ) {

		int32_t ( *between ) ( int32_t*, int32_t* ) = reinterpret_cast < int32_t ( * ) ( int32_t*, int32_t* ) > ( back_function ( program, "between" ) );
		void ( *over ) ( int32_t*, int32_t* ) = reinterpret_cast < void ( * ) ( int32_t*, int32_t* ) > ( back_function ( program, "over" ) );
		void ( *twice ) ( int32_t* ) = reinterpret_cast < void ( * ) ( int32_t* ) > ( back_function ( program, "twice" ) );
		int32_t ( *start ) ( int32_t* ) = reinterpret_cast < int32_t ( * ) ( int32_t* ) > ( back_function ( program, "start" ) );
		int32_t values [ 2 ] = { 3, 4 };

		report.same ( between ( values, values + 1 ), 40, "the 4 is read before it is cleared" );
		values [ 0 ] = 3;
		over ( values, values );
		report.same ( values [ 0 ] * 10 + values [ 1 ], 70, "the 7 comes after the first 0" );
		twice ( values );
		report.same ( values [ 0 ] * 10 + values [ 1 ], 0, "the last write counts" );
		values [ 1 ] = 6;
		report.same ( start ( values ), 60, "a call sees what was written before it and no more" );

	}

	back_release ( program );

}

void tests::gathering_tests ( suite& into ) {

	into.add ( "constant_writes_are_gathered", constant_writes_are_gathered );
	into.add ( "gathered_writes_keep_their_order", gathered_writes_keep_their_order );

}