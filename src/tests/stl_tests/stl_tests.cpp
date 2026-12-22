#include "tests/stl_tests/stl_tests.h"
#include "tests/tds_tests/tds_tests.h"
#include "image/decoding/decoding.h"
#include "image/output/output.h"
#include "models/stl/stl.h"
#include "stock/math/scalar/scalar.h"
#include "stock/numbers/random/random.h"
#include "stock/strings/writer/writer.h"

void tests::stl_face_put ( stock::list < uint8_t >& out, const float* points, int32_t mark ) {

	image::put_zeros ( out, 12 );
	tds_reals ( out, points, 9 );
	image::put_le16 ( out, static_cast < uint32_t > ( mark ) );

}

void tests::stl_bench ( stock::list < uint8_t >& out, const char* head, int32_t first, int32_t second ) {

	const float one [ 9 ] = { 0.0f, 0.0f, 0.0f, 2.0f, 0.0f, 0.0f, 0.0f, 0.0f, 3.0f };
	const float two [ 9 ] = { 0.0f, 0.0f, 0.0f, 0.0f, 4.0f, 0.0f, 0.0f, 0.0f, 3.0f };

	out.clear ( );
	image::put_bytes ( out, head, stock::length ( head ) );
	image::put_zeros ( out, STL_HEAD - out.count ( ) );
	image::put_le32 ( out, 2 );
	stl_face_put ( out, one, first );
	stl_face_put ( out, two, second );

}

void tests::stl_reads_both_forms ( check& report ) {

	stock::list < uint8_t > packed;
	models::model shape;
	models::model named;
	stock::text why;
	const char* written = "solid Left part\n  facet normal 0 -1 0\n    outer loop\n      vertex 0 0 0\n      vertex 2.0e0 0 0\n      vertex 0 0 3\n    endloop\n  endfacet\nendsolid Left part\nSOLID\nFACET NORMAL 1 0 0\nOUTER LOOP\nVERTEX 0 0 0\nVERTEX 0 4 0\nVERTEX 0 0 3\nENDLOOP\nENDFACET\nENDSOLID\n";

	stl_bench ( packed, "solid is how some binary files start too", 0, 0 );

	bool opened = models::stl_read ( packed.data ( ), packed.count ( ), shape, why );

	report.expect ( opened, why.get ( ) );

	bool read = models::stl_read ( reinterpret_cast < const uint8_t* > ( written ), stock::length ( written ), named, why );

	if ( !report.expect ( read, why.get ( ) ) || !opened )
		return;

	report.expect ( shape.indices.count ( ) == 6 && shape.parts.count ( ) == 1 && shape.images.empty ( ), "a binary file is two triangles in one part" );
	report.expect ( shape.high [ 0 ] == 2.0f && shape.high [ 1 ] == 3.0f && shape.low [ 2 ] == -4.0f, "Z up becomes Y up" );
	report.expect ( stock::abs ( shape.vertices [ 0 ].normal [ 2 ] - 1.0f ) < 0.0001f && stock::abs ( shape.vertices [ 3 ].normal [ 0 ] - 1.0f ) < 0.0001f, "faces are flat and look the way their corners turn" );
	report.expect ( named.nodes.count ( ) == 2 && named.nodes [ 0 ].name == "Left part" && named.nodes [ 1 ].name == "Solid" && named.parts.count ( ) == 2 && named.parts [ 1 ].node == 1, "each solid of a text file is a node with its name" );

	bool same = named.vertices.count ( ) == shape.vertices.count ( );

	for ( int32_t i = 0; same && i < named.vertices.count ( ); i++ )
		for ( int32_t k = 0; k < 3; k++ )
			same = same && named.vertices [ i ].position [ k ] == shape.vertices [ i ].position [ k ];

	report.expect ( same, "both forms give the same points" );

}

void tests::stl_reads_colors ( check& report ) {

	stock::list < uint8_t > file;
	models::model shape;
	stock::text why;

	stl_bench ( file, "VisCAM", STL_MARK | 31 << 10, STL_MARK | 31 << 10 );
	report.expect ( models::stl_read ( file.data ( ), file.count ( ), shape, why ) && shape.images.empty ( ) && shape.parts [ 0 ].color [ 0 ] == 1.0f && shape.parts [ 0 ].color [ 1 ] == 0.0f && shape.parts [ 0 ].color [ 2 ] == 0.0f, "a file in one color has a plain red material" );
	stl_bench ( file, "Magics COLOR=\x10\x20\x30\xFF", 31, STL_MARK );

	image::picture sheet;
	bool opened = models::stl_read ( file.data ( ), file.count ( ), shape, why ) && shape.images.count ( ) == 1 && image::decoding_read ( shape.images [ 0 ].bytes.data ( ), shape.images [ 0 ].bytes.count ( ), "", sheet, why );

	if ( !report.expect ( opened, why.empty ( ) ? "two colors become a picture" : why.get ( ) ) )
		return;

	const uint8_t* first = sheet.row ( static_cast < int32_t > ( shape.vertices [ 0 ].uv [ 1 ] * static_cast < float > ( sheet.height ) ) ) + static_cast < int32_t > ( shape.vertices [ 0 ].uv [ 0 ] * static_cast < float > ( sheet.width ) ) * sheet.pixel_bytes ( );
	const uint8_t* second = sheet.row ( static_cast < int32_t > ( shape.vertices [ 3 ].uv [ 1 ] * static_cast < float > ( sheet.height ) ) ) + static_cast < int32_t > ( shape.vertices [ 3 ].uv [ 0 ] * static_cast < float > ( sheet.width ) ) * sheet.pixel_bytes ( );

	report.expect ( first [ 0 ] == 255 && first [ 1 ] == 0 && first [ 2 ] == 0, "Magics keeps red first" );
	report.expect ( second [ 0 ] == 0x10 && second [ 1 ] == 0x20 && second [ 2 ] == 0x30, "and a triangle without a color has the file's" );

}

void tests::stl_refuses_mistakes_and_survives_damage ( check& report ) {

	const char* wrong [ 4 ] = { "solid a\nfacet normal 0 0 1\nouter loop\nvertex 0 0\nendloop\n", "solid a\nvertex 0 0 0\nvertex 1 0 0\nvertex 0 1 0\nvertex 1 1 0\n", "solid a\nhello\n", "solid empty\nendsolid empty\n" };
	const char* said [ 4 ] = { "line 5: a vertex is three numbers", "line 5: a facet has three vertices", "line 2: expected solid, facet, vertex or their ends", "the file has no faces" };
	models::model shape;
	stock::text why;

	for ( int32_t i = 0; i < 4; i++ ) {

		bool refused = !models::stl_read ( reinterpret_cast < const uint8_t* > ( wrong [ i ] ), stock::length ( wrong [ i ] ), shape, why ) && why == said [ i ] && shape.vertices.empty ( );

		report.expect ( refused, why.get ( ) );

	}

	stock::list < uint8_t > whole;
	stock::random_state random = stock::random_seeded ( 12 );
	int32_t opened = 0;
	bool sane = true;

	stl_bench ( whole, "Magics COLOR=\x10\x20\x30\xFF", 31, STL_MARK );

	for ( int32_t round = 0; round < STL_ROUNDS; round++ ) {

		stock::list < uint8_t > broken;

		if ( round % 2 == 0 )
			broken = whole;
		else
			image::put_bytes ( broken, wrong [ 1 ], stock::length ( wrong [ 1 ] ) - 13 );

		for ( int32_t i = 0; i < round % 5; i++ )
			broken [ static_cast < int32_t > ( stock::random_range ( random, 0, broken.count ( ) - 1 ) ) ] = static_cast < uint8_t > ( stock::random_range ( random, 0, 255 ) );

		if ( round % 7 == 0 )
			broken.cut ( static_cast < int32_t > ( stock::random_range ( random, 0, broken.count ( ) ) ) );

		if ( models::stl_read ( broken.data ( ), broken.count ( ), shape, why ) ) {

			opened++;
			sane = sane && models::model_valid ( shape, why );

		} else {

			sane = sane && !why.empty ( ) && shape.vertices.empty ( );

		}

	}

	report.expect ( sane && opened > 0 && opened < STL_ROUNDS, stock::writer ( ).number ( opened ).add ( " of " ).number ( STL_ROUNDS ).add ( " damaged files still open, the rest are refused with a reason" ).get ( ) );

}

void tests::stl_tests ( suite& into ) {

	into.add ( "stl_reads_both_forms", stl_reads_both_forms );
	into.add ( "stl_reads_colors", stl_reads_colors );
	into.add ( "stl_refuses_mistakes_and_survives_damage", stl_refuses_mistakes_and_survives_damage );

}