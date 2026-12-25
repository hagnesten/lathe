#include "tests/glimpses_tests/glimpses_tests.h"
#include "tests/assets_tests/assets_tests.h"
#include "tests/build_tests/build_tests.h"
#include "tests/fitting_tests/fitting_tests.h"
#include "tests/gpu_reference_tests/gpu_reference_tests.h"
#include "content/cooking/serving/serving.h"
#include "fonts/builtin/pixel/pixel.h"
#include "graphics/pictures/pictures.h"
#include "graphics/glimpses/glimpses.h"
#include "models/materials/materials.h"
#include "os/files/files/files.h"
#include "os/files/folders/folders.h"
#include "sound/formats/packing/packing.h"
#include "stock/essentials/basics/basics.h"
#include "stock/math/scalar/scalar.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/numbers/random/random.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

const uint8_t* tests::glimpses_at ( const image::picture& of, int32_t x, int32_t y ) {

	return of.pixels + ( y * of.width + x ) * 4;

}

int32_t tests::glimpses_covered ( const image::picture& of ) {

	int32_t count = 0;

	for ( int32_t i = 0; i < of.width * of.height; i++ )
		count += of.pixels [ i * 4 + 3 ] == 255 ? 1 : 0;

	return count;

}

void tests::glimpses_draw_a_model ( check& report ) {

	models::model cube;
	image::picture one;
	image::picture two;

	fitting_cube ( cube );

	for ( models::model_vertex& vertex : cube.vertices )
		for ( int32_t k = 0; k < 3; k++ )
			vertex.normal [ k ] = vertex.position [ k ] - 0.5f;

	if ( !report.expect ( graphics::glimpses_model ( cube, 64, one ) && one.width == 64 && one.height == 64, "a cube is drawn 64 pixels a side" ) )
		return;

	report.expect ( glimpses_at ( one, 0, 0 ) [ 3 ] == 0 && glimpses_at ( one, 63, 63 ) [ 3 ] == 0 && glimpses_at ( one, 32, 32 ) [ 3 ] == 255, "with nothing behind it in the corners" );

	int32_t covered = glimpses_covered ( one );

	report.expect ( covered > 64 * 64 / 2 && covered < 64 * 64 * 9 / 10, "and it fills most of its square" );
	report.expect ( glimpses_at ( one, 32, 14 ) [ 0 ] > glimpses_at ( one, 48, 44 ) [ 0 ], "its top lit more than its side" );
	report.expect ( graphics::glimpses_model ( cube, 64, two ) && stock::bytes_equal ( one.pixels, two.pixels, one.bytes ( ) ), "the same each time" );

	for ( models::model_vertex& vertex : cube.vertices )
		vertex.position [ 1 ] = vertex.position [ 1 ] * 20.0f - 5000.0f;

	report.expect ( graphics::glimpses_model ( cube, 64, two ) && glimpses_covered ( two ) > 0, "a thin tower far from the middle still fits" );

}

void tests::glimpses_keep_the_shape_of_a_white_box ( check& report ) {

	models::model cube;
	models::model box;
	image::picture drawn;

	fitting_cube ( cube );

	for ( int32_t i = 0; i + 2 < cube.indices.count ( ); i += 3 ) {

		stock::vector3 at [ 3 ];

		for ( int32_t k = 0; k < 3; k++ ) {

			const float* from = cube.vertices [ static_cast < int32_t > ( cube.indices [ i + k ] ) ].position;

			at [ k ] = { from [ 0 ], from [ 1 ], from [ 2 ] };

		}

		stock::vector3 out = stock::normalize ( stock::cross ( at [ 1 ] - at [ 0 ], at [ 2 ] - at [ 0 ] ) );

		for ( const stock::vector3& corner : at ) {

			models::model_vertex one;
			const float place [ 3 ] = { corner.x, corner.y, corner.z };
			const float away [ 3 ] = { out.x, out.y, out.z };

			stock::bytes_copy ( one.position, place, sizeof ( place ) );
			stock::bytes_copy ( one.normal, away, sizeof ( away ) );
			box.indices.push ( static_cast < uint32_t > ( box.vertices.count ( ) ) );
			box.vertices.push ( one );

		}

	}

	box.parts = cube.parts;

	if ( !report.expect ( graphics::glimpses_model ( box, 64, drawn ), "a white box is drawn" ) )
		return;

	int32_t top = glimpses_at ( drawn, 32, 14 ) [ 0 ];
	int32_t front = glimpses_at ( drawn, 18, 42 ) [ 0 ];
	int32_t side = glimpses_at ( drawn, 48, 42 ) [ 0 ];

	report.expect ( top <= 232 && top - front >= 24 && front - side >= 24 && side >= 90, stock::writer ( ).add ( "its top, front and side are told apart: " ).number ( top ).add ( " " ).number ( front ).add ( " " ).number ( side ).get ( ) );

}

void tests::glimpses_follow_what_a_material_names ( check& report ) {

	stock::text root;
	gpu::device on = reference_device_open ( report );

	if ( !gpu::device_valid ( on ) || !report.expect ( os::folder_temp_make ( "lathe-glimpses", root ) == os::file_error::NONE, "a folder is made for the files" ) )
		return;

	graphics::picture_cache cache;
	content::serving_hold served;
	int32_t middle = ( PICTURES_SIDE / 2 * PICTURES_SIDE + PICTURES_SIDE / 2 ) * 4;
	int32_t width = 0;
	int32_t height = 0;
	stock::list < uint8_t > before;
	stock::list < uint8_t > after;

	root = stock::path_normalize ( root );
	served.open ( root );

	stock::text leaf = stock::path_join ( root, "looks/leaf.material" );
	stock::text parent = stock::path_join ( root, "base/plain.material" );
	stock::text picture = stock::path_join ( root, "art/leaf.png" );

	build_write ( root, "looks/leaf.material", "lathe material 1\nfrom \"base/plain.material\"\npicture \"art/leaf.png\"\n" );
	build_write ( root, "base/plain.material", "lathe material 1\ncolor 1 0 0 1\n" );
	os::folder_create ( stock::path_join ( root, "art" ) );
	assets_png ( picture, 16, 16, 255 );
	report.expect ( graphics::pictures_load ( leaf, PICTURES_SIDE, width, height, before ) && before [ middle ] > before [ middle + 1 ] * 2, "a material finds its parent and its picture from the project's folder" );
	cache.background = true;
	report.expect ( assets_thumbnail_wait ( cache, on, leaf ) == 0, "its tile is drawn" );
	report.same ( graphics::pictures_reload ( cache, on, parent ), 1, "it is drawn again when its parent changes" );
	report.same ( graphics::pictures_reload ( cache, on, picture ), 1, "and when its picture does" );
	report.same ( graphics::pictures_reload ( cache, on, stock::path_join ( root, "art/other.png" ) ), 0, "but not for a file it does not name" );
	report.expect ( assets_thumbnail_wait ( cache, on, leaf ) == 0, "and is there again" );
	assets_png ( picture, 16, 16, 90 );
	report.expect ( graphics::pictures_load ( leaf, PICTURES_SIDE, width, height, after ) && after [ middle ] + 40 < before [ middle ], "darker with a darker picture" );
	graphics::pictures_stop ( cache, on );
	served.close ( );
	os::folder_remove_tree ( root );
	gpu::device_close ( on );

}

void tests::glimpses_wait_for_no_slow_file ( check& report ) {

	stock::list < stock::text > wanted;
	stock::list < stock::text > now;

	for ( int32_t i = 0; i < 20; i++ ) {

		wanted.push ( stock::writer ( ).add ( "model" ).number ( i ).add ( ".glb" ).take ( ) );
		wanted.push ( stock::writer ( ).add ( "picture" ).number ( i ).add ( ".png" ).take ( ) );

	}

	graphics::pictures_batch_pick ( wanted, now );
	report.expect ( now.count ( ) == 20 && now [ 0 ] == "picture19.png" && now [ 19 ] == "picture0.png" && wanted.count ( ) == 20, "pictures go before the files that have to be drawn" );
	now.clear ( );
	graphics::pictures_batch_pick ( wanted, now );
	report.expect ( now.count ( ) == PICTURES_DRAWN_BATCH && now [ 0 ] == "model19.glb" && wanted.count ( ) == 20 - PICTURES_DRAWN_BATCH && wanted.back ( ) == "model11.glb", "which come a few at a time, the last asked for first" );

}

void tests::glimpses_draw_colors_and_pictures ( check& report ) {

	models::model cube;
	models::model_image shown;
	image::picture drawn;
	stock::text root;

	if ( !report.expect ( os::folder_temp_make ( "lathe-glimpses", root ) == os::file_error::NONE, "a temporary folder is made" ) )
		return;

	stock::text picture = stock::path_join ( root, "gray.png" );

	fitting_cube ( cube );
	cube.parts [ 0 ].color [ 1 ] = 0.0f;
	cube.parts [ 0 ].color [ 2 ] = 0.0f;
	graphics::glimpses_model ( cube, 32, drawn );
	report.expect ( glimpses_at ( drawn, 16, 16 ) [ 0 ] > 100 && glimpses_at ( drawn, 16, 16 ) [ 0 ] > glimpses_at ( drawn, 16, 16 ) [ 1 ] * 2, "a red model is red" );
	assets_png ( picture, 16, 16, 0 );
	os::file_load ( picture, shown.bytes );
	cube.images.push ( shown );
	cube.parts [ 0 ].image = 0;

	int32_t before = glimpses_at ( drawn, 16, 16 ) [ 0 ];

	graphics::glimpses_model ( cube, 32, drawn );
	report.expect ( glimpses_at ( drawn, 16, 16 ) [ 0 ] < before, "a dark picture on it makes it dark" );
	cube.parts [ 0 ].image = -1;
	cube.parts [ 0 ].cutout = 0.5f;
	cube.parts [ 0 ].color [ 3 ] = 0.25f;
	graphics::glimpses_model ( cube, 32, drawn );
	report.same ( glimpses_at ( drawn, 16, 16 ) [ 3 ], 0, "what is cut out is not there" );
	cube.parts [ 0 ].cutout = 0.0f;
	graphics::glimpses_model ( cube, 32, drawn );
	report.expect ( glimpses_at ( drawn, 16, 16 ) [ 3 ] > 60 && glimpses_at ( drawn, 16, 16 ) [ 3 ] < 200, "and what is see-through is partly there" );
	os::folder_remove_tree ( root );

}

void tests::glimpses_draw_a_material ( check& report ) {

	stock::text root;
	stock::list < uint8_t > pixels;
	int32_t width = 0;
	int32_t height = 0;

	if ( !report.expect ( os::folder_temp_make ( "lathe-glimpses", root ) == os::file_error::NONE, "a temporary folder is made" ) )
		return;

	stock::text path = stock::path_join ( root, "leaf.material" );
	stock::text broken = stock::path_join ( root, "broken.glb" );
	stock::text why;
	models::material look;

	look.color [ 0 ] = 0.0f;
	look.color [ 2 ] = 0.0f;
	look.set = 1ull << models::material_field_find ( "color" );
	build_write ( root, "leaf.material", models::material_text ( look ).get ( ) );

	bool drawn = graphics::pictures_load ( path, PICTURES_SIDE, width, height, pixels, &why );

	if ( report.expect ( drawn && width == PICTURES_SIDE && height == PICTURES_SIDE, drawn ? "a material is drawn on a ball" : why.get ( ) ) ) {

		const uint8_t* middle = pixels.data ( ) + ( PICTURES_SIDE / 2 * PICTURES_SIDE + PICTURES_SIDE / 2 ) * 4;

		report.expect ( middle [ 1 ] > 100 && middle [ 1 ] > middle [ 0 ] * 2 && middle [ 3 ] == 255 && pixels [ 3 ] == 0, "in its color, round" );

	}

	for ( int32_t k = 0; k < 3; k++ )
		look.color [ k ] = 0.5f;

	look.rough = 1.0f;
	look.set |= 1ull << models::material_field_find ( "rough" );
	build_write ( root, "gray.material", models::material_text ( look ).get ( ) );

	if ( report.expect ( graphics::pictures_load ( stock::path_join ( root, "gray.material" ), PICTURES_SIDE, width, height, pixels, &why ), "a gray material is drawn too" ) ) {

		int32_t gray = pixels [ ( PICTURES_SIDE / 2 * PICTURES_SIDE + PICTURES_SIDE / 2 ) * 4 ];

		report.expect ( gray > 60 && gray <= 128, "no lighter than the color it was given" );

	}

	build_write ( root, "broken.glb", "glTF and then nothing" );
	report.expect ( !graphics::pictures_load ( broken, PICTURES_SIDE, width, height, pixels, &why ) && !why.empty ( ), "a model that cannot be read says why" );
	os::folder_remove_tree ( root );

}

void tests::glimpses_draw_a_font ( check& report ) {

	stock::list < uint8_t > bytes;
	fonts::face font;
	image::picture drawn;

	if ( !report.expect ( fonts::pixel_font_open ( bytes, font ), "a font is there" ) )
		return;

	report.expect ( graphics::glimpses_font ( bytes, 64, drawn ) && drawn.width == 64 && glimpses_covered ( drawn ) > 100 && glimpses_at ( drawn, 0, 0 ) [ 3 ] == 0, "a font is drawn as its letters" );

	for ( int32_t i = 0; i < 400; i++ ) {

		stock::random_state chance = stock::random_seeded ( static_cast < uint64_t > ( i ) + 1 );
		stock::list < uint8_t > hurt = bytes;

		for ( int32_t k = 0; k < 6; k++ )
			hurt [ static_cast < int32_t > ( stock::random_below ( chance, static_cast < uint32_t > ( hurt.count ( ) ) ) ) ] = static_cast < uint8_t > ( stock::random_below ( chance, 256 ) );

		if ( i % 3 == 0 )
			hurt.resize ( static_cast < int32_t > ( stock::random_below ( chance, static_cast < uint32_t > ( hurt.count ( ) ) ) ) );

		graphics::glimpses_font ( hurt, 32, drawn );

	}

}

void tests::glimpses_draw_a_sound ( check& report ) {

	stock::text root;
	stock::text why;
	stock::list < uint8_t > bytes;
	stock::list < stock::text > uses;
	sound::clip heard;
	image::picture drawn;

	if ( !report.expect ( os::folder_temp_make ( "lathe-glimpses", root ) == os::file_error::NONE && heard.make ( 1, 48000, 4800 ), "a folder and a sound are made" ) )
		return;

	for ( int32_t i = 0; i < 4800; i++ )
		heard.plane ( 0 ) [ i ] = i < 2400 ? 0.0f : i % 2 == 0 ? 0.25f : -0.25f;

	stock::text path = stock::path_join ( root, "late.wav" );

	sound::packing_wav ( heard, bytes );
	os::file_replace ( path, bytes.data ( ), bytes.count ( ) );
	report.expect ( graphics::glimpses_takes ( path ) && graphics::glimpses_make ( path, 64, drawn, why, uses ) && drawn.width == 64, why.get ( ) );

	int32_t quiet = 0;
	int32_t loud = 0;

	for ( int32_t y = 0; y < drawn.height; y++ )
		for ( int32_t x = 0; x < drawn.width; x++ )
			( x < 32 ? quiet : loud ) += glimpses_at ( drawn, x, y ) [ 3 ] == 255 ? 1 : 0;

	report.expect ( quiet > 0 && loud > quiet * 5, "the silent half is a thin line and the loud half fills the tile, however quiet the sound is" );
	report.expect ( !graphics::glimpses_takes ( stock::text ( "song.mid" ) ) && !graphics::glimpses_takes ( stock::text ( "beep.tone" ) ), "notes and tones keep their icon" );

	heard.plane ( 0 ) [ 10 ] = stock::float_infinity;
	heard.plane ( 0 ) [ 20 ] = stock::float_nan;
	report.expect ( graphics::glimpses_sound ( heard, 64, drawn ), "samples that are no numbers are passed over" );
	bytes.resize ( 30 );
	os::file_replace ( path, bytes.data ( ), bytes.count ( ) );
	why = stock::text ( );
	report.expect ( !graphics::glimpses_make ( path, 64, drawn, why, uses ) && !why.empty ( ), "a sound cut short is refused with its reason" );
	os::folder_remove_tree ( root );

}

void tests::glimpses_survive_damage ( check& report ) {

	const float odd [ 6 ] = { 0.0f, stock::float_infinity, -stock::float_infinity, stock::float_most, -stock::float_most, stock::float_nan };
	stock::random_state chance = stock::random_seeded ( 21 );
	int32_t sound = 0;

	for ( int32_t round = 0; round < 1000; round++ ) {

		models::model cube;
		image::picture drawn;

		fitting_cube ( cube );

		for ( int32_t k = 0; k < 4; k++ ) {

			models::model_vertex& one = cube.vertices [ static_cast < int32_t > ( stock::random_below ( chance, 8 ) ) ];
			float value = odd [ stock::random_below ( chance, 6 ) ];

			if ( k == 0 )
				one.position [ stock::random_below ( chance, 3 ) ] = value;
			else if ( k == 1 )
				one.normal [ stock::random_below ( chance, 3 ) ] = value;
			else if ( k == 2 )
				one.uv [ stock::random_below ( chance, 2 ) ] = value;
			else
				cube.parts [ 0 ].color [ stock::random_below ( chance, 4 ) ] = value;

		}

		cube.parts [ 0 ].image = static_cast < int32_t > ( stock::random_below ( chance, 4 ) ) - 1;
		sound += !graphics::glimpses_model ( cube, 16, drawn ) || drawn.width == 16 ? 1 : 0;

	}

	report.same ( sound, 1000, "models with numbers that are none are drawn or refused" );

}

void tests::glimpses_tests ( suite& into ) {

	into.add ( "glimpses_draw_a_model", glimpses_draw_a_model );
	into.add ( "glimpses_keep_the_shape_of_a_white_box", glimpses_keep_the_shape_of_a_white_box );
	into.add ( "glimpses_follow_what_a_material_names", glimpses_follow_what_a_material_names );
	into.add ( "glimpses_wait_for_no_slow_file", glimpses_wait_for_no_slow_file );
	into.add ( "glimpses_draw_colors_and_pictures", glimpses_draw_colors_and_pictures );
	into.add ( "glimpses_draw_a_material", glimpses_draw_a_material );
	into.add ( "glimpses_draw_a_font", glimpses_draw_a_font );
	into.add ( "glimpses_draw_a_sound", glimpses_draw_a_sound );
	into.add ( "glimpses_survive_damage", glimpses_survive_damage );

}