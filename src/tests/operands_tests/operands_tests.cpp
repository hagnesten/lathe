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

void tests::numbers_are_told_from_none_in_one_jump ( check& report ) {

	back_program program;

	if ( back_build ( R"(
		extern "C" float kept ( float a, float b ) { if ( a != a ) return b * 2; return a + b; }
		extern "C" int is_number ( double a ) { return a == a; }
		extern "C" int alike ( float a, float b ) { if ( a == b ) return 5; return 6; }
	)", program, report ) ) {

		float ( *kept ) ( float, float ) = reinterpret_cast < float ( * ) ( float, float ) > ( back_function ( program, "kept" ) );
		int32_t ( *is_number ) ( double ) = reinterpret_cast < int32_t ( * ) ( double ) > ( back_function ( program, "is_number" ) );
		int32_t ( *alike ) ( float, float ) = reinterpret_cast < int32_t ( * ) ( float, float ) > ( back_function ( program, "alike" ) );
		float none = __builtin_nanf ( "" );

		report.expect ( kept ( none, 3.0f ) == 6.0f && kept ( 1.0f, 3.0f ) == 4.0f && kept ( 0.0f, 3.0f ) == 3.0f, "3 * 2, 1 + 3 and 0 + 3" );
		report.same ( is_number ( 0.0 ) * 10 + is_number ( __builtin_nan ( "" ) ), 10, "0 is a number" );
		report.same ( alike ( none, none ) * 100 + alike ( 2.0f, 2.0f ) * 10 + alike ( 1.0f, 2.0f ), 656, "two that are no numbers are not alike" );
		report.same ( operands_count ( program, "kept", code::machine_op::JCC ), 1, "one jump tells" );
		report.same ( operands_count ( program, "is_number", code::machine_op::SETCC ), 1, "or one flag" );
		report.same ( operands_count ( program, "alike", code::machine_op::JCC ), 2, "two values need two" );

	}

	back_release ( program );

}

void tests::small_numbers_are_compared_as_they_are ( check& report ) {

	back_program program;

	if ( back_build ( R"(
		__declspec ( noinline ) signed char low ( int a ) { return static_cast < signed char > ( a ); }
		extern "C" bool alike ( const unsigned char* a, const unsigned char* b ) { return *a == *b; }
		extern "C" bool full ( const unsigned char* a ) { return *a == 255; }
		extern "C" bool never ( const signed char* a ) { return *a == 255; }
		extern "C" bool mixed ( const signed char* a, const unsigned char* b ) { return *a == *b; }
		extern "C" bool below ( const signed char* a ) { return *a != -1; }
		extern "C" int zero ( int a ) { return low ( a ) ? 3 : 4; }
		extern "C" float real ( int a ) { return low ( a ); }
		extern "C" int chosen ( int a ) { switch ( low ( a ) ) { case -2: return 1; case 126: return 2; } return 3; }
		extern "C" int passed ( int a ) { return low ( low ( a ) ) * 2; }
	)", program, report ) ) {

		using two_places = bool ( * ) ( const void*, const void* );
		using one_place = bool ( * ) ( const void* );
		using one_int = int32_t ( * ) ( int32_t );

		const uint8_t values [ 3 ] = { 255, 255, 254 };
		two_places alike = reinterpret_cast < two_places > ( back_function ( program, "alike" ) );
		two_places mixed = reinterpret_cast < two_places > ( back_function ( program, "mixed" ) );
		one_place full = reinterpret_cast < one_place > ( back_function ( program, "full" ) );
		one_place never = reinterpret_cast < one_place > ( back_function ( program, "never" ) );
		one_place below = reinterpret_cast < one_place > ( back_function ( program, "below" ) );
		one_int zero = reinterpret_cast < one_int > ( back_function ( program, "zero" ) );
		one_int chosen = reinterpret_cast < one_int > ( back_function ( program, "chosen" ) );
		one_int passed = reinterpret_cast < one_int > ( back_function ( program, "passed" ) );
		float ( *real ) ( int32_t ) = reinterpret_cast < float ( * ) ( int32_t ) > ( back_function ( program, "real" ) );

		report.expect ( alike ( values, values + 1 ) && !alike ( values, values + 2 ), "255 and 255, not 255 and 254" );
		report.expect ( full ( values ) && !full ( values + 2 ), "255 without a sign is 255" );
		report.expect ( !never ( values ) && !mixed ( values, values ), "with one it is -1, which is not 255" );
		report.expect ( !below ( values ) && below ( values + 2 ), "but is -1" );
		report.same ( zero ( 0x7F00 ) * 10 + zero ( 0x7F01 ), 43, "only the lowest byte of a result counts" );
		report.expect ( real ( 0x1FE ) == -2.0f, "0xFE is -2" );
		report.same ( chosen ( 0x1FE ) * 100 + chosen ( 0x17E ) * 10 + chosen ( 0x100 ), 123, "-2, 126 and 0" );
		report.same ( passed ( 0x1FE ), -4, "-2 twice" );

		const char* names [ ] = { "alike", "full", "below", "zero" };

		for ( const char* name : names )
			report.same ( operands_count ( program, name, code::machine_op::MOVSX ), 0, name );

		report.same ( operands_count ( program, "full", code::machine_op::MOVZX ), 0, "the byte is compared where it is" );

	}

	back_release ( program );

}

void tests::shared_addresses_are_worked_out_once ( check& report ) {

	back_program program;

	if ( back_build ( R"(
		extern "C" int raised ( int* a, long long i, int least ) { int* at = a + i; if ( *at < least ) { a [ 0 ]++; *at = least; } return *at; }
		extern "C" long long placed ( char* a, long long i ) { return reinterpret_cast < long long > ( a + i * 8 ); }
	)", program, report ) ) {

		int32_t ( *raised ) ( int32_t*, int64_t, int32_t ) = reinterpret_cast < int32_t ( * ) ( int32_t*, int64_t, int32_t ) > ( back_function ( program, "raised" ) );
		int64_t ( *placed ) ( int64_t, int64_t ) = reinterpret_cast < int64_t ( * ) ( int64_t, int64_t ) > ( back_function ( program, "placed" ) );
		int32_t values [ 3 ] = { 0, 4, 9 };

		report.same ( raised ( values, 1, 6 ) * 10 + raised ( values, 2, 6 ), 69, "4 is raised to 6 and 9 stays" );
		report.expect ( values [ 0 ] == 1 && values [ 1 ] == 6 && values [ 2 ] == 9, "one of them was raised" );
		report.same ( placed ( 1000, -3 ), 976, "1000 - 24" );
		report.same ( operands_count ( program, "raised", code::machine_op::LEA ), 1, "the address is made once" );
		report.same ( operands_count ( program, "raised", code::machine_op::SHL ) + operands_count ( program, "placed", code::machine_op::SHL ), 0, "with the size of an element in the same instruction" );

	}

	back_release ( program );

}

void tests::numbers_change_where_they_are_kept ( check& report ) {

	back_program program;

	if ( back_build ( R"(
		struct state { int first; int counts [ 4 ]; long long total; };
		extern "C" void counted ( state* s ) { s->total++; }
		extern "C" void lowered ( state* s, long long i, int by ) { s->counts [ i ] -= by; }
		extern "C" void turned ( state* s, int by ) { s->first = by ^ s->first; }
		extern "C" void crossed ( int* a, const int* b ) { *a += *b; }
		extern "C" void between ( int* a, int* b ) { int seen = *a; *b = 5; *a = seen + 1; }
		extern "C" int after ( int* a ) { int seen = *a + 1; *a = seen; return seen; }
		extern "C" void small ( short* a ) { *a += 1; }
		extern "C" void scaled ( state* s, long long i ) { s->total += i * 8; }
		extern "C" void scaled_first ( state* s, long long i ) { s->total = i * 8 + s->total; }
	)", program, report ) ) {

		void ( *counted ) ( int32_t* ) = reinterpret_cast < void ( * ) ( int32_t* ) > ( back_function ( program, "counted" ) );
		void ( *lowered ) ( int32_t*, int64_t, int32_t ) = reinterpret_cast < void ( * ) ( int32_t*, int64_t, int32_t ) > ( back_function ( program, "lowered" ) );
		void ( *turned ) ( int32_t*, int32_t ) = reinterpret_cast < void ( * ) ( int32_t*, int32_t ) > ( back_function ( program, "turned" ) );
		void ( *crossed ) ( int32_t*, const int32_t* ) = reinterpret_cast < void ( * ) ( int32_t*, const int32_t* ) > ( back_function ( program, "crossed" ) );
		void ( *between ) ( int32_t*, int32_t* ) = reinterpret_cast < void ( * ) ( int32_t*, int32_t* ) > ( back_function ( program, "between" ) );
		int32_t ( *after ) ( int32_t* ) = reinterpret_cast < int32_t ( * ) ( int32_t* ) > ( back_function ( program, "after" ) );
		void ( *small ) ( int16_t* ) = reinterpret_cast < void ( * ) ( int16_t* ) > ( back_function ( program, "small" ) );
		void ( *scaled ) ( int32_t*, int64_t ) = reinterpret_cast < void ( * ) ( int32_t*, int64_t ) > ( back_function ( program, "scaled" ) );
		void ( *scaled_first ) ( int32_t*, int64_t ) = reinterpret_cast < void ( * ) ( int32_t*, int64_t ) > ( back_function ( program, "scaled_first" ) );
		alignas ( 8 ) int32_t state [ 8 ] = { 6, 1, 2, 3, 4, 0, -1, 0 };
		int16_t shorts [ 2 ] = { -1, 9 };

		counted ( state );
		report.expect ( state [ 6 ] == 0 && state [ 7 ] == 1, "the carry goes into the upper half" );
		lowered ( state, 2, 5 );
		report.same ( state [ 3 ], -2, "3 - 5" );
		turned ( state, 3 );
		report.same ( state [ 0 ], 5, "6 and 3 differ in 4 and 1" );
		crossed ( state, state + 4 );
		report.same ( state [ 0 ], 9, "5 + 4" );
		between ( state, state );
		report.same ( state [ 0 ], 10, "the 9 was read before the 5 was written" );
		report.same ( after ( state ) + state [ 0 ], 22, "11 is written and given back" );
		small ( shorts );
		report.expect ( shorts [ 0 ] == 0 && shorts [ 1 ] == 9, "the number beside a short one is left alone" );
		scaled ( state, 3 );
		report.same ( state [ 6 ], 24, "0 + 3 * 8" );
		scaled_first ( state, 2 );
		report.same ( state [ 6 ], 40, "2 * 8 + 24" );

		const char* names [ ] = { "counted", "lowered", "turned" };

		for ( const char* name : names )
			report.same ( operands_count ( program, name, code::machine_op::MOV ), 0, name );

	}

	back_release ( program );

}

void tests::operands_tests ( suite& into ) {

	into.add ( "values_are_read_where_they_are_used", values_are_read_where_they_are_used );
	into.add ( "values_are_read_before_they_change", values_are_read_before_they_change );
	into.add ( "addresses_take_two_registers_and_an_offset", addresses_take_two_registers_and_an_offset );
	into.add ( "comparisons_are_asked_once", comparisons_are_asked_once );
	into.add ( "numbers_are_told_from_none_in_one_jump", numbers_are_told_from_none_in_one_jump );
	into.add ( "small_numbers_are_compared_as_they_are", small_numbers_are_compared_as_they_are );
	into.add ( "shared_addresses_are_worked_out_once", shared_addresses_are_worked_out_once );
	into.add ( "numbers_change_where_they_are_kept", numbers_change_where_they_are_kept );

}