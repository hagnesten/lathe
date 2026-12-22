#include "tests/repeats_tests/repeats_tests.h"
#include "code/compile/back/select/select.h"

const code::ir_function& tests::repeats_function ( const back_program& program, const char* name ) {

	const code::ir_module& module = program.unit->module;

	return module.functions [ module.symbols [ code::ir_symbol_find_shown ( module, name, stock::length ( name ) ) ].function ];

}

int32_t tests::repeats_count ( const back_program& program, const char* name, code::ir_op op ) {

	const code::ir_function& from = repeats_function ( program, name );
	int32_t count = 0;

	for ( const code::ir_block& block : from.blocks )
		for ( int32_t at : block.code )
			count += from.values [ at ].op == op ? 1 : 0;

	return count;

}

int32_t tests::repeats_addresses_made ( const back_program& program, const char* name ) {

	code::ir_module& module = program.unit->module;
	code::machine_function made;
	stock::writer why;
	int32_t count = 0;

	if ( !code::select_function ( module, static_cast < int32_t > ( &repeats_function ( program, name ) - module.functions.data ( ) ), made, why ) )
		return -1;

	for ( const code::machine_block& block : made.blocks )
		for ( const code::machine_instruction& one : block.code )
			count += one.op == code::machine_op::LEA ? 1 : 0;

	return count;

}

void tests::repeated_work_is_done_once ( check& report ) {

	back_program program;

	if ( back_build ( R"(
		struct body { float mass; float speed [ 3 ]; int kind; };
		extern "C" int squares ( int a, int b ) { int one = ( a + b ) * ( a + b ); if ( a > 0 ) one += ( a + b ) * ( a + b ); return one; }
		extern "C" float energy ( const body* list, int at ) { return list [ at ].mass * list [ at ].speed [ 0 ] + list [ at ].mass * list [ at ].speed [ 1 ]; }
		extern "C" int stored ( int* to, int value ) { *to = value * 3; return *to + *to; }
		extern "C" int apart ( int a, int b ) { int one; if ( a ) one = b * 7; else one = b * 7 + 1; return one; }
	)", program, report ) ) {

		int32_t ( *squares ) ( int32_t, int32_t ) = reinterpret_cast < int32_t ( * ) ( int32_t, int32_t ) > ( back_function ( program, "squares" ) );
		float ( *energy ) ( const void*, int32_t ) = reinterpret_cast < float ( * ) ( const void*, int32_t ) > ( back_function ( program, "energy" ) );
		int32_t ( *stored ) ( int32_t*, int32_t ) = reinterpret_cast < int32_t ( * ) ( int32_t*, int32_t ) > ( back_function ( program, "stored" ) );
		int32_t ( *apart ) ( int32_t, int32_t ) = reinterpret_cast < int32_t ( * ) ( int32_t, int32_t ) > ( back_function ( program, "apart" ) );
		const float list [ 10 ] = { 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 2.0f, 3.0f, 5.0f, 0.0f, 0.0f };
		int32_t to = 0;

		report.same ( squares ( 2, 3 ), 50, "25 twice" );
		report.same ( squares ( -2, 5 ), 9, "9 once" );
		report.same ( repeats_count ( program, "squares", code::ir_op::MUL ), 1, "one product serves both, the second inside a branch" );
		report.expect ( energy ( list, 1 ) == 16.0f, "2 * 3 + 2 * 5" );
		report.same ( repeats_count ( program, "energy", code::ir_op::LOAD ), 3, "the mass is read once" );
		report.same ( stored ( &to, 5 ), 30, "15 and 15" );
		report.same ( to, 15, "and the write stays" );
		report.same ( repeats_count ( program, "stored", code::ir_op::LOAD ), 0, "what was just written is not read back" );
		report.same ( apart ( 1, 2 ) * 100 + apart ( 0, 2 ), 1415, "14 and 15" );
		report.same ( repeats_count ( program, "apart", code::ir_op::MUL ), 2, "two branches that never meet each do their own" );

	}

	back_release ( program );

}

void tests::repeated_reads_see_every_write ( check& report ) {

	back_program program;

	if ( back_build ( R"(
		int shared = 1;
		__declspec ( noinline ) void raise ( ) { shared += 10; }
		extern "C" int aliased ( int* a, int* b ) { int one = *a; *b = 9; return one * 10 + *a; }
		extern "C" int beside ( int* a ) { int one = a [ 0 ]; a [ 1 ] = 9; return one * 10 + a [ 0 ]; }
		extern "C" int parted ( int* a ) { int one = *a; reinterpret_cast < unsigned char* > ( a ) [ 1 ] = 1; return *a - one; }
		extern "C" int called ( ) { int one = shared; raise ( ); return shared - one; }
		extern "C" int seen ( ) { int one = 1; *const_cast < volatile int* > ( &one ) = 6; return one; }
		extern "C" int waited ( volatile int* a ) { return *a + *a; }
		extern "C" int looped ( int* a, int count ) { int sum = 0; for ( int i = 0; i < count; i++ ) { sum += *a; *a += 1; } return sum + *a; }
		extern "C" int copied ( int* a ) { struct pack { int all [ 8 ]; }; pack* list = reinterpret_cast < pack* > ( a ); int one = a [ 0 ]; list [ 0 ] = list [ 1 ]; return one * 10 + a [ 0 ]; }
	)", program, report ) ) {

		int32_t ( *aliased ) ( int32_t*, int32_t* ) = reinterpret_cast < int32_t ( * ) ( int32_t*, int32_t* ) > ( back_function ( program, "aliased" ) );
		int32_t ( *beside ) ( int32_t* ) = reinterpret_cast < int32_t ( * ) ( int32_t* ) > ( back_function ( program, "beside" ) );
		int32_t ( *parted ) ( int32_t* ) = reinterpret_cast < int32_t ( * ) ( int32_t* ) > ( back_function ( program, "parted" ) );
		int32_t ( *called ) ( ) = reinterpret_cast < int32_t ( * ) ( ) > ( back_function ( program, "called" ) );
		int32_t ( *seen ) ( ) = reinterpret_cast < int32_t ( * ) ( ) > ( back_function ( program, "seen" ) );
		int32_t ( *looped ) ( int32_t*, int32_t ) = reinterpret_cast < int32_t ( * ) ( int32_t*, int32_t ) > ( back_function ( program, "looped" ) );
		int32_t ( *copied ) ( int32_t* ) = reinterpret_cast < int32_t ( * ) ( int32_t* ) > ( back_function ( program, "copied" ) );
		int32_t values [ 16 ] = { 3, 4 };

		values [ 8 ] = 7;
		report.same ( aliased ( values, values ), 39, "3, then the 9 written through the other pointer" );
		values [ 0 ] = 3;
		report.same ( beside ( values ), 33, "a write beside it changes nothing" );
		report.same ( repeats_count ( program, "beside", code::ir_op::LOAD ), 1, "so it is read once" );
		report.same ( parted ( values ), 256, "one byte written inside it is seen" );
		report.same ( called ( ), 10, "a call may write what is shared" );
		report.same ( seen ( ), 6, "a volatile write to a local is seen" );
		report.same ( repeats_count ( program, "waited", code::ir_op::LOAD ), 2, "volatile reads are all made" );
		values [ 0 ] = 1;
		report.same ( looped ( values, 3 ), 10, "1 + 2 + 3 and 4" );
		report.same ( copied ( values ), 47, "4, then the 7 copied over it" );

	}

	back_release ( program );

}

void tests::addresses_fold_into_the_access ( check& report ) {

	back_program program;

	if ( back_build ( R"(
		struct inner { int first; int second [ 4 ]; };
		struct outer { long long before; inner held; };
		extern "C" int reached ( const outer* one ) { return one->held.second [ 2 ] - one->held.first; }
		extern "C" int indexed ( const int* list, long long at ) { return list [ at ]; }
		extern "C" void lowered ( outer* one, int by ) { one->held.second [ 1 ] = one->held.second [ 1 ] - by; }
		extern "C" const int* kept ( const outer* one ) { return one->held.second [ 3 ] ? &one->held.second [ 3 ] : nullptr; }
	)", program, report ) ) {

		int32_t ( *reached ) ( const void* ) = reinterpret_cast < int32_t ( * ) ( const void* ) > ( back_function ( program, "reached" ) );
		int32_t ( *indexed ) ( const int32_t*, int64_t ) = reinterpret_cast < int32_t ( * ) ( const int32_t*, int64_t ) > ( back_function ( program, "indexed" ) );
		void ( *lowered ) ( void*, int32_t ) = reinterpret_cast < void ( * ) ( void*, int32_t ) > ( back_function ( program, "lowered" ) );
		const int32_t* ( *kept ) ( const void* ) = reinterpret_cast < const int32_t* ( * ) ( const void* ) > ( back_function ( program, "kept" ) );
		alignas ( 8 ) int32_t values [ 8 ] = { 0, 0, 5, 10, 20, 30, 40, 0 };

		lowered ( values, 1 );
		report.same ( reached ( values ), 25, "30 - 5" );
		report.same ( values [ 4 ], 19, "20 - 1" );
		report.same ( indexed ( values, 6 ), 40, "the seventh" );
		report.expect ( kept ( values ) == values + 6, "an address that is also returned is still made" );
		report.same ( repeats_addresses_made ( program, "reached" ), 0, "members of members need no address of their own" );
		report.same ( repeats_addresses_made ( program, "indexed" ), 0, "nor does an index times four" );
		report.same ( repeats_addresses_made ( program, "lowered" ), 0, "nor does a member read and written" );

	}

	back_release ( program );

}

void tests::unread_work_is_left_out ( check& report ) {

	back_program program;

	if ( back_build ( R"(
		extern "C" int summed ( const int* list, int count ) { int lost = 1; int sum = 0; for ( int i = 0; i < count; i++ ) { lost = lost * list [ i ] + i; sum += i; } return sum; }
		extern "C" int faulty ( int a, int b ) { int lost = a / b; return a; }
	)", program, report ) ) {

		int32_t ( *summed ) ( const int32_t*, int32_t ) = reinterpret_cast < int32_t ( * ) ( const int32_t*, int32_t ) > ( back_function ( program, "summed" ) );

		report.same ( summed ( nullptr, 5 ), 10, "0 + 1 + 2 + 3 + 4, and the list is never read" );
		report.same ( repeats_count ( program, "summed", code::ir_op::MUL ), 0, "a value that only feeds itself around the loop is gone" );
		report.same ( repeats_count ( program, "faulty", code::ir_op::DIV_S ), 1, "a division that may stop the program stays" );

	}

	back_release ( program );

}

void tests::repeats_tests ( suite& into ) {

	into.add ( "repeated_work_is_done_once", repeated_work_is_done_once );
	into.add ( "repeated_reads_see_every_write", repeated_reads_see_every_write );
	into.add ( "addresses_fold_into_the_access", addresses_fold_into_the_access );
	into.add ( "unread_work_is_left_out", unread_work_is_left_out );

}