#include "tests/tds_tests/tds_tests.h"
#include "tests/assets_tests/assets_tests.h"
#include "image/output/output.h"
#include "models/loading/loading.h"
#include "models/tds/tds.h"
#include "os/files/files/files.h"
#include "os/files/folders/folders.h"
#include "stock/essentials/endian/endian.h"
#include "stock/math/scalar/scalar.h"
#include "stock/numbers/random/random.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

int32_t tests::tds_begin ( stock::list < uint8_t >& out, int32_t kind ) {

	image::put_le16 ( out, static_cast < uint32_t > ( kind ) );
	image::put_le32 ( out, 0 );

	return out.count ( ) - TDS_HEAD;

}

void tests::tds_end ( stock::list < uint8_t >& out, int32_t from ) {

	stock::write_le32 ( out.data ( ) + from + 2, static_cast < uint32_t > ( out.count ( ) - from ) );

}

void tests::tds_word ( stock::list < uint8_t >& out, const char* word ) {

	image::put_bytes ( out, word, stock::length ( word ) + 1 );

}

void tests::tds_reals ( stock::list < uint8_t >& out, const float* values, int32_t count ) {

	image::put_bytes ( out, reinterpret_cast < const char* > ( values ), count * 4 );

}

void tests::tds_bench ( stock::list < uint8_t >& out ) {

	const float points [ 12 ] = { 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 1.0f, 1.0f, 0.0f, 1.0f, 0.0f, -1.0f };
	const float places [ 8 ] = { 0.0f, 0.0f, 1.0f, 0.0f, 1.0f, 1.0f, 0.0f, 1.0f };
	const uint32_t corners [ 6 ] = { 0, 1, 2, 1, 3, 2 };

	out.clear ( );

	int32_t file = tds_begin ( out, TDS_FILE );
	int32_t scene = tds_begin ( out, TDS_SCENE );
	int32_t look = tds_begin ( out, TDS_LOOK );
	int32_t part = tds_begin ( out, TDS_LOOK_NAME );

	tds_word ( out, "Paint" );
	tds_end ( out, part );
	part = tds_begin ( out, TDS_LOOK_COLOR );

	int32_t inner = tds_begin ( out, TDS_COLOR_BYTE );

	out.push ( uint8_t { 255 } );
	out.push ( uint8_t { 0 } );
	out.push ( uint8_t { 51 } );
	tds_end ( out, inner );
	tds_end ( out, part );
	part = tds_begin ( out, TDS_LOOK_CLEAR );
	inner = tds_begin ( out, TDS_PERCENT_WHOLE );
	image::put_le16 ( out, 25 );
	tds_end ( out, inner );
	tds_end ( out, part );
	tds_end ( out, look );
	look = tds_begin ( out, TDS_LOOK );
	part = tds_begin ( out, TDS_LOOK_NAME );
	tds_word ( out, "Brick" );
	tds_end ( out, part );
	part = tds_begin ( out, TDS_LOOK_IMAGE );
	inner = tds_begin ( out, TDS_IMAGE_FILE );
	tds_word ( out, "D:\\MAPS\\BRICK.PNG" );
	tds_end ( out, inner );
	tds_end ( out, part );
	tds_end ( out, look );

	int32_t object = tds_begin ( out, TDS_OBJECT );

	tds_word ( out, "Corner" );

	int32_t mesh = tds_begin ( out, TDS_MESH );

	part = tds_begin ( out, TDS_POINTS );
	image::put_le16 ( out, 4 );
	tds_reals ( out, points, 12 );
	tds_end ( out, part );
	part = tds_begin ( out, TDS_PLACES );
	image::put_le16 ( out, 4 );
	tds_reals ( out, places, 8 );
	tds_end ( out, part );
	part = tds_begin ( out, TDS_FACES );
	image::put_le16 ( out, 2 );

	for ( int32_t i = 0; i < 6; i++ ) {

		image::put_le16 ( out, corners [ i ] );

		if ( i % 3 == 2 )
			image::put_le16 ( out, 7 );

	}

	const char* names [ 2 ] = { "Paint", "Brick" };

	for ( int32_t i = 0; i < 2; i++ ) {

		inner = tds_begin ( out, TDS_FACE_LOOK );
		tds_word ( out, names [ i ] );
		image::put_le16 ( out, 1 );
		image::put_le16 ( out, static_cast < uint32_t > ( i ) );
		tds_end ( out, inner );

	}

	inner = tds_begin ( out, TDS_SMOOTHING );
	image::put_le32 ( out, 1 );
	image::put_le32 ( out, 1 );
	tds_end ( out, inner );
	tds_end ( out, part );
	tds_end ( out, mesh );
	tds_end ( out, object );
	tds_end ( out, scene );
	tds_end ( out, file );

}

void tests::tds_reads_meshes_and_materials ( check& report ) {

	stock::text root;
	stock::text why;
	stock::list < uint8_t > file;
	stock::list < stock::text > beside;
	models::model shape;

	if ( !report.expect ( os::folder_temp_make ( "lathe-3ds", root ) == os::file_error::NONE, "a folder is made" ) )
		return;

	stock::text path = stock::path_join ( root, "CORNER.3DS" );

	tds_bench ( file );
	os::file_save ( path, file );
	assets_png ( stock::path_join ( root, "BRICK.PNG" ), 2, 2, 120 );
	models::loading_side_files ( path, beside );
	report.expect ( beside.count ( ) == 1 && beside [ 0 ] == "BRICK.PNG", "the picture it names is found beside it" );

	bool opened = models::model_load ( path, shape, why );

	if ( report.expect ( opened, why.get ( ) ) && report.expect ( shape.parts.count ( ) == 2 && shape.indices.count ( ) == 6 && shape.nodes.count ( ) == 1 && shape.nodes [ 0 ].name == "Corner", "a named mesh with a part for each material" ) ) {

		report.expect ( shape.parts [ 0 ].material == "Paint" && shape.parts [ 0 ].color [ 0 ] == 1.0f && stock::abs ( shape.parts [ 0 ].color [ 2 ] - 0.2f ) < 0.0001f && shape.parts [ 0 ].color [ 3 ] == 0.75f, "color and clearness come from the material" );
		report.expect ( shape.parts [ 1 ].image >= 0, "and its picture" );
		report.expect ( shape.low [ 1 ] == -1.0f && shape.high [ 1 ] == 0.0f && shape.low [ 2 ] == -1.0f && shape.high [ 0 ] == 1.0f, "Z up becomes Y up" );

	}

	os::folder_remove_tree ( root );

}

void tests::tds_smooths_by_groups ( check& report ) {

	stock::list < uint8_t > file;
	models::model smooth;
	models::model flat;
	stock::text why;

	tds_bench ( file );

	bool opened = models::tds_read ( file.data ( ), file.count ( ), stock::text ( ), smooth, why );

	file [ file.count ( ) - 4 ] = 2;
	opened = models::tds_read ( file.data ( ), file.count ( ), stock::text ( ), flat, why ) && opened;
	report.expect ( opened, why.get ( ) );

	bool even = true;
	bool sharp = true;

	for ( const models::model_vertex& one : smooth.vertices )
		if ( one.position [ 0 ] == 1.0f && one.position [ 1 ] == 0.0f )
			even = even && stock::abs ( one.normal [ 0 ] - one.normal [ 1 ] ) < 0.0001f && one.normal [ 0 ] > 0.7f;

	for ( const models::model_vertex& one : flat.vertices )
		sharp = sharp && stock::max ( stock::abs ( one.normal [ 0 ] ), stock::abs ( one.normal [ 1 ] ) ) > 0.999f;

	report.expect ( even, "faces that share a smoothing group share their normals" );
	report.expect ( sharp, "faces that do not are flat" );

}

void tests::tds_survives_damage ( check& report ) {

	stock::random_state random = stock::random_seeded ( 3 );
	stock::list < uint8_t > whole;
	int32_t opened = 0;
	bool sane = true;

	tds_bench ( whole );

	for ( int32_t round = 0; round < TDS_ROUNDS; round++ ) {

		stock::list < uint8_t > broken = whole;
		models::model shape;
		stock::text why;

		for ( int32_t i = 0; i < 1 + round % 6; i++ )
			broken [ static_cast < int32_t > ( stock::random_range ( random, 0, broken.count ( ) - 1 ) ) ] = static_cast < uint8_t > ( stock::random_range ( random, 0, 255 ) );

		if ( round % 4 == 0 )
			broken.cut ( static_cast < int32_t > ( stock::random_range ( random, 0, broken.count ( ) ) ) );

		if ( models::tds_read ( broken.data ( ), broken.count ( ), stock::text ( ), shape, why ) ) {

			opened++;
			sane = sane && models::model_valid ( shape, why );

		} else {

			sane = sane && !why.empty ( ) && shape.vertices.empty ( );

		}

	}

	report.expect ( sane && opened > 0 && opened < TDS_ROUNDS, stock::writer ( ).number ( opened ).add ( " of " ).number ( TDS_ROUNDS ).add ( " damaged files still open, the rest are refused with a reason" ).get ( ) );

}

void tests::tds_tests ( suite& into ) {

	into.add ( "tds_reads_meshes_and_materials", tds_reads_meshes_and_materials );
	into.add ( "tds_smooths_by_groups", tds_smooths_by_groups );
	into.add ( "tds_survives_damage", tds_survives_damage );

}