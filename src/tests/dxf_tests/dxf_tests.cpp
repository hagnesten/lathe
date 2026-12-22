#include "tests/dxf_tests/dxf_tests.h"
#include "image/output/output.h"
#include "models/dxf/drawing/drawing.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/vectors/vectors.h"
#include "stock/numbers/random/random.h"
#include "stock/strings/writer/writer.h"

stock::text tests::dxf_file ( const char* unit, const char* blocks, const char* entities ) {

	stock::writer out;
	stock::writer words;

	words.add ( "0 SECTION 2 HEADER 9 $INSUNITS 70 " ).add ( unit ).add ( " 0 ENDSEC 0 SECTION 2 TABLES 0 TABLE 2 LAYER 0 LAYER 2 Walls 70 0 62 1 0 LAYER 2 Glass 70 0 62 7 420 8421504 0 LAYER 2 Off 70 0 62 -3 0 ENDTAB 0 ENDSEC 0 SECTION 2 BLOCKS " ).add ( blocks ).add ( " 0 ENDSEC 0 SECTION 2 ENTITIES " ).add ( entities ).add ( " 0 ENDSEC 0 EOF" );

	const char* from = words.get ( );

	for ( int32_t i = 0; i < words.size ( ); i++ )
		if ( from [ i ] != ' ' || from [ i - 1 ] != ' ' )
			out.letter ( from [ i ] == ' ' ? '\n' : from [ i ] );

	return out.letter ( '\n' ).take ( );

}

void tests::dxf_to_binary ( const stock::text& words, bool early, stock::list < uint8_t >& out ) {

	models::dxf_document from;
	stock::text why;

	out.clear ( );
	image::put_bytes ( out, DXF_BINARY_MARK, DXF_BINARY_HEAD );
	models::dxf_tags_read ( reinterpret_cast < const uint8_t* > ( words.get ( ) ), words.size ( ), from, why );

	for ( int32_t i = 0; i < from.tags.count ( ); i++ ) {

		int32_t code = from.tags [ i ].code;
		models::dxf_form form = models::dxf_form_of ( code );
		double real = models::dxf_real ( from, i );

		if ( early && code < 255 ) {

			out.push ( static_cast < uint8_t > ( code ) );

		} else {

			if ( early )
				out.push ( uint8_t { 255 } );

			image::put_le16 ( out, static_cast < uint32_t > ( code ) );

		}

		if ( form == models::dxf_form::REAL ) {

			image::put_bytes ( out, reinterpret_cast < const char* > ( &real ), 8 );

		} else if ( form == models::dxf_form::SHORT ) {

			image::put_le16 ( out, static_cast < uint32_t > ( models::dxf_whole ( from, i ) ) );

		} else if ( form == models::dxf_form::WHOLE ) {

			image::put_le32 ( out, static_cast < uint32_t > ( models::dxf_whole ( from, i ) ) );

		} else {

			stock::text word = models::dxf_words ( from, i );

			image::put_bytes ( out, word.get ( ), word.size ( ) + 1 );

		}

	}

}

bool tests::dxf_open ( const stock::text& file, models::model& out, stock::text& why ) {

	return models::dxf_read ( reinterpret_cast < const uint8_t* > ( file.get ( ) ), file.size ( ), out, why );

}

bool tests::dxf_opens ( check& report, const stock::text& file, models::model& out ) {

	stock::text why;
	bool opened = dxf_open ( file, out, why );

	return report.expect ( opened, opened ? "the drawing opens" : why.get ( ) );

}

bool tests::dxf_box ( const models::model& made, float x, float y, float z ) {

	return stock::abs ( made.high [ 0 ] - made.low [ 0 ] - x ) + stock::abs ( made.high [ 1 ] - made.low [ 1 ] - y ) + stock::abs ( made.high [ 2 ] - made.low [ 2 ] - z ) < 0.001f;

}

float tests::dxf_area ( const models::model& made ) {

	float total = 0.0f;

	for ( int32_t i = 0; i + 2 < made.indices.count ( ); i += 3 ) {

		stock::vector3 corner [ 3 ];

		for ( int32_t k = 0; k < 3; k++ ) {

			const float* from = made.vertices [ static_cast < int32_t > ( made.indices [ i + k ] ) ].position;

			corner [ k ] = { from [ 0 ], from [ 1 ], from [ 2 ] };

		}

		total += stock::length ( stock::cross ( corner [ 1 ] - corner [ 0 ], corner [ 2 ] - corner [ 0 ] ) ) * 0.5f;

	}

	return total;

}

void tests::dxf_reads_faces_layers_and_colors ( check& report ) {

	models::model shape;
	stock::text file = dxf_file ( "4", "", "0 3DFACE 8 Walls 10 0 20 0 30 0 11 1000 21 0 31 0 12 1000 22 0 32 2000 13 0 23 0 33 2000 0 3DFACE 8 Glass 10 0 20 0 30 0 11 1000 21 0 31 0 12 0 22 500 32 0 13 0 23 500 33 0 0 3DFACE 8 Off 10 0 20 0 30 0 11 9000 21 0 31 0 12 0 22 9000 32 0 13 0 23 9000 33 0 0 3DFACE 8 Walls 62 3 10 0 20 0 30 0 11 1000 21 0 31 0 12 0 22 500 32 0 13 0 23 500 33 0" );

	if ( !dxf_opens ( report, file, shape ) || !report.expect ( shape.parts.count ( ) == 3 && shape.indices.count ( ) == 12, "a part for each layer and color, a face with a doubled corner is one triangle, and layers turned off stay out" ) )
		return;

	report.expect ( shape.parts [ 0 ].material == "Walls" && shape.parts [ 0 ].color [ 0 ] == 1.0f && shape.parts [ 0 ].color [ 1 ] == 0.0f && shape.parts [ 1 ].material == "Glass" && stock::abs ( shape.parts [ 1 ].color [ 0 ] - 128.0f / 255.0f ) < 0.0001f && shape.parts [ 2 ].material == "Color 3" && shape.parts [ 2 ].color [ 1 ] == 1.0f, "layers give their name and color, a face's own color wins" );
	report.expect ( dxf_box ( shape, 1.0f, 2.0f, 0.5f ), "millimeters with Z up become meters with Y up" );

	float color [ 3 ] = { };

	models::dxf_color ( 30, color );
	report.expect ( color [ 0 ] == 1.0f && stock::abs ( color [ 1 ] - 0.5f ) < 0.01f && color [ 2 ] == 0.0f, "color 30 is orange" );
	models::dxf_color ( 171, color );
	report.expect ( stock::abs ( color [ 0 ] - 0.5f ) < 0.01f && color [ 2 ] == 1.0f, "and 171 a pale blue" );

}

void tests::dxf_reads_every_kind_of_mesh ( check& report ) {

	const char* kinds [ 4 ] = {

		"0 POLYLINE 8 Walls 66 1 70 64 71 4 72 2 0 VERTEX 8 Walls 10 0 20 0 30 0 70 192 0 VERTEX 8 Walls 10 1 20 0 30 0 70 192 0 VERTEX 8 Walls 10 1 20 1 30 0 70 192 0 VERTEX 8 Walls 10 0 20 1 30 0 70 192 0 VERTEX 8 Walls 10 0 20 0 30 0 70 128 71 1 72 2 73 -3 0 VERTEX 8 Walls 10 0 20 0 30 0 70 128 71 1 72 3 73 4 0 SEQEND",
		"0 POLYLINE 8 Walls 66 1 70 16 71 2 72 2 0 VERTEX 10 0 20 0 30 0 70 64 0 VERTEX 10 0 20 1 30 0 70 64 0 VERTEX 10 1 20 0 30 0 70 64 0 VERTEX 10 1 20 1 30 0 70 64 0 SEQEND",
		"0 MESH 8 Walls 71 2 72 0 91 0 92 4 10 0 20 0 30 0 10 1 20 0 30 0 10 1 20 1 30 0 10 0 20 1 30 0 93 5 90 4 90 0 90 1 90 2 90 3 94 0",
		"0 SOLID 8 Walls 10 0 20 0 30 0 11 1 21 0 31 0 12 0 22 1 32 0 13 1 23 1 33 0"

	};

	for ( const char* kind : kinds ) {

		models::model shape;

		dxf_opens ( report, dxf_file ( "6", "", kind ), shape );
		report.expect ( shape.indices.count ( ) == 6 && dxf_box ( shape, 1.0f, 0.0f, 1.0f ) && stock::abs ( dxf_area ( shape ) - 1.0f ) < 0.0001f, "one square, whatever it is drawn with" );

	}

}

void tests::dxf_places_blocks ( check& report ) {

	models::model shape;
	const char* blocks = "0 BLOCK 8 0 2 Tile 70 0 10 1 20 0 30 0 0 3DFACE 8 0 10 1 20 0 30 0 11 2 21 0 31 0 12 2 22 1 32 0 13 1 23 1 33 0 0 ENDBLK 0 BLOCK 8 0 2 Row 10 0 20 0 30 0 0 INSERT 8 Glass 2 Tile 10 0 20 0 30 0 70 3 44 2 0 ENDBLK 0 BLOCK 2 Loop 10 0 20 0 30 0 0 INSERT 2 Loop 10 0 20 0 30 0 0 INSERT 2 Loop 10 0 20 0 30 0 0 ENDBLK";

	dxf_opens ( report, dxf_file ( "6", blocks, "0 INSERT 8 Walls 2 Row 10 10 20 0 30 0 50 90 41 2 42 2 43 2" ), shape );
	report.expect ( shape.indices.count ( ) == 18 && shape.parts.count ( ) == 1 && shape.parts [ 0 ].material == "Glass", "a block in a block, three times, with the color of the layer it is placed on" );
	report.expect ( dxf_box ( shape, 2.0f, 0.0f, 10.0f ) && stock::abs ( shape.high [ 0 ] - 10.0f ) < 0.0001f && stock::abs ( shape.low [ 2 ] + 10.0f ) < 0.0001f, "moved, turned and sized about its base point" );
	report.expect ( dxf_opens ( report, dxf_file ( "6", blocks, "0 INSERT 8 Walls 2 Tile 10 500000 20 4000000 30 0 0 INSERT 2 Loop 10 0 20 0 30 0" ), shape ) && dxf_box ( shape, 1.0f, 0.0f, 1.0f ) && stock::abs ( shape.low [ 0 ] ) < 2.0f, "a drawing far from its origin is brought near it, and a block that places itself ends" );

}

void tests::dxf_raises_lines_with_a_thickness ( check& report ) {

	models::model shape;

	report.expect ( dxf_opens ( report, dxf_file ( "6", "", "0 LWPOLYLINE 8 Walls 90 4 70 1 39 3 10 0 20 0 10 4 20 0 10 4 20 2 10 0 20 2" ), shape ) && stock::abs ( dxf_area ( shape ) - 36.0f ) < 0.001f && dxf_box ( shape, 4.0f, 3.0f, 2.0f ), "a closed line with a thickness is four walls" );
	report.expect ( dxf_opens ( report, dxf_file ( "6", "", "0 LWPOLYLINE 8 Walls 90 2 70 0 39 1 10 0 20 0 42 1 10 2 20 0" ), shape ) && stock::abs ( dxf_area ( shape ) - 3.1326f ) < 0.01f && dxf_box ( shape, 2.0f, 1.0f, 1.0f ), "a bulge of one is a half circle" );
	report.expect ( dxf_opens ( report, dxf_file ( "6", "", "0 CIRCLE 8 Walls 39 2 10 0 20 0 30 0 40 1" ), shape ) && stock::abs ( dxf_area ( shape ) - 18.79f ) < 0.1f, "a circle with a thickness is a closed cylinder" );
	report.expect ( dxf_opens ( report, dxf_file ( "6", "", "0 LINE 8 Walls 39 2 10 0 20 0 30 0 11 3 21 0 31 0 210 0 220 0 230 -1" ), shape ) && stock::abs ( shape.low [ 1 ] + 2.0f ) < 0.0001f, "and thickness follows the way the line faces" );

}

void tests::dxf_reads_binary_files_the_same ( check& report ) {

	stock::text file = dxf_file ( "5", "0 BLOCK 8 0 2 Tile 10 1 20 0 30 0 0 3DFACE 8 0 10 1 20 0 30 0 11 2 21 0 31 0 12 2 22 1 32 0 13 1 23 1 33 0 0 ENDBLK", "0 INSERT 8 Glass 2 Tile 10 0.125 20 7 30 0 0 LWPOLYLINE 8 Walls 90 4 70 1 39 3 10 0 20 0 10 4 20 0 10 4 20 2 10 0 20 2" );
	models::model words;
	stock::text why;

	dxf_opens ( report, file, words );

	for ( int32_t early = 0; early < 2; early++ ) {

		stock::list < uint8_t > bytes;
		models::model binary;

		dxf_to_binary ( file, early == 1, bytes );

		bool opened = models::dxf_read ( bytes.data ( ), bytes.count ( ), binary, why );

		report.expect ( opened, why.get ( ) );

		bool same = binary.vertices.count ( ) == words.vertices.count ( ) && binary.indices.count ( ) == words.indices.count ( ) && binary.parts.count ( ) == words.parts.count ( );

		for ( int32_t i = 0; same && i < words.vertices.count ( ); i++ )
			for ( int32_t k = 0; k < 3; k++ )
				same = same && binary.vertices [ i ].position [ k ] == words.vertices [ i ].position [ k ];

		report.expect ( same, early ? "the older binary form too" : "a binary drawing gives the same model" );

	}

}

void tests::dxf_refuses_broken_files ( check& report ) {

	const stock::text broken [ 4 ] = { stock::text ( ), stock::text ( "not a drawing\nat all\n" ), dxf_file ( "6", "", "0 LINE 8 Walls 10 0 20 0 30 0 11 1 21 1 31 0" ), dxf_file ( "6", "", "0 3DSOLID 8 Walls 1 secret" ) };
	const char* said [ 4 ] = { "empty", "not a DXF file", "only lines", "solids" };

	for ( int32_t i = 0; i < 4; i++ ) {

		models::model shape;
		stock::text why;
		bool refused = !dxf_open ( broken [ i ], shape, why ) && why.find ( said [ i ] ) >= 0;

		report.expect ( refused, why.get ( ) );

	}

}

void tests::dxf_survives_damage ( check& report ) {

	stock::random_state random = stock::random_seeded ( 90 );
	stock::text file = dxf_file ( "4", "0 BLOCK 8 0 2 Tile 10 1 20 0 30 0 0 3DFACE 8 0 10 1 20 0 30 0 11 2 21 0 31 0 12 2 22 1 32 0 13 1 23 1 33 0 0 ENDBLK", "0 INSERT 8 Glass 2 Tile 10 0 20 0 30 0 70 3 71 2 44 2 45 2 0 POLYLINE 8 Walls 66 1 70 16 71 2 72 2 0 VERTEX 10 0 20 0 30 0 70 64 0 VERTEX 10 0 20 1 30 0 70 64 0 VERTEX 10 1 20 0 30 0 70 64 0 VERTEX 10 1 20 1 30 0 70 64 0 SEQEND 0 MESH 8 Walls 92 4 10 0 20 0 30 0 10 1 20 0 30 0 10 1 20 1 30 0 10 0 20 1 30 0 93 5 90 4 90 0 90 1 90 2 90 3 0 CIRCLE 8 Walls 39 2 10 0 20 0 30 0 40 1" );
	stock::list < uint8_t > forms [ 2 ];
	int32_t opened = 0;
	bool sane = true;

	forms [ 0 ].add ( reinterpret_cast < const uint8_t* > ( file.get ( ) ), file.size ( ) );
	dxf_to_binary ( file, false, forms [ 1 ] );

	for ( int32_t round = 0; round < DXF_ROUNDS; round++ ) {

		stock::list < uint8_t > broken = forms [ round & 1 ];
		models::model shape;
		stock::text why;

		for ( int32_t i = 0; i < 1 + round % 5; i++ )
			broken [ static_cast < int32_t > ( stock::random_range ( random, 0, broken.count ( ) - 1 ) ) ] = static_cast < uint8_t > ( round & 1 ? stock::random_range ( random, 0, 255 ) : stock::random_range ( random, '-', '9' ) );

		if ( models::dxf_read ( broken.data ( ), broken.count ( ), shape, why ) ) {

			opened++;
			sane = sane && models::model_valid ( shape, why );

		} else {

			sane = sane && !why.empty ( ) && shape.vertices.empty ( );

		}

	}

	report.expect ( sane && opened > 0 && opened < DXF_ROUNDS, stock::writer ( ).number ( opened ).add ( " of " ).number ( DXF_ROUNDS ).add ( " damaged files still open, the rest are refused with a reason" ).get ( ) );

}

void tests::dxf_tests ( suite& into ) {

	into.add ( "dxf_reads_faces_layers_and_colors", dxf_reads_faces_layers_and_colors );
	into.add ( "dxf_reads_every_kind_of_mesh", dxf_reads_every_kind_of_mesh );
	into.add ( "dxf_places_blocks", dxf_places_blocks );
	into.add ( "dxf_raises_lines_with_a_thickness", dxf_raises_lines_with_a_thickness );
	into.add ( "dxf_reads_binary_files_the_same", dxf_reads_binary_files_the_same );
	into.add ( "dxf_refuses_broken_files", dxf_refuses_broken_files );
	into.add ( "dxf_survives_damage", dxf_survives_damage );

}