#include "tests/ply_tests/ply_tests.h"
#include "tests/assets_tests/assets_tests.h"
#include "tests/build_tests/build_tests.h"
#include "image/decoding/decoding.h"
#include "image/output/output.h"
#include "models/loading/loading.h"
#include "models/ply/reading/reading.h"
#include "os/files/folders/folders.h"
#include "stock/math/scalar/scalar.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/numbers/random/random.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

void tests::ply_put ( stock::list < uint8_t >& out, models::ply_form form, int32_t type, double value ) {

	const models::ply_type& one = models::ply_types [ type ];

	if ( form == models::ply_form::TEXT ) {

		stock::text word = stock::writer ( ).real ( value ).letter ( ' ' ).take ( );

		image::put_bytes ( out, word.get ( ), word.size ( ) );

		return;

	}

	uint64_t bits = static_cast < uint64_t > ( static_cast < int64_t > ( value ) );

	if ( one.real && one.size == 8 ) {

		stock::bytes_copy ( &bits, &value, 8 );

	} else if ( one.real ) {

		float narrow = static_cast < float > ( value );
		uint32_t made = 0;

		stock::bytes_copy ( &made, &narrow, 4 );
		bits = made;

	}

	for ( int32_t i = 0; i < one.size; i++ )
		out.push ( static_cast < uint8_t > ( bits >> ( ( form == models::ply_form::BIG ? one.size - 1 - i : i ) * 8 ) ) );

}

void tests::ply_bench ( stock::list < uint8_t >& out, models::ply_form form ) {

	const double points [ 5 ] [ 4 ] = { { 0.0, 0.0, 0.0, 255.0 }, { 2.0, 0.0, 0.0, 0.0 }, { 2.0, 2.0, 0.0, 51.0 }, { 0.0, 2.0, 0.0, 0.0 }, { 1.0, 3.0, -1.5, 102.0 } };
	const int32_t quad [ 5 ] = { 4, 0, 1, 2, 3 };
	const int32_t roof [ 4 ] = { 3, 3, 2, 4 };
	const char* forms [ 3 ] = { "ascii", "binary_little_endian", "binary_big_endian" };
	stock::writer head;

	head.add ( "ply\nformat " ).add ( forms [ static_cast < int32_t > ( form ) ] ).add ( " 1.0\ncomment made by a test\nobj_info nothing\nelement vertex 5\nproperty double x\nproperty float32 y\nproperty float z\nproperty uchar red\nproperty uint8 green\nproperty uchar blue\nproperty short quality\nelement extra 1\nproperty list uchar int16 numbers\nelement face 2\nproperty list uchar int vertex_indices\nend_header\n" );
	out.clear ( );
	image::put_bytes ( out, head.get ( ), head.size ( ) );

	for ( const double* point : points ) {

		ply_put ( out, form, 7, point [ 0 ] );
		ply_put ( out, form, 6, point [ 1 ] );
		ply_put ( out, form, 6, point [ 2 ] );

		for ( int32_t k = 0; k < 3; k++ )
			ply_put ( out, form, 1, point [ 3 ] );

		ply_put ( out, form, 2, -7.0 );

	}

	ply_put ( out, form, 1, 2.0 );
	ply_put ( out, form, 2, -1.0 );
	ply_put ( out, form, 2, 9.0 );

	for ( int32_t i = 0; i < 5; i++ )
		ply_put ( out, form, i == 0 ? 1 : 4, quad [ i ] );

	for ( int32_t i = 0; i < 4; i++ )
		ply_put ( out, form, i == 0 ? 1 : 4, roof [ i ] );

}

bool tests::ply_open_words ( const char* words, models::model& out, stock::text& why ) {

	why = stock::text ( );

	return models::ply_read ( reinterpret_cast < const uint8_t* > ( words ), stock::length ( words ), stock::text ( ), out, why );

}

void tests::ply_forms_read_the_same ( check& report ) {

	models::model shapes [ 3 ];

	for ( int32_t form = 0; form < 3; form++ ) {

		stock::list < uint8_t > file;
		stock::text why;

		ply_bench ( file, static_cast < models::ply_form > ( form ) );

		bool opened = models::ply_read ( file.data ( ), file.count ( ), stock::text ( ), shapes [ form ], why );

		if ( !report.expect ( opened, why.get ( ) ) )
			return;

	}

	report.expect ( shapes [ 0 ].indices.count ( ) == 9 && shapes [ 0 ].high [ 0 ] == 2.0f && shapes [ 0 ].high [ 1 ] == 3.0f && shapes [ 0 ].low [ 2 ] == -1.5f, "a square and a triangle are three triangles, and an element it does not know is passed over" );

	bool same = true;

	for ( int32_t form = 1; form < 3; form++ ) {

		same = same && shapes [ form ].vertices.count ( ) == shapes [ 0 ].vertices.count ( );

		for ( int32_t i = 0; same && i < shapes [ 0 ].vertices.count ( ); i++ )
			same = stock::bytes_equal ( &shapes [ form ].vertices [ i ], &shapes [ 0 ].vertices [ i ], sizeof ( models::model_vertex ) );

	}

	report.expect ( same, "text and both byte orders give the same model" );

	const models::model_vertex* low = nullptr;
	const models::model_vertex* edge = nullptr;

	for ( const models::model_vertex& one : shapes [ 0 ].vertices ) {

		low = one.position [ 1 ] == 0.0f ? &one : low;
		edge = one.position [ 1 ] == 2.0f ? &one : edge;

	}

	report.expect ( low && edge && low->normal [ 2 ] > 0.9999f && edge->normal [ 2 ] < 0.97f && edge->normal [ 1 ] > 0.1f, "a file without normals is smooth where faces share a point" );

}

void tests::ply_colors_blend_across_a_triangle ( check& report ) {

	stock::list < uint8_t > file;
	models::model shape;
	image::picture sheet;
	stock::text why;

	ply_bench ( file, models::ply_form::LITTLE );

	bool opened = models::ply_read ( file.data ( ), file.count ( ), stock::text ( ), shape, why ) && shape.images.count ( ) == 1 && shape.parts [ 0 ].image == 0 && image::decoding_read ( shape.images [ 0 ].bytes.data ( ), shape.images [ 0 ].bytes.count ( ), "", sheet, why );

	if ( !report.expect ( opened, why.empty ( ) ? "the colors become a picture" : why.get ( ) ) )
		return;

	float worst = 0.0f;

	for ( int32_t t = 0; t < shape.indices.count ( ); t += 3 ) {

		float uv [ 2 ] = { 0.0f, 0.0f };
		float wanted = 0.0f;

		for ( int32_t k = 0; k < 3; k++ ) {

			const models::model_vertex& one = shape.vertices [ static_cast < int32_t > ( shape.indices [ t + k ] ) ];
			float tone = one.position [ 1 ] == 3.0f ? 102.0f : one.position [ 0 ] == 2.0f && one.position [ 1 ] == 2.0f ? 51.0f : one.position [ 0 ] == 0.0f && one.position [ 1 ] == 0.0f ? 255.0f : 0.0f;
			float share = k == 0 ? 0.5f : 0.25f;

			uv [ 0 ] += one.uv [ 0 ] * share;
			uv [ 1 ] += one.uv [ 1 ] * share;
			wanted += tone * share;

		}

		float x = uv [ 0 ] * static_cast < float > ( sheet.width ) - 0.5f;
		float y = uv [ 1 ] * static_cast < float > ( sheet.height ) - 0.5f;
		int32_t left = static_cast < int32_t > ( x );
		int32_t top = static_cast < int32_t > ( y );
		float along = x - static_cast < float > ( left );
		float down = y - static_cast < float > ( top );
		float got = 0.0f;

		for ( int32_t k = 0; k < 4; k++ ) {

			float share = ( k % 2 ? along : 1.0f - along ) * ( k / 2 ? down : 1.0f - down );

			got += share * static_cast < float > ( sheet.row ( top + k / 2 ) [ ( left + k % 2 ) * sheet.pixel_bytes ( ) ] );

		}

		float corner = 0.0f;

		for ( int32_t k = 1; k < 3; k++ ) {

			const models::model_vertex& one = shape.vertices [ static_cast < int32_t > ( shape.indices [ t + k ] ) ];

			corner += static_cast < float > ( sheet.row ( static_cast < int32_t > ( one.uv [ 1 ] * static_cast < float > ( sheet.height ) ) ) [ static_cast < int32_t > ( one.uv [ 0 ] * static_cast < float > ( sheet.width ) ) * sheet.pixel_bytes ( ) ] );

		}

		const models::model_vertex& first = shape.vertices [ static_cast < int32_t > ( shape.indices [ t ] ) ];

		corner -= static_cast < float > ( sheet.row ( static_cast < int32_t > ( first.uv [ 1 ] * static_cast < float > ( sheet.height ) ) ) [ static_cast < int32_t > ( first.uv [ 0 ] * static_cast < float > ( sheet.width ) ) * sheet.pixel_bytes ( ) ] );

		if ( corner >= 0.0f && corner <= 255.0f )
			worst = stock::max ( worst, stock::abs ( got - wanted ) );

	}

	report.expect ( worst < 0.01f, stock::writer ( ).add ( "inside a triangle the picture is within " ).fixed ( worst, 4 ).add ( " of a level of its blended corners" ).get ( ) );

}

void tests::ply_reads_pictures_strips_and_face_colors ( check& report ) {

	stock::text root;
	stock::text why;
	stock::list < stock::text > beside;
	models::model shape;

	if ( !report.expect ( os::folder_temp_make ( "lathe-ply", root ) == os::file_error::NONE, "a folder is made" ) )
		return;

	stock::text path = stock::path_join ( root, "scan.ply" );

	assets_png ( stock::path_join ( root, "my skin.png" ), 2, 2, 90 );
	build_write ( root, "scan.ply", "ply\r\nformat ascii 1.0\r\ncomment TextureFile my skin.png\r\nelement vertex 4\r\nproperty float x\r\nproperty float y\r\nproperty float z\r\nelement face 1\r\nproperty list uchar int vertex_index\r\nproperty list uchar float texcoord\r\nend_header\r\n0 0 0\r\n1 0 0\r\n1 1 0\r\n0 1 0\r\n4 0 1 2 3 8 0 0 1 0 1 1 0 0.25\r\n" );
	models::loading_side_files ( path, beside );

	bool opened = models::model_load ( path, shape, why );

	report.expect ( opened, why.get ( ) );
	report.expect ( beside.count ( ) == 1 && beside [ 0 ] == "my skin.png" && shape.parts.count ( ) == 1 && shape.parts [ 0 ].image == 0 && shape.parts [ 0 ].material == "my skin.png", "the picture in a comment is used and goes along" );

	bool placed = false;

	for ( const models::model_vertex& one : shape.vertices )
		placed = placed || ( one.position [ 0 ] == 0.0f && one.position [ 1 ] == 1.0f && one.uv [ 0 ] == 0.0f && one.uv [ 1 ] == 0.75f );

	report.expect ( placed, "corners have places of their own, counted from the bottom" );

	bool striped = ply_open_words ( "ply\nformat ascii 1.0\nelement vertex 5\nproperty float x\nproperty float y\nproperty float z\nelement tristrips 1\nproperty list int int vertex_indices\nend_header\n0 0 0 1 0 0 0 1 0 1 1 0 0 2 0\n8 0 1 2 3 -1 2 3 4\n", shape, why );
	bool facing = striped;

	for ( const models::model_vertex& one : shape.vertices )
		facing = facing && one.normal [ 2 ] > 0.999f;

	report.expect ( striped && shape.indices.count ( ) == 9 && facing, striped ? "a strip turns every second triangle, and -1 starts another" : why.get ( ) );

	bool inked = ply_open_words ( "ply\nformat ascii 1.0\nelement vertex 4\nproperty float x\nproperty float y\nproperty float z\nelement face 2\nproperty list uchar int vertex_indices\nproperty uchar red\nproperty uchar green\nproperty uchar blue\nend_header\n0 0 0 1 0 0 1 1 0 0 1 0\n3 0 1 2 255 0 0\n3 0 2 3 255 0 0\n", shape, why );

	report.expect ( inked && shape.images.empty ( ) && shape.parts [ 0 ].color [ 0 ] == 1.0f && shape.parts [ 0 ].color [ 1 ] == 0.0f, inked ? "faces in one color give a plain material" : why.get ( ) );
	os::folder_remove_tree ( root );

}

void tests::ply_refuses_mistakes ( check& report ) {

	const char* wrong [ 7 ] [ 2 ] = {
		{ "plywood", "it is not a PLY file" },
		{ "ply\nformat ascii 1.0\nelement vertex many\nend_header\n", "line 3 of the PLY header does not read" },
		{ "ply\nformat ascii 1.0\n", "line 3 of the PLY header does not read" },
		{ "ply\nformat ascii 1.0\nelement vertex 9000000\nproperty float x\nproperty float y\nproperty float z\nend_header\n0 0 0\n", "the file ends before the last vertex of 9000000" },
		{ "ply\nformat ascii 1.0\nelement vertex 1\nproperty float x\nproperty float y\nproperty float z\nend_header\n0 0 0 \n", "the file holds points and no faces" },
		{ "ply\nformat ascii 1.0\nelement vertex 1\nproperty float x\nproperty float y\nproperty float z\nelement face 1\nproperty list uchar int vertex_indices\nend_header\n0 0 0\n3 0 0 7\n", "face 1 names point 7 of 1" },
		{ "ply\nformat ascii 1.0\nelement face 1\nproperty list uchar int vertex_indices\nend_header\n3 0 0 7\n", "the faces come before the points" }
	};

	for ( const auto& one : wrong ) {

		models::model shape;
		stock::text why;
		bool refused = !ply_open_words ( one [ 0 ], shape, why ) && why == one [ 1 ];

		report.expect ( refused, why.get ( ) );

	}

}

void tests::ply_survives_damage ( check& report ) {

	stock::random_state random = stock::random_seeded ( 40 );
	stock::list < uint8_t > whole [ 3 ];
	int32_t opened = 0;
	bool sane = true;

	for ( int32_t form = 0; form < 3; form++ )
		ply_bench ( whole [ form ], static_cast < models::ply_form > ( form ) );

	for ( int32_t round = 0; round < PLY_ROUNDS; round++ ) {

		stock::list < uint8_t > broken = whole [ round % 3 ];
		models::model shape;
		stock::text why;

		for ( int32_t i = 0; i < round % 6; i++ )
			broken [ static_cast < int32_t > ( stock::random_range ( random, 0, broken.count ( ) - 1 ) ) ] = static_cast < uint8_t > ( stock::random_range ( random, 0, 255 ) );

		if ( round % 5 == 0 )
			broken.cut ( static_cast < int32_t > ( stock::random_range ( random, 0, broken.count ( ) ) ) );

		if ( models::ply_read ( broken.data ( ), broken.count ( ), stock::text ( ), shape, why ) ) {

			opened++;
			sane = sane && models::model_valid ( shape, why );

		} else {

			sane = sane && !why.empty ( ) && shape.vertices.empty ( );

		}

	}

	report.expect ( sane && opened > 0 && opened < PLY_ROUNDS, stock::writer ( ).number ( opened ).add ( " of " ).number ( PLY_ROUNDS ).add ( " damaged files still open, the rest are refused with a reason" ).get ( ) );

}

void tests::ply_tests ( suite& into ) {

	into.add ( "ply_forms_read_the_same", ply_forms_read_the_same );
	into.add ( "ply_colors_blend_across_a_triangle", ply_colors_blend_across_a_triangle );
	into.add ( "ply_reads_pictures_strips_and_face_colors", ply_reads_pictures_strips_and_face_colors );
	into.add ( "ply_refuses_mistakes", ply_refuses_mistakes );
	into.add ( "ply_survives_damage", ply_survives_damage );

}