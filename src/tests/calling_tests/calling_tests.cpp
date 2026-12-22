#include "tests/calling_tests/calling_tests.h"

#define CALLING_CLASSES \
	"struct floats { float x, y, z; };\n" \
	"struct mixed { double real; int whole; };\n" \
	"struct turned { int whole; double real; };\n" \
	"struct big { long long a, b, c; };\n" \
	"struct tall { long long a; short b; signed char c; };\n" \
	"struct bytes { signed char all [ 5 ]; };\n"

tests::calling_counted::calling_counted ( int32_t* counter, int32_t given ) : alive ( counter ), value ( given ) {

	( *alive )++;

}

tests::calling_counted::calling_counted ( const calling_counted& other ) : alive ( other.alive ), value ( other.value ) {

	( *alive )++;

}

tests::calling_counted::~calling_counted ( ) {

	( *alive )--;

}

tests::calling_floats tests::calling_step ( calling_floats given ) {

	return { given.y, given.z, given.x + 1.0f };

}

tests::calling_mixed tests::calling_step ( calling_mixed given ) {

	return { given.whole + 0.5, static_cast < int32_t > ( given.real ) };

}

tests::calling_turned tests::calling_step ( calling_turned given ) {

	return { static_cast < int32_t > ( given.real ), given.whole + 0.5 };

}

tests::calling_big tests::calling_step ( calling_big given ) {

	return { given.b, given.c, given.a + 1 };

}

tests::calling_tall tests::calling_step ( calling_tall given ) {

	return { given.b, given.c, static_cast < int8_t > ( given.a + 1 ) };

}

tests::calling_bytes tests::calling_step ( calling_bytes given ) {

	return { { given.all [ 1 ], given.all [ 2 ], given.all [ 3 ], given.all [ 4 ], static_cast < int8_t > ( given.all [ 0 ] - 9 ) } };

}

__int128 tests::calling_step ( __int128 given ) {

	return given * 3 + 1;

}

int64_t tests::calling_crowded ( int32_t a, calling_mixed b, calling_big c, calling_floats d, calling_tall e, calling_bytes f, calling_turned g, int16_t h, int8_t i, calling_big j, double k, calling_mixed l, int32_t m ) {

	double reals = b.real * 2 + d.x * 7 + d.y * 8 + d.z * 9 + g.real * 19 + k * 25 + l.real * 26;
	int64_t bytes = f.all [ 0 ] * 13 + f.all [ 1 ] * 14 + f.all [ 2 ] * 15 + f.all [ 3 ] * 16 + f.all [ 4 ] * 17;
	int64_t classes = c.a * 4 + c.b * 5 + c.c * 6 + e.a * 10 + e.b * 11 + e.c * 12 + j.a * 22 + j.b * 23 + j.c * 24;

	return a + b.whole * 3 + g.whole * 18 + h * 20 + i * 21 + l.whole * 27 + m * 28 + bytes + classes + static_cast < int64_t > ( reals );

}

double tests::calling_rest ( int32_t count, const char* kinds, ... ) {

	__builtin_va_list given;
	double total = 0;

	__builtin_va_start ( given, kinds );

	for ( int32_t i = 0; i < count; i++ ) {

		double value = 0;

		if ( kinds [ i ] == 'i' ) {

			value = __builtin_va_arg ( given, int32_t );

		} else if ( kinds [ i ] == 'd' ) {

			value = __builtin_va_arg ( given, double );

		} else if ( kinds [ i ] == 'm' ) {

			calling_mixed one = __builtin_va_arg ( given, calling_mixed );

			value = one.real + one.whole;

		} else {

			calling_big one = __builtin_va_arg ( given, calling_big );

			value = static_cast < double > ( one.a + one.b + one.c );

		}

		total += value * ( i + 1 );

	}

	__builtin_va_end ( given );

	return total;

}

int32_t tests::calling_count ( calling_counted one, int32_t times ) {

	return one.value * times + *one.alive;

}

void* tests::calling_find ( const back_program& program, const char* name ) {

	stock::text wanted = stock::writer ( ).add ( name ).letter ( '(' ).take ( );

	for ( const code::ir_symbol& one : program.unit->module.symbols )
		if ( one.shown.starts ( wanted.get ( ) ) )
			return back_function ( program, one.shown.get ( ) );

	return nullptr;

}

void tests::classes_travel_between_both_compilers ( check& report ) {

	const char* letters = CALLING_CLASSES
		"#define RELAY( type ) type relay_##type ( type ( *step ) ( type ), type given ) { return step ( step ( given ) ); }\n"
		"using wide = __int128;\n"
		"RELAY ( floats ) RELAY ( mixed ) RELAY ( turned ) RELAY ( big ) RELAY ( tall ) RELAY ( bytes ) RELAY ( wide )\n"
		"constexpr auto late ( int a, int b, int c, int d, int e, int f, mixed g ) { return big { a + b * 2 + c * 3, d * 4 + e * 5 + f * 6, g.whole + static_cast < long long > ( g.real ) }; }\n"
		"static_assert ( late ( 1, 2, 3, 4, 5, 6, { 7, 8 } ).b == 77 );\n"
		"auto* kept = late;\n"
		"wide split ( long long a, long long b, long long c, long long d, long long e, wide f, long long g ) { return a + b * 2 + c * 3 + d * 4 + e * 5 + f * 6 + g * 7; }\n";
	back_program program;

	if ( back_build ( letters, program, report ) ) {

		auto relay = [ & ] ( const char* name, auto given ) {

			using type = decltype ( given );
			using relayed = type ( * ) ( type ( * ) ( type ), type );

			relayed run = reinterpret_cast < relayed > ( calling_find ( program, name ) );

			return run ( calling_step, given );

		};

		using late_shape = calling_big ( * ) ( int32_t, int32_t, int32_t, int32_t, int32_t, int32_t, calling_mixed );
		using split_shape = __int128 ( * ) ( int64_t, int64_t, int64_t, int64_t, int64_t, __int128, int64_t );

		calling_floats floats = relay ( "relay_floats", calling_floats { 1, 2, 3 } );
		calling_mixed mixed = relay ( "relay_mixed", calling_mixed { 7.25, 40 } );
		calling_turned turned = relay ( "relay_turned", calling_turned { 40, 7.25 } );
		calling_big big = relay ( "relay_big", calling_big { 1ll << 40, 2, 3 } );
		calling_tall tall = relay ( "relay_tall", calling_tall { 9, -300, 5 } );
		calling_bytes bytes = relay ( "relay_bytes", calling_bytes { { 1, 2, 3, 4, 5 } } );
		__int128 wide = relay ( "relay_wide", static_cast < __int128 > ( 5 ) << 70 );
		calling_big late = reinterpret_cast < late_shape > ( calling_find ( program, "late" ) ) ( 1, 2, 3, 4, 5, 6, { 7, 8 } );
		__int128 split = reinterpret_cast < split_shape > ( calling_find ( program, "split" ) ) ( 1, 2, 3, 4, 5, static_cast < __int128 > ( 1 ) << 80, 7 );

		report.expect ( floats.x == 3 && floats.y == 2 && floats.z == 3, "three floats" );
		report.expect ( mixed.real == 7.5 && mixed.whole == 40, "a double before an int" );
		report.expect ( turned.whole == 40 && turned.real == 7.5, "an int before a double" );
		report.expect ( big.a == 3 && big.b == ( 1ll << 40 ) + 1 && big.c == 3, "a class of 24 bytes" );
		report.expect ( tall.a == 5 && tall.b == 10 && tall.c == -43, "integers of three sizes" );
		report.expect ( bytes.all [ 0 ] == 3 && bytes.all [ 1 ] == 4 && bytes.all [ 2 ] == 5 && bytes.all [ 3 ] == -8 && bytes.all [ 4 ] == -7, "a class of five bytes" );
		report.expect ( wide == ( static_cast < __int128 > ( 45 ) << 70 ) + 4, "an integer of 128 bits" );
		report.expect ( late.a == 14 && late.b == 77 && late.c == 15, "a result type found after the parameters were placed" );
		report.expect ( split == ( static_cast < __int128 > ( 6 ) << 80 ) + 104, "an integer of 128 bits that does not fit the registers left over" );

	}

	back_release ( program );

}

void tests::crowded_calls_agree_between_both_compilers ( check& report ) {

	const char* letters = CALLING_CLASSES
		"constexpr long long crowded ( int a, mixed b, big c, floats d, tall e, bytes f, turned g, short h, signed char i, big j, double k, mixed l, int m ) {\n"
		"	double reals = b.real * 2 + d.x * 7 + d.y * 8 + d.z * 9 + g.real * 19 + k * 25 + l.real * 26;\n"
		"	long long bytes = f.all [ 0 ] * 13 + f.all [ 1 ] * 14 + f.all [ 2 ] * 15 + f.all [ 3 ] * 16 + f.all [ 4 ] * 17;\n"
		"	long long classes = c.a * 4 + c.b * 5 + c.c * 6 + e.a * 10 + e.b * 11 + e.c * 12 + j.a * 22 + j.b * 23 + j.c * 24;\n"
		"	return a + b.whole * 3 + g.whole * 18 + h * 20 + i * 21 + l.whole * 27 + m * 28 + bytes + classes + static_cast < long long > ( reals );\n"
		"}\n"
		"static_assert ( crowded ( 1, { 2, 3 }, { 4, 5, 6 }, { 7, 8, 9 }, { 10, 11, 12 }, { { 1, 2, 3, 4, 5 } }, { 13, 14 }, -15, -16, { 17, 18, 19 }, 20, { 21, 22 }, 23 ) == 4277 );\n"
		"long long given ( decltype ( &crowded ) other ) { return other ( 1, { 2, 3 }, { 4, 5, 6 }, { 7, 8, 9 }, { 10, 11, 12 }, { { 1, 2, 3, 4, 5 } }, { 13, 14 }, -15, -16, { 17, 18, 19 }, 20, { 21, 22 }, 23 ); }\n"
		"decltype ( &crowded ) taken ( ) { return crowded; }\n";
	back_program program;

	if ( back_build ( letters, program, report ) ) {

		calling_crowd taken = reinterpret_cast < calling_crowd ( * ) ( ) > ( calling_find ( program, "taken" ) ) ( );
		int64_t answer = taken ( 1, { 2, 3 }, { 4, 5, 6 }, { 7, 8, 9 }, { 10, 11, 12 }, { { 1, 2, 3, 4, 5 } }, { 13, 14 }, -15, -16, { 17, 18, 19 }, 20, { 21, 22 }, 23 );

		report.same ( answer, 4277, "thirteen arguments arrive" );

		report.same ( reinterpret_cast < int64_t ( * ) ( calling_crowd ) > ( calling_find ( program, "given" ) ) ( calling_crowded ), 4277, "and leave" );

	}

	back_release ( program );

}

void tests::variable_arguments_travel_between_both_compilers ( check& report ) {

	const char* letters = CALLING_CLASSES
		"double sum ( int count, const char* kinds, ... ) {\n"
		"	__builtin_va_list given;\n"
		"	double total = 0;\n"
		"	__builtin_va_start ( given, kinds );\n"
		"	for ( int i = 0; i < count; i++ ) {\n"
		"		double value = 0;\n"
		"		if ( kinds [ i ] == 'i' ) value = __builtin_va_arg ( given, int );\n"
		"		else if ( kinds [ i ] == 'd' ) value = __builtin_va_arg ( given, double );\n"
		"		else if ( kinds [ i ] == 'm' ) { mixed one = __builtin_va_arg ( given, mixed ); value = one.real + one.whole; }\n"
		"		else { big one = __builtin_va_arg ( given, big ); value = one.a + one.b + one.c; }\n"
		"		total += value * ( i + 1 );\n"
		"	}\n"
		"	__builtin_va_end ( given );\n"
		"	return total;\n"
		"}\n"
		"double given ( double ( *other ) ( int, const char*, ... ) ) {\n"
		"	return other ( 17, \"imdbdddddddiiiiim\", 1, mixed { 2, 3 }, 4.0, big { 5, 6, 7 }, 1.0, 2.0, 3.0, 4.0, 5.0, 6.0, 7.0f, 1, 2, 3, 4, 5, mixed { 8, 9 } );\n"
		"}\n";
	back_program program;

	if ( back_build ( letters, program, report ) ) {

		using summed = double ( * ) ( int32_t, const char*, ... );

		summed sum = reinterpret_cast < summed > ( calling_find ( program, "sum" ) );
		double taken = sum ( 17, "imdbdddddddiiiiim", 1, calling_mixed { 2, 3 }, 4.0, calling_big { 5, 6, 7 }, 1.0, 2.0, 3.0, 4.0, 5.0, 6.0, 7.0, 1, 2, 3, 4, 5, calling_mixed { 8, 9 } );

		report.same ( static_cast < int64_t > ( taken ), 856, "seventeen arguments after the named ones arrive" );

		report.same ( static_cast < int64_t > ( reinterpret_cast < double ( * ) ( summed ) > ( calling_find ( program, "given" ) ) ( calling_rest ) ), 856, "and leave" );

	}

	back_release ( program );

}

void tests::returned_classes_leave_their_neighbors_alone ( check& report ) {

	const char* letters = CALLING_CLASSES
		"#define READ int a = from [ 0 ], b = from [ 1 ], c = from [ 2 ], d = from [ 3 ], e = from [ 4 ], f = from [ 5 ], g = from [ 6 ], h = from [ 7 ], i = from [ 8 ], j = from [ 9 ]\n"
		"#define SUM ( a + b + c + d + e + f + g + h + i + j )\n"
		"int plain ( floats ( *other ) ( floats ), const volatile int* from ) {\n"
		"	READ;\n"
		"	floats sent = { 1, 2, 3 };\n"
		"	floats got = other ( sent );\n"
		"	return SUM + ( int ) got.z * 100;\n"
		"}\n"
		"int shifted ( floats ( *other ) ( floats ), const volatile int* from ) {\n"
		"	volatile int before = 1;\n"
		"	READ;\n"
		"	floats got, sent = { 1, 2, 3 };\n"
		"	got = other ( sent );\n"
		"	return before + SUM + ( int ) got.z * 100;\n"
		"}\n";
	const int32_t from [ 10 ] = { 1, 2, 3, 4, 5, 6, 7, 8, 9, 10 };
	back_program program;

	if ( back_build ( letters, program, report ) ) {

		using around = int32_t ( * ) ( calling_floats ( * ) ( calling_floats ), const int32_t* );

		report.same ( reinterpret_cast < around > ( calling_find ( program, "plain" ) ) ( calling_step, from ), 255, "twelve bytes returned in two registers write only their own room" );
		report.same ( reinterpret_cast < around > ( calling_find ( program, "shifted" ) ) ( calling_step, from ), 256, "also when the values kept across the call start right after them" );

	}

	back_release ( program );

}

void tests::counted_classes_are_destroyed_once ( check& report ) {

	const char* letters =
		"struct counted {\n"
		"	int* alive;\n"
		"	int value;\n"
		"	counted ( int* counter, int given ) : alive ( counter ), value ( given ) { ( *alive )++; }\n"
		"	counted ( const counted& other ) : alive ( other.alive ), value ( other.value ) { ( *alive )++; }\n"
		"	~counted ( ) { ( *alive )--; }\n"
		"};\n"
		"int count ( counted one, int times ) { return one.value * times + *one.alive; }\n"
		"int unnamed ( counted, int times ) { return times; }\n"
		"counted made ( int* alive, int value ) { return counted ( alive, value ); }\n"
		"int through ( int ( *other ) ( counted, int ), int* alive ) { counted one ( alive, 5 ); int got = other ( one, 3 ); return got * 10 + *alive; }\n";
	back_program program;

	if ( back_build ( letters, program, report ) ) {

		using counting = int32_t ( * ) ( calling_counted, int32_t );

		counting count = reinterpret_cast < counting > ( calling_find ( program, "count" ) );
		int32_t alive = 0;

		{

			calling_counted one = reinterpret_cast < calling_counted ( * ) ( int32_t*, int32_t ) > ( calling_find ( program, "made" ) ) ( &alive, 5 );

			report.same ( alive, 1, "a returned object is made in place" );
			report.same ( count ( one, 3 ), 17, "the copy is alive during the call" );
			report.same ( alive, 1, "and gone after it" );

		}

		report.same ( reinterpret_cast < int32_t ( * ) ( counting, int32_t* ) > ( calling_find ( program, "through" ) ) ( reinterpret_cast < counting > ( calling_find ( program, "unnamed" ) ), &alive ), 31, "[expr.call] a parameter without a name is destroyed too" );
		report.same ( reinterpret_cast < int32_t ( * ) ( counting, int32_t* ) > ( calling_find ( program, "through" ) ) ( calling_count, &alive ), 171, "the same when the engine's compiler made the function called" );
		report.same ( alive, 0, "every object is destroyed" );

	}

	back_release ( program );

}

void tests::type_sizes_follow_the_system ( check& report ) {

	const char* letters =
		"int sizes ( ) { return sizeof ( long ) * 100 + sizeof ( wchar_t ) * 10 + ( wchar_t ( -1 ) < wchar_t ( 0 ) ); }\n"
		"int suffix ( ) { return sizeof ( 1l ) * 100 + sizeof ( 4000000000 ) * 10 + sizeof ( sizeof ( int ) ); }\n"
		"unsigned long largest ( ) { return ~0ul; }\n";
	back_program program;

	if ( back_build ( letters, program, report ) ) {

		int32_t sizes = static_cast < int32_t > ( sizeof ( long ) * 100 + sizeof ( wchar_t ) * 10 + ( static_cast < wchar_t > ( -1 ) < static_cast < wchar_t > ( 0 ) ? 1 : 0 ) );

		report.same ( reinterpret_cast < int32_t ( * ) ( ) > ( calling_find ( program, "sizes" ) ) ( ), sizes, "long and wchar_t" );
		report.same ( reinterpret_cast < int32_t ( * ) ( ) > ( calling_find ( program, "suffix" ) ) ( ), static_cast < int32_t > ( sizeof ( long ) * 100 + 88 ), "literals and sizeof" );
		report.expect ( reinterpret_cast < unsigned long ( * ) ( ) > ( calling_find ( program, "largest" ) ) ( ) == ~0ul, "the largest unsigned long" );

	}

	back_release ( program );

}

void tests::calling_tests ( suite& into ) {

	into.add ( "classes_travel_between_both_compilers", classes_travel_between_both_compilers );
	into.add ( "crowded_calls_agree_between_both_compilers", crowded_calls_agree_between_both_compilers );
	into.add ( "variable_arguments_travel_between_both_compilers", variable_arguments_travel_between_both_compilers );
	into.add ( "returned_classes_leave_their_neighbors_alone", returned_classes_leave_their_neighbors_alone );
	into.add ( "counted_classes_are_destroyed_once", counted_classes_are_destroyed_once );
	into.add ( "type_sizes_follow_the_system", type_sizes_follow_the_system );

}