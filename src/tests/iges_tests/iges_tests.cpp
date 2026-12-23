#include "tests/iges_tests/iges_tests.h"
#include "tests/step_tests/step_tests.h"
#include "models/iges/iges.h"
#include "stock/essentials/basics/basics.h"
#include "stock/math/scalar/scalar.h"
#include "stock/numbers/random/random.h"

int32_t tests::iges_part ( iges_maker& into, int32_t type, const char* words, const char* status, int32_t color, int32_t move ) {

	stock::text line = stock::writer ( ).number ( type ).letter ( ',' ).add ( words ).letter ( ';' ).take ( );
	int32_t pointer = into.count * 2 + 1;
	int32_t lines = ( line.size ( ) + 63 ) / 64;

	into.entries.padded ( type, 8, ' ' ).padded ( into.lines + 1, 8, ' ' ).padded ( 0, 8, ' ' ).padded ( 0, 8, ' ' ).padded ( 0, 8, ' ' ).padded ( 0, 8, ' ' ).padded ( move, 8, ' ' ).padded ( 0, 8, ' ' ).add ( status ).letter ( 'D' ).padded ( pointer, 7, ' ' ).letter ( '\n' );
	into.entries.padded ( type, 8, ' ' ).padded ( 0, 8, ' ' ).padded ( color, 8, ' ' ).padded ( lines, 8, ' ' ).padded ( 0, 8, ' ' ).repeat ( ' ', 16 ).add ( "    PART" ).padded ( 0, 8, ' ' ).letter ( 'D' ).padded ( pointer + 1, 7, ' ' ).letter ( '\n' );

	for ( int32_t i = 0; i < lines; i++ ) {

		stock::text piece = line.part ( i * 64, stock::min ( 64, line.size ( ) - i * 64 ) );

		into.parameters.add ( piece ).repeat ( ' ', 64 - piece.size ( ) ).padded ( pointer, 8, ' ' ).letter ( 'P' ).padded ( into.lines + i + 1, 7, ' ' ).letter ( '\n' );

	}

	into.lines += lines;
	into.count++;

	return pointer;

}

int32_t tests::iges_straight ( iges_maker& into, const models::form_point& a, const models::form_point& b ) {

	stock::writer words;

	words.fixed ( a.x, 4 ).letter ( ',' ).fixed ( a.y, 4 ).letter ( ',' ).fixed ( a.z, 4 ).letter ( ',' ).fixed ( b.x, 4 ).letter ( ',' ).fixed ( b.y, 4 ).letter ( ',' ).fixed ( b.z, 4 );

	return iges_part ( into, 110, words.get ( ), "00010000", 0, 0 );

}

int32_t tests::iges_square ( iges_maker& into ) {

	return iges_part ( into, 128, "1,1,1,1,0,0,1,0,0,0.,0.,1.,1.,0.,0.,1.,1.,1.,1.,1.,1.,0.,0.,0.,4.,0.,0.,0.,4.,0.,4.,4.,0.,0.,1.,0.,1.", "00010000", 0, 0 );

}

int32_t tests::iges_box ( iges_maker& into, double x, double y, double z ) {

	models::form_point at [ 8 ];
	const int32_t sides [ 12 ] [ 2 ] = { { 0, 1 }, { 1, 2 }, { 2, 3 }, { 3, 0 }, { 4, 5 }, { 5, 6 }, { 6, 7 }, { 7, 4 }, { 0, 4 }, { 1, 5 }, { 2, 6 }, { 3, 7 } };
	const int32_t loops [ 6 ] [ 4 ] = { { -4, -3, -2, -1 }, { 5, 6, 7, 8 }, { 1, 10, -5, -9 }, { 2, 11, -6, -10 }, { 3, 12, -7, -11 }, { 4, 9, -8, -12 } };
	const char* facings [ 6 ] = { "0.,0.,-1.", "0.,0.,1.", "0.,-1.,0.", "1.,0.,0.", "0.,1.,0.", "-1.,0.,0." };
	const int32_t corners [ 6 ] = { 0, 4, 0, 1, 2, 0 };
	stock::writer edges;
	stock::writer shell;

	for ( int32_t i = 0; i < 8; i++ )
		at [ i ] = { i % 4 == 1 || i % 4 == 2 ? x : 0.0, i % 4 > 1 ? y : 0.0, i > 3 ? z : 0.0 };

	edges.number ( 12 );
	shell.number ( 6 );

	for ( int32_t i = 0; i < 12; i++ )
		edges.letter ( ',' ).number ( iges_straight ( into, at [ sides [ i ] [ 0 ] ], at [ sides [ i ] [ 1 ] ] ) ).add ( ",0,1,0,1" );

	int32_t list = iges_part ( into, 504, edges.get ( ), "00010000", 0, 0 );

	for ( int32_t i = 0; i < 6; i++ ) {

		const models::form_point& corner = at [ corners [ i ] ];
		stock::writer loop;
		int32_t point = iges_part ( into, 116, stock::writer ( ).fixed ( corner.x, 4 ).letter ( ',' ).fixed ( corner.y, 4 ).letter ( ',' ).fixed ( corner.z, 4 ).add ( ",0" ).get ( ), "00010000", 0, 0 );
		int32_t facing = iges_part ( into, 123, facings [ i ], "00010000", 0, 0 );
		int32_t plane = iges_part ( into, 190, stock::writer ( ).number ( point ).letter ( ',' ).number ( facing ).get ( ), "00010000", 0, 0 );

		loop.number ( 4 );

		for ( int32_t one : loops [ i ] )
			loop.add ( ",0," ).number ( list ).letter ( ',' ).number ( stock::abs ( one ) ).letter ( ',' ).number ( one > 0 ? 1 : 0 ).add ( ",0" );

		int32_t ring = iges_part ( into, 508, loop.get ( ), "00010000", 0, 0 );

		shell.letter ( ',' ).number ( iges_part ( into, 510, stock::writer ( ).number ( plane ).add ( ",1,1," ).number ( ring ).get ( ), "00010000", 0, 0 ) ).add ( ",1" );

	}

	return iges_part ( into, 186, stock::writer ( ).number ( iges_part ( into, 514, shell.get ( ), "00010000", 0, 0 ) ).add ( ",1,0" ).get ( ), "00000000", 2, 0 );

}

stock::text tests::iges_file ( const iges_maker& from, int32_t unit ) {

	stock::text global = stock::writer ( ).add ( "1H,,1H;,4Hpart,8Hpart.igs,5HLathe,1H1,32,38,6,308,15,4Hpart,1.," ).number ( unit ).add ( ",,1,1.;" ).take ( );
	stock::writer out;

	out.repeat ( ' ', 72 ).add ( "S      1\n" );

	for ( int32_t i = 0, line = 1; i < global.size ( ); i += 72, line++ ) {

		stock::text piece = global.part ( i, stock::min ( 72, global.size ( ) - i ) );

		out.add ( piece ).repeat ( ' ', 72 - piece.size ( ) ).letter ( 'G' ).padded ( line, 7, ' ' ).letter ( '\n' );

	}

	return out.add ( from.entries.get ( ) ).add ( from.parameters.get ( ) ).repeat ( ' ', 72 ).add ( "T      1\n" ).take ( );

}

bool tests::iges_opens ( check& report, const stock::text& file, models::model& out ) {

	stock::text why;
	bool fine = models::iges_read ( reinterpret_cast < const uint8_t* > ( file.get ( ) ), file.size ( ), out, why );

	return report.expect ( fine, why.get ( ) );

}

double tests::iges_area ( const models::model& made ) {

	double sum = 0.0;

	for ( int32_t i = 0; i + 2 < made.indices.count ( ); i += 3 ) {

		models::form_point at [ 3 ];

		for ( int32_t k = 0; k < 3; k++ ) {

			const float* from = made.vertices [ static_cast < int32_t > ( made.indices [ i + k ] ) ].position;

			at [ k ] = { from [ 0 ], from [ 1 ], from [ 2 ] };

		}

		sum += models::form_length ( models::form_cross ( models::form_add ( at [ 1 ], at [ 0 ], -1.0 ), models::form_add ( at [ 2 ], at [ 0 ], -1.0 ) ) ) * 0.5;

	}

	return sum;

}

void tests::iges_reads_solids ( check& report ) {

	iges_maker maker;
	models::model made;

	iges_box ( maker, 2000.0, 1000.0, 3000.0 );

	if ( !iges_opens ( report, iges_file ( maker, 2 ), made ) )
		return;

	report.close ( step_volume ( made ), 6.0, 1.0e-5, "a box in millimeters, in cubic meters, its faces outward" );
	report.expect ( step_closed ( made ) && made.nodes.count ( ) == 1 && made.nodes [ 0 ].name == "PART", "closed, and named by its label" );
	report.expect ( stock::abs ( made.high [ 1 ] - 3.0f ) < 1.0e-5f && made.parts.count ( ) == 1 && made.parts [ 0 ].color [ 0 ] == 1.0f && made.parts [ 0 ].color [ 1 ] == 0.0f, "Z is up and color 2 is red" );

}

void tests::iges_reads_trimmed_surfaces ( check& report ) {

	double turn = 3.14159265358979;
	iges_maker maker;
	models::model made;
	int32_t face = iges_square ( maker );
	int32_t arc = iges_part ( maker, 100, "0.,2.,2.,3.,2.,3.,2.", "00010000", 0, 0 );
	int32_t hole = iges_part ( maker, 142, stock::writer ( ).add ( "1," ).number ( face ).add ( ",0," ).number ( arc ).add ( ",2" ).get ( ), "00010000", 0, 0 );

	iges_part ( maker, 144, stock::writer ( ).number ( face ).add ( ",0,1,0," ).number ( hole ).get ( ), "00000000", 0, 0 );

	if ( !iges_opens ( report, iges_file ( maker, 6 ), made ) )
		return;

	report.close ( iges_area ( made ), 16.0 - turn, 0.05, "a sheet with a round hole, bounded by its own edges" );

	iges_maker flat;
	int32_t sheet = iges_square ( flat );
	int32_t lines [ 4 ] = { iges_straight ( flat, { 0.0, 0.0, 0.0 }, { 0.5, 0.0, 0.0 } ), iges_straight ( flat, { 0.5, 0.0, 0.0 }, { 0.5, 0.5, 0.0 } ), iges_straight ( flat, { 0.5, 0.5, 0.0 }, { 0.0, 0.5, 0.0 } ), iges_straight ( flat, { 0.0, 0.5, 0.0 }, { 0.0, 0.0, 0.0 } ) };
	int32_t whole = iges_part ( flat, 102, stock::writer ( ).add ( "4," ).number ( lines [ 0 ] ).letter ( ',' ).number ( lines [ 1 ] ).letter ( ',' ).number ( lines [ 2 ] ).letter ( ',' ).number ( lines [ 3 ] ).get ( ), "00010000", 0, 0 );
	int32_t edge = iges_part ( flat, 142, stock::writer ( ).add ( "1," ).number ( sheet ).letter ( ',' ).number ( whole ).add ( ",0,1" ).get ( ), "00010000", 0, 0 );

	iges_part ( flat, 144, stock::writer ( ).number ( sheet ).add ( ",1,0," ).number ( edge ).get ( ), "00000000", 0, 0 );

	if ( iges_opens ( report, iges_file ( flat, 6 ), made ) )
		report.close ( iges_area ( made ), 4.0, 1.0e-4, "a quarter of it, cut by lines given on the surface" );

}

void tests::iges_reads_turned_and_drawn_surfaces ( check& report ) {

	double turn = 3.14159265358979;
	iges_maker maker;
	models::model made;
	int32_t axis = iges_straight ( maker, { 0.0, 0.0, 0.0 }, { 0.0, 0.0, 1.0 } );
	int32_t side = iges_straight ( maker, { 1.0, 0.0, 0.0 }, { 1.0, 0.0, 2.0 } );

	iges_part ( maker, 120, stock::writer ( ).number ( axis ).letter ( ',' ).number ( side ).add ( ",0.,3.14159265358979" ).get ( ), "00000000", 0, 0 );

	if ( iges_opens ( report, iges_file ( maker, 6 ), made ) )
		report.close ( iges_area ( made ) / ( turn * 2.0 ), 1.0, 0.01, "half a tube, turned about its axis" );

	iges_maker drawn;
	int32_t arc = iges_part ( drawn, 100, "0.,0.,0.,1.,0.,0.,1.", "00010000", 0, 0 );
	int32_t move = iges_part ( drawn, 124, "1.,0.,0.,10.,0.,1.,0.,0.,0.,0.,1.,0.", "00010000", 0, 0 );

	iges_part ( drawn, 122, stock::writer ( ).number ( arc ).add ( ",1.,0.,3." ).get ( ), "00000000", 0, move );

	if ( iges_opens ( report, iges_file ( drawn, 6 ), made ) ) {

		report.close ( iges_area ( made ) / ( turn * 0.5 * 3.0 ), 1.0, 0.01, "a quarter circle drawn 3 m along" );
		report.expect ( stock::abs ( made.high [ 0 ] - 11.0f ) < 1.0e-4f, "moved by the matrix it names" );

	}

}

void tests::iges_places_groups ( check& report ) {

	iges_maker maker;
	models::model made;
	int32_t face = iges_part ( maker, 128, "1,1,1,1,0,0,1,0,0,0.,0.,1.,1.,0.,0.,1.,1.,1.,1.,1.,1.,0.,0.,0.,1.,0.,0.,0.,1.,0.,1.,1.,0.,0.,1.,0.,1.", "00010000", 0, 0 );
	int32_t color = iges_part ( maker, 314, "20.,40.,60.,5HSlate", "00010000", 0, 0 );
	int32_t group = iges_part ( maker, 308, stock::writer ( ).add ( "0,4HTile,1," ).number ( face ).get ( ), "00010000", 0, 0 );

	iges_part ( maker, 408, stock::writer ( ).number ( group ).add ( ",0.,0.,0.,1." ).get ( ), "00000000", -color, 0 );
	iges_part ( maker, 408, stock::writer ( ).number ( group ).add ( ",5.,0.,0.,3." ).get ( ), "00000000", 2, 0 );
	iges_part ( maker, 408, stock::writer ( ).number ( group ).add ( ",50.,0.,0.,1." ).get ( ), "01000000", -color, 0 );

	if ( !iges_opens ( report, iges_file ( maker, 6 ), made ) )
		return;

	report.expect ( made.nodes.count ( ) == 2 && made.nodes [ 0 ].name == "Tile" && made.nodes [ 1 ].name == "Tile", "two copies of a group, and a hidden one is left out" );
	report.expect ( stock::abs ( made.high [ 0 ] - 8.0f ) < 1.0e-4f, "the second is three times the size" );
	report.expect ( made.parts.count ( ) == 2 && stock::abs ( made.parts [ 0 ].color [ 0 ] - 0.2f ) < 0.003f && stock::abs ( made.parts [ 0 ].color [ 2 ] - 0.6f ) < 0.003f && made.parts [ 1 ].color [ 0 ] == 1.0f && made.parts [ 1 ].color [ 2 ] == 0.0f, "each copy has its own color" );

}

void tests::iges_refuses_other_files ( check& report ) {

	iges_maker lines;
	iges_maker circle;
	models::model made;
	stock::text why;

	iges_straight ( lines, { 0.0, 0.0, 0.0 }, { 1.0, 0.0, 0.0 } );
	report.expect ( !models::iges_read ( reinterpret_cast < const uint8_t* > ( "solid part\n" ), 11, made, why ) && why == "it is not an IGES file: its first line has no S in column 73", why.get ( ) );

	stock::text file = iges_file ( lines, 2 );

	report.expect ( !models::iges_read ( reinterpret_cast < const uint8_t* > ( file.get ( ) ), file.size ( ), made, why ) && why == "it holds no surfaces, only lines or notes", why.get ( ) );
	iges_part ( circle, 308, "0,4HLoop,1,3", "00010000", 0, 0 );
	iges_part ( circle, 408, "1,0.,0.,0.,1.", "00000000", 0, 0 );
	file = iges_file ( circle, 2 );
	report.expect ( !models::iges_read ( reinterpret_cast < const uint8_t* > ( file.get ( ) ), file.size ( ), made, why ) && why == "its groups lie inside each other too deeply, or in a circle", why.get ( ) );

}

void tests::iges_survives_damage ( check& report ) {

	stock::random_state random = stock::random_seeded ( 93 );
	iges_maker maker;
	int32_t opened = 0;
	bool sane = true;

	iges_box ( maker, 2.0, 1.0, 3.0 );

	int32_t face = iges_square ( maker );
	int32_t arc = iges_part ( maker, 100, "0.,2.,2.,3.,2.,3.,2.", "00010000", 0, 0 );
	int32_t hole = iges_part ( maker, 142, stock::writer ( ).add ( "1," ).number ( face ).add ( ",0," ).number ( arc ).add ( ",2" ).get ( ), "00010000", 0, 0 );
	int32_t sheet = iges_part ( maker, 144, stock::writer ( ).number ( face ).add ( ",0,1,0," ).number ( hole ).get ( ), "00010000", 0, 0 );
	int32_t group = iges_part ( maker, 308, stock::writer ( ).add ( "0,4HTile,1," ).number ( sheet ).get ( ), "00010000", 0, 0 );

	iges_part ( maker, 408, stock::writer ( ).number ( group ).add ( ",5.,0.,0.,1." ).get ( ), "00000000", 0, 0 );

	stock::text file = iges_file ( maker, 6 );

	for ( int32_t round = 0; round < IGES_ROUNDS; round++ ) {

		stock::list < uint8_t > broken;
		models::model shape;
		stock::text why;

		broken.add ( reinterpret_cast < const uint8_t* > ( file.get ( ) ), file.size ( ) );

		for ( int32_t i = 0; i < 1 + round % 8; i++ )
			broken [ static_cast < int32_t > ( stock::random_range ( random, 0, broken.count ( ) - 1 ) ) ] = static_cast < uint8_t > ( round % 4 ? stock::random_range ( random, '+', '9' ) : stock::random_range ( random, 0, 255 ) );

		if ( round % 10 == 9 )
			broken.resize ( static_cast < int32_t > ( stock::random_range ( random, 0, broken.count ( ) - 1 ) ) );

		if ( models::iges_read ( broken.data ( ), broken.count ( ), shape, why ) ) {

			opened++;
			sane = sane && models::model_valid ( shape, why );

		} else {

			sane = sane && !why.empty ( ) && shape.vertices.empty ( );

		}

	}

	report.expect ( sane && opened > 0 && opened < IGES_ROUNDS, stock::writer ( ).number ( opened ).add ( " of " ).number ( IGES_ROUNDS ).add ( " damaged files still open, the rest are refused with a reason" ).get ( ) );

}

void tests::iges_tests ( suite& into ) {

	into.add ( "iges_reads_solids", iges_reads_solids );
	into.add ( "iges_reads_trimmed_surfaces", iges_reads_trimmed_surfaces );
	into.add ( "iges_reads_turned_and_drawn_surfaces", iges_reads_turned_and_drawn_surfaces );
	into.add ( "iges_places_groups", iges_places_groups );
	into.add ( "iges_refuses_other_files", iges_refuses_other_files );
	into.add ( "iges_survives_damage", iges_survives_damage );

}