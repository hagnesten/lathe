#include "tests/operands_tests/operands_tests.h"
#include "code/compile/back/select/select.h"
#include "tests/repeats_tests/repeats_tests.h"

bool tests::operands_selected ( const back_program& program, const char* name, code::machine_function& made ) {

	code::ir_module& module = program.unit->module;
	stock::writer why;

	return code::select_function ( module, static_cast < int32_t > ( &repeats_function ( program, name ) - module.functions.data ( ) ), made, why );

}

int32_t tests::operands_count ( const back_program& program, const char* name, code::machine_op op ) {

	code::machine_function made;
	int32_t count = 0;

	if ( !operands_selected ( program, name, made ) )
		return -1;

	for ( const code::machine_block& block : made.blocks )
		for ( const code::machine_instruction& one : block.code )
			count += one.op == op ? 1 : 0;

	return count;

}

int32_t tests::operands_loaded ( const back_program& program, const char* name ) {

	code::machine_function made;
	int32_t count = 0;

	if ( !operands_selected ( program, name, made ) )
		return -1;

	for ( const code::machine_block& block : made.blocks )
		for ( const code::machine_instruction& one : block.code )
			count += one.b.kind == code::machine_kind::MEMORY && ( one.op == code::machine_op::MOV || one.op == code::machine_op::MOVZX || one.op == code::machine_op::MOVSS || one.op == code::machine_op::MOVSD ) ? 1 : 0;

	return count;

}

void tests::values_are_read_where_they_are_used ( check& report ) {

	back_program program;

	if ( back_build ( R"(
		extern "C" float scaled ( const float* a, float by ) { return by * a [ 3 ] - 2.5f; }
		extern "C" double moved ( const double* a, double by ) { return ( by + a [ 1 ] ) / 4.0; }
		extern "C" long long widened ( const int* a, long long by ) { return by + a [ 1 ]; }
		extern "C" int summed ( const int* a, int by ) { return ( by + a [ 0 ] ) * a [ 1 ] - a [ 2 ]; }
		extern "C" int over ( const int* a ) { if ( a [ 2 ] > 7 ) return 5; return 3; }
		extern "C" int same ( const unsigned char* a, unsigned char letter ) { if ( letter == a [ 1 ] ) return 1; return 0; }
		extern "C" int above ( const float* a, float level ) { return level > a [ 0 ] ? 1 : 0; }
		extern "C" int below ( const float* a, float level ) { return a [ 0 ] < level ? 1 : 0; }
		extern "C" float real ( const int* a ) { return a [ 1 ]; }
		extern "C" int shared ( const int* a, int by ) { return ( by + a [ 0 ] ) * ( by - a [ 0 ] ); }
	)", program, report ) ) {

		float ( *scaled ) ( const float*, float ) = reinterpret_cast < float ( * ) ( const float*, float ) > ( back_function ( program, "scaled" ) );
		double ( *moved ) ( const double*, double ) = reinterpret_cast < double ( * ) ( const double*, double ) > ( back_function ( program, "moved" ) );
		int64_t ( *widened ) ( const int32_t*, int64_t ) = reinterpret_cast < int64_t ( * ) ( const int32_t*, int64_t ) > ( back_function ( program, "widened" ) );
		int32_t ( *summed ) ( const int32_t*, int32_t ) = reinterpret_cast < int32_t ( * ) ( const int32_t*, int32_t ) > ( back_function ( program, "summed" ) );
		int32_t ( *over ) ( const int32_t* ) = reinterpret_cast < int32_t ( * ) ( const int32_t* ) > ( back_function ( program, "over" ) );
		int32_t ( *same ) ( const char*, uint8_t ) = reinterpret_cast < int32_t ( * ) ( const char*, uint8_t ) > ( back_function ( program, "same" ) );
		int32_t ( *above ) ( const float*, float ) = reinterpret_cast < int32_t ( * ) ( const float*, float ) > ( back_function ( program, "above" ) );
		int32_t ( *below ) ( const float*, float ) = reinterpret_cast < int32_t ( * ) ( const float*, float ) > ( back_function ( program, "below" ) );
		float ( *real ) ( const int32_t* ) = reinterpret_cast < float ( * ) ( const int32_t* ) > ( back_function ( program, "real" ) );
		int32_t ( *shared ) ( const int32_t*, int32_t ) = reinterpret_cast < int32_t ( * ) ( const int32_t*, int32_t ) > ( back_function ( program, "shared" ) );
		const float reals [ 4 ] = { 2.0f, 0.0f, 0.0f, 3.0f };
		const double doubles [ 2 ] = { 0.0, 5.0 };
		const int32_t numbers [ 3 ] = { 4, -6, 8 };

		report.expect ( scaled ( reals, 4.0f ) == 9.5f, "4 * 3 - 2.5" );
		report.expect ( moved ( doubles, 1.0 ) == 1.5, "( 1 + 5 ) / 4" );
		report.expect ( widened ( numbers, 1ll << 40 ) == ( 1ll << 40 ) - 6, "a negative number keeps its sign on the way to 64 bits" );
		report.same ( summed ( numbers, 1 ), -38, "5 * -6 - 8" );
		report.same ( over ( numbers ), 5, "8 is over 7" );
		report.same ( same ( "ab", 'b' ) * 10 + same ( "ab", 'a' ), 10, "only the second letter is the same" );
		report.same ( above ( reals, 3.0f ) * 10 + above ( reals, 2.0f ), 10, "3 is above 2 and 2 is not" );
		report.same ( below ( reals, 3.0f ) * 10 + below ( reals, 2.0f ), 10, "2 is below 3 and not below 2" );
		report.expect ( real ( numbers ) == -6.0f, "-6" );
		report.same ( shared ( numbers, 5 ), 9, "9 * 1" );

		const char* names [ ] = { "scaled", "moved", "widened", "summed", "over", "above", "below", "real" };

		for ( const char* name : names )
			report.same ( operands_loaded ( program, name ), 0, name );

		report.same ( operands_loaded ( program, "shared" ), 1, "a value used twice is read once" );

	}

	back_release ( program );

}

void tests::values_are_read_before_they_change ( check& report ) {

	back_program program;

	if ( back_build ( R"(
		int kept = 3;
		__declspec ( noinline ) void raise ( ) { kept += 10; }
		extern "C" int written ( int* a, int* b, int by ) { int one = *a; *b = 9; return by - one; }
		extern "C" int called ( int by ) { int one = kept; raise ( ); return by - one; }
		extern "C" int tested ( int* a, int* b ) { bool one = *a > 5; *b = 1; if ( one ) return 7; return 2; }
		extern "C" int around ( const int* a, int count ) { int first = a [ 0 ]; int sum = 0; for ( int i = 0; i < count; i++ ) sum += first; return sum; }
		extern "C" int counted ( volatile int* a, int by ) { return by + *a; }
	)", program, report ) ) {

		int32_t ( *written ) ( int32_t*, int32_t*, int32_t ) = reinterpret_cast < int32_t ( * ) ( int32_t*, int32_t*, int32_t ) > ( back_function ( program, "written" ) );
		int32_t ( *called ) ( int32_t ) = reinterpret_cast < int32_t ( * ) ( int32_t ) > ( back_function ( program, "called" ) );
		int32_t ( *tested ) ( int32_t*, int32_t* ) = reinterpret_cast < int32_t ( * ) ( int32_t*, int32_t* ) > ( back_function ( program, "tested" ) );
		int32_t ( *around ) ( const int32_t*, int32_t ) = reinterpret_cast < int32_t ( * ) ( const int32_t*, int32_t ) > ( back_function ( program, "around" ) );
		int32_t value = 4;

		report.same ( written ( &value, &value, 20 ), 16, "the 4 that was there before the write" );
		report.same ( called ( 20 ), 17, "the 3 that was there before the call" );
		value = 8;
		report.same ( tested ( &value, &value ), 7, "8 was over 5 when it was asked" );
		value = 6;
		report.same ( around ( &value, 3 ), 18, "three times 6" );
		report.same ( operands_loaded ( program, "around" ), 1, "a loop does not read again what stands before it" );
		report.same ( operands_loaded ( program, "counted" ), 1, "a volatile read is an instruction of its own" );

	}

	back_release ( program );

}

void tests::addresses_take_two_registers_and_an_offset ( check& report ) {

	back_program program;

	if ( back_build ( R"(
		struct item { int a; int b [ 3 ]; };
		struct table { long long head; item* items; int counts [ 8 ]; };
		extern "C" int field ( const item* a, long long i ) { return a [ i ].b [ 1 ]; }
		extern "C" int inner ( const table* t, long long i ) { return t->counts [ i ]; }
		extern "C" int both ( const table* t, long long i, long long k ) { return t->items [ i ].b [ k ]; }
		extern "C" int far ( const char* a, long long i ) { return a [ 2147483600 + i + 100 ]; }
		struct wide { long long a [ 5 ]; int b; };
		extern "C" void copied ( wide* to, const wide* from ) { *to = *from; }
		extern "C" void cleared ( wide* to ) { *to = wide ( ); }
	)", program, report ) ) {

		int32_t ( *field ) ( const int32_t*, int64_t ) = reinterpret_cast < int32_t ( * ) ( const int32_t*, int64_t ) > ( back_function ( program, "field" ) );
		int32_t ( *inner ) ( const int64_t*, int64_t ) = reinterpret_cast < int32_t ( * ) ( const int64_t*, int64_t ) > ( back_function ( program, "inner" ) );
		int32_t ( *both ) ( const int64_t*, int64_t, int64_t ) = reinterpret_cast < int32_t ( * ) ( const int64_t*, int64_t, int64_t ) > ( back_function ( program, "both" ) );
		int32_t ( *far ) ( const char*, int64_t ) = reinterpret_cast < int32_t ( * ) ( const char*, int64_t ) > ( back_function ( program, "far" ) );
		void ( *copied ) ( int64_t*, const int64_t* ) = reinterpret_cast < void ( * ) ( int64_t*, const int64_t* ) > ( back_function ( program, "copied" ) );
		void ( *cleared ) ( int64_t* ) = reinterpret_cast < void ( * ) ( int64_t* ) > ( back_function ( program, "cleared" ) );
		int32_t items [ 12 ];
		int64_t table [ 6 ] = { 0, reinterpret_cast < int64_t > ( items ), 1, 2, 3, 4 };
		int64_t from [ 6 ] = { 11, 12, 13, 14, 15, 16 };
		int64_t to [ 7 ] = { 0, 0, 0, 0, 0, 0, 77 };

		for ( int32_t i = 0; i < 12; i++ )
			items [ i ] = i * i;

		report.same ( field ( items, 2 ), 100, "the tenth number is 100" );
		report.same ( inner ( table, 4 ), 3, "the fifth count is the lower half of 3" );
		report.same ( both ( table, 1, 2 ), 49, "item 1 starts at 4, its b at 5" );
		report.same ( far ( "abc" - 2147483700ll, 1 ), 98, "an offset over 32 bits is a value of its own" );
		copied ( to, from );
		report.expect ( to [ 0 ] == 11 && to [ 1 ] == 12 && to [ 2 ] == 13 && to [ 3 ] == 14 && to [ 4 ] == 15 && to [ 5 ] == 16 && to [ 6 ] == 77, "48 bytes are copied" );
		cleared ( to );
		report.expect ( to [ 0 ] == 0 && to [ 2 ] == 0 && to [ 4 ] == 0 && to [ 5 ] == 0 && to [ 6 ] == 77, "and cleared" );
		report.same ( operands_count ( program, "copied", code::machine_op::MOVUPS ), 6, "three reads and three writes of 16 bytes" );

		const char* names [ ] = { "field", "inner" };

		for ( const char* name : names )
			report.same ( operands_count ( program, name, code::machine_op::LEA ), 0, name );

		report.same ( operands_count ( program, "both", code::machine_op::LEA ), 1, "three registers are one too many" );

	}

	back_release ( program );

}

void tests::comparisons_are_asked_once ( check& report ) {

	back_program program;

	if ( back_build ( R"(
		extern "C" int neither ( int a, int b ) { bool one = a > 3 || b > 3; if ( !one ) return 7; return 2; }
		extern "C" int not_less ( float a, float b ) { if ( !( a < b ) ) return 7; return 2; }
		extern "C" int marked ( bool* mark, int a, int b ) { *mark = *mark || a != 1 || b != 2; return *mark ? 5 : 6; }
	)", program, report ) ) {

		int32_t ( *neither ) ( int32_t, int32_t ) = reinterpret_cast < int32_t ( * ) ( int32_t, int32_t ) > ( back_function ( program, "neither" ) );
		int32_t ( *not_less ) ( float, float ) = reinterpret_cast < int32_t ( * ) ( float, float ) > ( back_function ( program, "not_less" ) );
		int32_t ( *marked ) ( bool*, int32_t, int32_t ) = reinterpret_cast < int32_t ( * ) ( bool*, int32_t, int32_t ) > ( back_function ( program, "marked" ) );
		bool mark = false;

		report.same ( operands_count ( program, "neither", code::machine_op::SETCC ) + operands_count ( program, "neither", code::machine_op::TEST ), 0, "each comparison leads straight to its answer" );
		report.same ( neither ( 1, 2 ) * 100 + neither ( 4, 0 ) * 10 + neither ( 0, 4 ), 722, "only two small numbers are neither" );
		report.same ( not_less ( 1.0f, 2.0f ) * 100 + not_less ( 2.0f, 1.0f ) * 10 + not_less ( __builtin_nanf ( "" ), 1.0f ), 277, "1 is less, 2 is not, and nothing is less than 1 when it is no number" );
		report.same ( marked ( &mark, 1, 2 ) * 10 + ( mark ? 1 : 0 ), 60, "nothing changed" );
		report.same ( marked ( &mark, 1, 3 ) * 10 + ( mark ? 1 : 0 ), 51, "the second changed" );
		report.same ( marked ( &mark, 1, 2 ) * 10 + ( mark ? 1 : 0 ), 51, "and the mark stays" );
		report.same ( operands_count ( program, "not_less", code::machine_op::SETCC ), 0, "the branch reads the flags" );
		report.same ( operands_count ( program, "marked", code::machine_op::SETCC ), 1, "only the last answer is worked out, the others are known where they lead" );

	}

	back_release ( program );

}

void tests::operands_tests ( suite& into ) {

	into.add ( "values_are_read_where_they_are_used", values_are_read_where_they_are_used );
	into.add ( "values_are_read_before_they_change", values_are_read_before_they_change );
	into.add ( "addresses_take_two_registers_and_an_offset", addresses_take_two_registers_and_an_offset );
	into.add ( "comparisons_are_asked_once", comparisons_are_asked_once );

}