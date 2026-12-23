#include "tests/random_program_tests/random_program_tests.h"
#include "tests/compile_back_tests/compile_back_tests.h"
#include "stock/memory/bytes/bytes.h"

void tests::random_class ( random_program& p, int32_t index ) {

	const char* kinds [ 8 ] = { "signed char", "short", "int", "long long", "unsigned char", "unsigned", "float", "double" };
	int32_t count = stock::random_range ( p.from, 1, 5 );

	p.text.add ( "struct c" ).number ( index ).add ( " { " );

	for ( int32_t i = 0; i < count; i++ ) {

		random_field one;

		one.kind = stock::random_range ( p.from, 0, 7 );
		one.held = index > 0 && stock::random_below ( p.from, 4 ) == 0 ? stock::random_range ( p.from, 0, index - 1 ) : -1;
		one.count = stock::random_below ( p.from, 5 ) == 0 ? 3 : 0;

		if ( one.held >= 0 )
			p.text.letter ( 'c' ).number ( one.held );
		else
			p.text.add ( kinds [ one.kind ] );

		p.text.add ( " f" ).number ( i );

		if ( one.count > 0 )
			p.text.add ( " [ 3 ]" );

		p.text.add ( "; " );
		p.classes [ index ].push ( one );

	}

	p.text.add ( "};\n" );

}

void tests::random_fold ( random_program& p, int32_t index ) {

	p.text.add ( "inline u fold ( const c" ).number ( index ).add ( "& one ) { u all = 7;" );

	for ( int32_t i = 0; i < p.classes [ index ].count ( ); i++ ) {

		const random_field& field = p.classes [ index ] [ i ];

		for ( int32_t k = 0; k < ( field.count > 0 ? field.count : 1 ); k++ ) {

			p.text.add ( " all = all * 31 + " ).add ( field.held >= 0 ? "fold ( one.f" : "bits ( one.f" ).number ( i );

			if ( field.count > 0 )
				p.text.add ( " [ " ).number ( k ).add ( " ]" );

			p.text.add ( " );" );

		}

	}

	p.text.add ( " return all; }\n" );

}

int32_t tests::random_place ( random_program& p, int32_t depth ) {

	int32_t object = stock::random_range ( p.from, 0, RANDOM_PROGRAM_OBJECTS - 1 );
	int32_t index = p.objects [ object ];
	int32_t kind = 0;

	p.text.letter ( 'o' ).number ( object );

	while ( index >= 0 ) {

		int32_t at = stock::random_range ( p.from, 0, p.classes [ index ].count ( ) - 1 );
		const random_field& field = p.classes [ index ] [ at ];

		p.text.add ( ".f" ).number ( at );

		if ( field.count > 0 && depth > 0 && stock::random_below ( p.from, 2 ) == 0 ) {

			p.text.add ( " [ " );
			random_value ( p, depth - 1 );
			p.text.add ( " % 3 ]" );

		} else if ( field.count > 0 )
			p.text.add ( " [ " ).number ( stock::random_range ( p.from, 0, 2 ) ).add ( " ]" );

		kind = field.kind;
		index = field.held;

	}

	return kind;

}

int32_t tests::random_object ( random_program& p, int32_t wanted ) {

	int32_t first = stock::random_range ( p.from, 0, RANDOM_PROGRAM_OBJECTS - 1 );

	for ( int32_t i = 0; i < RANDOM_PROGRAM_OBJECTS; i++ )
		if ( p.objects [ ( first + i ) % RANDOM_PROGRAM_OBJECTS ] == wanted )
			return ( first + i ) % RANDOM_PROGRAM_OBJECTS;

	return -1;

}

void tests::random_value ( random_program& p, int32_t depth ) {

	const char* operators [ 8 ] = { " + ", " - ", " * ", " & ", " | ", " ^ ", " / ", " % " };
	const char* narrow [ 6 ] = { "signed char", "short", "int", "unsigned char", "unsigned short", "unsigned" };
	const char* compares [ 6 ] = { " < ", " > ", " == ", " != ", " <= ", " >= " };
	uint32_t choice = stock::random_below ( p.from, depth > 0 ? 10 : 4 );

	if ( choice == 0 )
		p.text.number ( stock::random_range ( p.from, 0, 300 ) ).add ( "ull" );
	else if ( choice == 1 )
		p.text.letter ( 'n' ).number ( stock::random_range ( p.from, 0, RANDOM_PROGRAM_NUMBERS - 1 ) );
	else if ( choice == 2 && p.loops > 0 )
		p.text.letter ( 'i' ).number ( stock::random_range ( p.from, 0, p.loops - 1 ) );
	else if ( choice <= 3 ) {

		p.text.add ( "bits ( " );
		random_place ( p, depth );
		p.text.add ( " )" );

	} else if ( choice <= 6 ) {

		uint32_t sign = stock::random_below ( p.from, 8 );

		p.text.add ( "( " );
		random_value ( p, depth - 1 );
		p.text.add ( operators [ sign ] );

		if ( sign >= 6 )
			p.text.add ( "( " );

		random_value ( p, depth - 1 );
		p.text.add ( sign >= 6 ? " | 1 ) )" : " )" );

	} else if ( choice == 7 ) {

		p.text.add ( "( " );
		random_value ( p, depth - 1 );
		p.text.add ( stock::random_below ( p.from, 2 ) == 0 ? " << ( " : " >> ( " );
		random_value ( p, depth - 1 );
		p.text.add ( " & 63 ) )" );

	} else if ( choice == 8 ) {

		p.text.add ( "static_cast < u > ( static_cast < " ).add ( narrow [ stock::random_below ( p.from, 6 ) ] ).add ( " > ( " );
		random_value ( p, depth - 1 );
		p.text.add ( " ) )" );

	} else {

		const char* type = stock::random_below ( p.from, 2 ) == 0 ? "static_cast < int > ( " : "( ";

		p.text.add ( "( " ).add ( type );
		random_value ( p, depth - 1 );
		p.text.add ( " )" ).add ( compares [ stock::random_below ( p.from, 6 ) ] ).add ( type );
		random_value ( p, depth - 1 );
		p.text.add ( " ) ? " );
		random_value ( p, depth - 1 );
		p.text.add ( " : " );
		random_value ( p, depth - 1 );
		p.text.add ( " )" );

	}

}

void tests::random_real ( random_program& p, int32_t depth ) {

	p.text.add ( "static_cast < short > ( " );
	random_value ( p, depth );
	p.text.add ( " ) * 0.125f + real ( " );
	random_place ( p, 0 );
	p.text.add ( stock::random_below ( p.from, 2 ) == 0 ? " ) * 0.5f" : " ) * 0.25f - 3.0f" );

}

void tests::random_assign ( random_program& p, int32_t depth ) {

	const char* signs [ 4 ] = { " = ", " += ", " -= ", " ^= " };
	int32_t kind = random_place ( p, depth );

	if ( kind >= 6 ) {

		p.text.add ( " = " );
		random_real ( p, depth );

	} else {

		p.text.add ( signs [ stock::random_below ( p.from, 4 ) ] );
		random_value ( p, depth );

	}

	p.text.add ( ";\n" );

}

void tests::random_step ( random_program& p, int32_t depth ) {

	uint32_t choice = stock::random_below ( p.from, depth > 0 ? 12 : 9 );
	int32_t object = stock::random_range ( p.from, 0, RANDOM_PROGRAM_OBJECTS - 1 );
	int32_t index = p.objects [ object ];

	if ( choice <= 2 )
		random_assign ( p, 2 );
	else if ( choice == 3 ) {

		p.text.letter ( 'n' ).number ( stock::random_range ( p.from, 0, RANDOM_PROGRAM_NUMBERS - 1 ) ).add ( " = " );
		random_value ( p, 3 );
		p.text.add ( ";\n" );

	} else if ( choice == 4 )
		p.text.letter ( 'o' ).number ( object ).add ( " = { };\n" );
	else if ( choice == 5 )
		p.text.letter ( 'o' ).number ( object ).add ( " = o" ).number ( random_object ( p, index ) ).add ( ";\n" );
	else if ( choice == 6 ) {

		p.text.add ( "g [ " );
		random_value ( p, 1 );
		p.text.add ( " % 8 ] += " );
		random_value ( p, 2 );
		p.text.add ( ";\n" );

	} else if ( choice == 7 ) {

		p.text.add ( "{ c" ).number ( index ).add ( "* at = " );
		random_value ( p, 1 );
		p.text.add ( " % 2 ? &o" ).number ( object ).add ( " : &o" ).number ( random_object ( p, index ) ).add ( "; c" ).number ( index ).add ( " kept = *at; *at = { }; n0 += fold ( kept ); o" ).number ( random_object ( p, index ) ).add ( " = kept; }\n" );

	} else if ( choice == 8 && p.functions > 0 ) {

		int32_t called = stock::random_range ( p.from, 0, p.functions - 1 );
		int32_t taken = random_object ( p, called );
		int32_t read = random_object ( p, ( called + 1 ) % RANDOM_PROGRAM_CLASSES );

		if ( taken < 0 || read < 0 ) {

			random_assign ( p, 1 );

			return;

		}

		p.text.letter ( 'o' ).number ( taken ).add ( " = mix" ).number ( called ).add ( " ( o" ).number ( taken ).add ( ", o" ).number ( read ).add ( ", g, " );
		random_value ( p, 1 );
		p.text.add ( " );\n" );

	} else if ( choice == 9 || choice == 10 ) {

		int32_t loop = p.loops;

		p.text.add ( "for ( u i" ).number ( loop ).add ( " = 0; i" ).number ( loop ).add ( " < " ).number ( stock::random_range ( p.from, 1, 6 ) ).add ( "; i" ).number ( loop ).add ( "++ ) {\n" );
		p.loops++;

		for ( int32_t i = stock::random_range ( p.from, 1, 4 ); i > 0; i-- )
			random_step ( p, depth - 1 );

		if ( stock::random_below ( p.from, 4 ) == 0 ) {

			p.text.add ( "if ( " );
			random_value ( p, 1 );
			p.text.add ( " % 5 == 0 ) break;\n" );

		}

		p.loops--;
		p.text.add ( "}\n" );

	} else {

		p.text.add ( "if ( " );
		random_value ( p, 2 );
		p.text.add ( " % 2 ) {\n" );
		random_step ( p, stock::max ( depth - 1, 0 ) );
		p.text.add ( "} else {\n" );
		random_step ( p, stock::max ( depth - 1, 0 ) );
		p.text.add ( "}\n" );

	}

}

void tests::random_body ( random_program& p, int32_t steps ) {

	for ( int32_t i = 0; i < RANDOM_PROGRAM_NUMBERS; i++ )
		p.text.add ( "u n" ).number ( i ).add ( " = g [ " ).number ( i ).add ( " ];\n" );

	for ( int32_t i = 2; i < RANDOM_PROGRAM_OBJECTS; i++ ) {

		p.objects [ i ] = stock::random_range ( p.from, 0, RANDOM_PROGRAM_CLASSES - 1 );
		p.text.letter ( 'c' ).number ( p.objects [ i ] ).add ( " o" ).number ( i ).add ( " = { };\n" );

	}

	for ( int32_t i = 0; i < steps; i++ )
		random_step ( p, 2 );

	for ( int32_t i = 0; i < RANDOM_PROGRAM_NUMBERS; i++ )
		p.text.add ( "g [ " ).number ( i + 4 ).add ( " ] ^= n" ).number ( i ).add ( ";\n" );

	for ( int32_t i = 0; i < RANDOM_PROGRAM_OBJECTS; i++ )
		p.text.add ( "g [ " ).number ( i ).add ( " ] += fold ( o" ).number ( i ).add ( " );\n" );

}

void tests::random_write ( random_program& p, uint64_t seed ) {

	p.from = stock::random_seeded ( seed );
	p.text.add ( "using u = unsigned long long;\ninline u bits ( float x ) { return __builtin_bit_cast ( unsigned, x ); }\ninline u bits ( double x ) { return __builtin_bit_cast ( u, x ); }\ntemplate < typename type > inline u bits ( type x ) { return static_cast < u > ( x ); }\n" );
	p.text.add ( "inline float real ( float x ) { return x; }\ninline float real ( double x ) { return static_cast < float > ( x ); }\ntemplate < typename type > inline float real ( type x ) { return static_cast < short > ( x ); }\n" );

	for ( int32_t i = 0; i < RANDOM_PROGRAM_CLASSES; i++ ) {

		random_class ( p, i );
		random_fold ( p, i );

	}

	for ( int32_t i = 0; i < RANDOM_PROGRAM_CLASSES; i++ ) {

		p.objects [ 0 ] = i;
		p.objects [ 1 ] = ( i + 1 ) % RANDOM_PROGRAM_CLASSES;
		p.text.letter ( 'c' ).number ( i ).add ( " mix" ).number ( i ).add ( " ( c" ).number ( p.objects [ 0 ] ).add ( " o0, const c" ).number ( p.objects [ 1 ] ).add ( "& given, u* g, u more ) {\nc" ).number ( p.objects [ 1 ] ).add ( " o1 = given;\n" );
		random_body ( p, stock::random_range ( p.from, 1, 4 ) );
		p.text.add ( "g [ 7 ] += more;\nreturn o0;\n}\n" );
		p.functions++;

	}

	p.objects [ 0 ] = 0;
	p.objects [ 1 ] = RANDOM_PROGRAM_CLASSES - 1;
	p.text.add ( "extern \"C\" void run ( u* g ) {\nc0 o0 = { };\nc" ).number ( p.objects [ 1 ] ).add ( " o1 = { };\n" );
	random_body ( p, stock::random_range ( p.from, 4, 12 ) );
	p.text.add ( "}\n" );

}

void tests::random_programs_mean_the_same_optimized ( check& report ) {

	int32_t same = 0;

	for ( int32_t i = 0; i < RANDOM_PROGRAM_CASES; i++ ) {

		random_program program;
		uint64_t results [ 2 ] [ RANDOM_PROGRAM_SHARED ] = { };
		bool ran = true;

		random_write ( program, static_cast < uint64_t > ( i ) );

		for ( int32_t level = 0; level < 2 && ran; level++ ) {

			back_program built;

			ran = back_build ( program.text.get ( ), built, report, level != 0 );

			if ( ran ) {

				for ( int32_t k = 0; k < RANDOM_PROGRAM_SHARED; k++ )
					results [ level ] [ k ] = static_cast < uint64_t > ( i + k + 1 ) * 0x9E3779B97F4A7C15ull;

				reinterpret_cast < void ( * ) ( uint64_t* ) > ( back_function ( built, "run" ) ) ( results [ level ] );

			}

			back_release ( built );

		}

		if ( ran && stock::bytes_equal ( results [ 0 ], results [ 1 ], sizeof ( results [ 0 ] ) ) )
			same++;
		else
			report.expect ( false, program.text.get ( ) );

	}

	report.same ( same, RANDOM_PROGRAM_CASES, "programs of classes, loops, branches and calls leave the same numbers with and without optimization" );

}

void tests::random_program_tests ( suite& into ) {

	into.add ( "random_programs_mean_the_same_optimized", random_programs_mean_the_same_optimized );

}