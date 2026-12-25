#include "tests/lampshades_tests/lampshades_tests.h"
#include "tests/gpu_reference_tests/gpu_reference_tests.h"
#include "tests/gpu_tests/gpu_tests.h"
#include "tests/living_tests/living_tests.h"
#include "content/packs/mounting/mounting.h"
#include "content/packs/writing/writing.h"
#include "image/tga/tga.h"
#include "os/files/files/files.h"
#include "os/files/folders/folders.h"
#include "play/drawing/drawing.h"
#include "stock/math/inverse_trigonometry/inverse_trigonometry.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/trigonometry/trigonometry.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

bool tests::lampshades_begin ( check& report, materials_case& one ) {

	if ( !materials_begin ( report, one ) )
		return false;

	one.light.output = MESH_OUTPUT_LIT;
	one.items.push ( materials_pane ( "wall.material", 2.0f, 0.0f ) );

	for ( int32_t c = 0; c < 3; c++ )
		one.light.sun_color [ c ] = 0.0f;

	return report.expect ( materials_write ( one, "wall.material", "lathe material 1\nrough 1.0\n" ), "a wall is made to throw light on" );

}

bool tests::lampshades_quarters ( const materials_case& one, const char* name ) {

	image::picture made;
	stock::list < uint8_t > file;

	made.create ( 64, 64, image::layout::RGBA8 );

	for ( int32_t y = 0; y < 64; y++ ) {

		for ( int32_t x = 0; x < 64; x++ ) {

			uint8_t color [ 4 ] = { 255, 0, 0, 255 };

			if ( y >= 32 ) {

				color [ 0 ] = x < 32 ? 0 : 255;
				color [ 1 ] = x < 32 ? 0 : 255;
				color [ 2 ] = 255;

			} else if ( x >= 32 ) {

				color [ 0 ] = 0;
				color [ 1 ] = 255;

			}

			stock::bytes_copy ( made.row ( y ) + x * 4, color, 4 );

		}

	}

	return image::tga_write ( made, file ) && os::file_replace ( stock::path_join ( one.root, name ), file.data ( ), file.count ( ) ) == os::file_error::NONE;

}

bool tests::lampshades_even_profile ( const materials_case& one, const char* name ) {

	stock::writer words;

	words.add ( "IESNA:LM-63-2002\n[TEST] an even surface\nTILT=NONE\n1 1000 1 91 1 1 2 0 0 0\n1 1 10\n" );

	for ( int32_t i = 0; i <= 90; i++ )
		words.number ( i ).letter ( i % 10 == 9 ? '\n' : ' ' );

	words.add ( "\n0\n" );

	for ( int32_t i = 0; i <= 90; i++ )
		words.fixed ( stock::cos ( i * stock::pi / 180.0 ) * 500.0, 4 ).letter ( i % 10 == 9 ? '\n' : ' ' );

	return materials_write ( one, name, words.get ( ) );

}

graphics::mesh_lamp& tests::lampshades_lamp ( materials_case& one, int32_t kind, const char* shade, float away ) {

	graphics::mesh_lamp made;

	made.kind = kind;
	made.position [ 2 ] = away;
	made.range = 1000.0f;
	made.outer = stock::cos ( stock::atan ( 1.0f ) );
	made.inner = made.outer;
	made.shade = stock::name ( shade );
	one.light.lamps.clear ( );
	one.light.lamps.push ( made );

	return one.light.lamps [ 0 ];

}

bool tests::lampshades_near ( const stock::list < uint8_t >& pixels, int32_t x, int32_t y, int32_t red, int32_t green, int32_t blue ) {

	const uint8_t* at = pixels.data ( ) + ( y * MATERIALS_TEST_SIZE + x ) * 4;

	return ( at [ 0 ] > 60 ) == ( red > 0 ) && ( at [ 1 ] > 60 ) == ( green > 0 ) && ( at [ 2 ] > 60 ) == ( blue > 0 );

}

bool tests::lampshades_quartered ( check& report, const stock::list < uint8_t >& pixels, const char* what ) {

	const int32_t close = MATERIALS_TEST_SIZE / 2 - 3;
	const int32_t past = MATERIALS_TEST_SIZE / 2 + 2;
	stock::writer said;

	said.add ( what ).add ( ": " );

	for ( int32_t i = 0; i < 4; i++ ) {

		const uint8_t* at = pixels.data ( ) + ( ( i < 2 ? close : past ) * MATERIALS_TEST_SIZE + ( i % 2 == 0 ? close : past ) ) * 4;

		said.number ( at [ 0 ] ).letter ( ' ' ).number ( at [ 1 ] ).letter ( ' ' ).number ( at [ 2 ] ).add ( i < 3 ? ", " : "" );

	}

	return report.expect ( lampshades_near ( pixels, close, close, 1, 0, 0 ) && lampshades_near ( pixels, past, close, 0, 1, 0 ) && lampshades_near ( pixels, close, past, 0, 0, 1 ) && lampshades_near ( pixels, past, past, 1, 1, 1 ), said.get ( ) );

}

void tests::lampshades_profiles_read ( check& report ) {

	const char* quarter = "IESNA:LM-63-1995\r\n[TEST] 1\r\nTILT=INCLUDE\r\n1\r\n2\r\n0 90\r\n1 0.9\r\n1 -1 2.0 3 2 1 1 0.5 0.5 0\r\n0.5 1.0 40\r\n0 45 90\r\n0, 90\r\n100 80 0\r\n100 40 20\r\n";
	const char* half = "TILT=NONE\n1 1000 1 2 3 1 2 0 0 0 1 1 1\n0 180\n0 90 180\n10 10 30 30 50 50\n";
	const char* sideways = "TILT=NONE\n1 1000 1 2 3 1 2 0 0 0 1 1 1\n0 180\n90 180 270\n10 10 30 30 50 50\n";
	image::luminaire read;

	if ( report.expect ( image::luminaire_read ( quarter, stock::length ( quarter ), read ), read.problem.get ( ) ) ) {

		report.expect ( read.peak == 100.0f && image::luminaire_candelas ( read, 0.0f, 0.0f ) == 100.0f, "the multiplier of 2 and the ballast's 0.5 both count" );
		report.expect ( stock::abs ( image::luminaire_candelas ( read, 45.0f, 45.0f ) - 60.0f ) < 0.001f, "halfway between 80 and 40 candelas is 60" );
		report.expect ( stock::abs ( image::luminaire_candelas ( read, 67.5f, 0.0f ) - 40.0f ) < 0.001f && image::luminaire_candelas ( read, 91.0f, 0.0f ) == 0.0f, "between angles it is a straight line, and past the last there is no light" );
		report.expect ( image::luminaire_candelas ( read, 45.0f, 135.0f ) == image::luminaire_candelas ( read, 45.0f, 45.0f ) && image::luminaire_candelas ( read, 45.0f, 270.0f ) == 40.0f && image::luminaire_candelas ( read, 45.0f, 180.0f ) == 80.0f, "a quarter is mirrored into the other three" );

	}

	if ( report.expect ( image::luminaire_read ( half, stock::length ( half ), read ), read.problem.get ( ) ) )
		report.expect ( image::luminaire_candelas ( read, 90.0f, 270.0f ) == 30.0f && image::luminaire_candelas ( read, 90.0f, 180.0f ) == 50.0f && image::luminaire_candelas ( read, 90.0f, 315.0f ) == 20.0f, "half a turn is mirrored into the other half" );

	if ( report.expect ( image::luminaire_read ( sideways, stock::length ( sideways ), read ), read.problem.get ( ) ) )
		report.expect ( image::luminaire_candelas ( read, 90.0f, 90.0f ) == 10.0f && image::luminaire_candelas ( read, 90.0f, 0.0f ) == 30.0f && image::luminaire_candelas ( read, 90.0f, 45.0f ) == 20.0f && image::luminaire_candelas ( read, 90.0f, 315.0f ) == 40.0f, "and one from 90 to 270 is mirrored across the other plane" );

}

void tests::lampshades_aimed_profiles_read ( check& report ) {

	const char* upright = "TILT=NONE\n1 1000 1 3 3 3 2 0 0 0 1 1 1\n-20 0 20\n-40 0 40\n1 2 3\n4 10 6\n7 8 9\n";
	const char* tipped = "TILT=NONE\n1 1000 1 3 3 2 2 0 0 0 1 1 1\n-20 0 20\n-40 0 40\n1 2 3\n4 10 6\n7 8 9\n";
	const char* mirrored = "TILT=NONE\n1 1000 1 2 2 2 2 0 0 0 1 1 1\n0 30\n0 40\n10 2\n4 1\n";
	const float turn = stock::pi_float / 180.0f;
	image::luminaire read;

	for ( int32_t i = 0; i < 2; i++ ) {

		const char* file = i == 0 ? upright : tipped;

		if ( !report.expect ( image::luminaire_read ( file, stock::length ( file ), read ), read.problem.empty ( ) ? "an aimed profile is read" : read.problem.get ( ) ) )
			return;

		float right = i == 0 ? stock::sin ( 40.0f * turn ) * stock::cos ( 20.0f * turn ) : stock::sin ( 40.0f * turn );
		float up = i == 0 ? stock::sin ( 20.0f * turn ) : stock::cos ( 40.0f * turn ) * stock::sin ( 20.0f * turn );
		float down = stock::acos ( stock::sqrt ( 1.0f - right * right - up * up ) ) / turn;
		float around = stock::atan2 ( up, right ) / turn;

		report.expect ( image::luminaire_candelas ( read, 0.0f, 0.0f ) == 10.0f && image::luminaire_candelas ( read, 40.0f, 0.0f ) == 8.0f && image::luminaire_candelas ( read, 20.0f, 90.0f ) == 6.0f, "its middle, 40 degrees to the right and 20 up are where they were measured" );
		report.expect ( stock::abs ( image::luminaire_candelas ( read, down - 0.01f, around ) - 9.0f ) < 0.02f, stock::writer ( ).add ( i == 0 ? "of type A, 40 across and then 20 up" : "of type B, 20 up and then 40 across" ).add ( " meets the last candela, 9: " ).fixed ( image::luminaire_candelas ( read, down - 0.01f, around ), 3 ).get ( ) );
		report.expect ( image::luminaire_candelas ( read, 60.0f, 0.0f ) == 0.0f, "and past its last angle there is no light" );

	}

	if ( report.expect ( image::luminaire_read ( mirrored, stock::length ( mirrored ), read ), read.problem.empty ( ) ? "one from 0 is read" : read.problem.get ( ) ) )
		report.expect ( stock::abs ( image::luminaire_candelas ( read, 20.0f, 180.0f ) - 7.0f ) < 0.001f && stock::abs ( image::luminaire_candelas ( read, 15.0f, 270.0f ) - 6.0f ) < 0.001f, "and mirrored to the left and down" );

}

void tests::lampshades_profiles_dim_when_they_lean ( check& report ) {

	const char* file = "TILT=INCLUDE\n1\n3\n0 45 90\n1 0.8 0.5\n1 1000 1 2 1 1 2 0 0 0 1 1 1\n0 90\n0\n10 5\n";
	image::luminaire read;

	if ( !report.expect ( image::luminaire_read ( file, stock::length ( file ), read ) && read.tilts.count ( ) == 3, read.problem.empty ( ) ? "a table of tilts is read" : read.problem.get ( ) ) )
		return;

	graphics::mesh_drawer drawer;
	graphics::mesh_lamp lamp;
	const float ways [ 3 ] [ 3 ] = { { 0.0f, -1.0f, 0.0f }, { 0.0f, -0.92387953f, -0.38268343f }, { 1.0f, 0.0f, 0.0f } };
	const float wanted [ 3 ] = { 1.0f, 0.9f, 0.5f };

	graphics::lampshades_want ( drawer, stock::name ( "lamp.ies" ) );
	drawer.lampshades [ 0 ].loaded = true;
	drawer.lampshades [ 0 ].profile = true;
	drawer.lampshades [ 0 ].tilts = read.tilts;
	drawer.lampshades [ 0 ].shares = read.shares;
	lamp.shade = stock::name ( "lamp.ies" );

	for ( int32_t i = 0; i < 3; i++ ) {

		float row [ 24 ] = { };

		row [ 4 ] = 1.0f;
		stock::bytes_copy ( lamp.toward, ways [ i ], sizeof ( lamp.toward ) );
		graphics::lampshades_lamp ( drawer, lamp, row );
		report.expect ( stock::abs ( row [ 4 ] - wanted [ i ] ) < 0.0001f, stock::writer ( ).add ( "leaning " ).fixed ( i * 22.5 * ( i == 2 ? 2 : 1 ), 1 ).add ( " degrees from straight down it gives " ).fixed ( row [ 4 ], 4 ).add ( " for " ).fixed ( wanted [ i ], 1 ).get ( ) );

	}

}

void tests::lampshades_broken_profiles_say_why ( check& report ) {

	const char* files [ 9 ] [ 2 ] = {

		{ "IESNA:LM-63-2002\n1 2 3\n", "TILT" },
		{ "TILT=NONE\n1 1000 1 2 1 1\n", "13 numbers" },
		{ "TILT=NONE\n1 1000 1 1 1 1 2 0 0 0 1 1 1\n0\n0\n5\n", "2 to 2048" },
		{ "TILT=NONE\n1 1000 1 2 1 4 2 0 0 0 1 1 1\n0 90\n0\n5 5\n", "type A, B or C" },
		{ "TILT=NONE\n1 1000 1 2 1 1 2 0 0 0 1 1 1\n0 90\n0\n5\n", "ends before" },
		{ "TILT=NONE\n1 1000 1 2 1 1 2 0 0 0 1 1 1\n90 0\n0\n5 5\n", "do not rise" },
		{ "TILT=NONE\n1 1000 1 2 2 1 2 0 0 0 1 1 1\n0 90\n0 45\n5 5 5 5\n", "horizontal angles" },
		{ "TILT=NONE\n1 1000 1 2 1 2 2 0 0 0 1 1 1\n0 90\n-120\n5 5\n", "out of range" },
		{ "TILT=NONE\n1 1000 1 2 1 1 2 0 0 0 1 1 1\n0 90\n0\n0 0\n", "no light" }

	};

	for ( const char* const ( &file ) [ 2 ] : files ) {

		image::luminaire read;

		report.expect ( !image::luminaire_read ( file [ 0 ], stock::length ( file [ 0 ] ), read ) && read.candelas.empty ( ) && read.problem.find ( file [ 1 ] ) >= 0, read.problem.empty ( ) ? file [ 1 ] : read.problem.get ( ) );

	}

}

void tests::lampshades_spots_throw_pictures ( check& report ) {

	materials_case one;
	gpu::device on = reference_device_open ( report );

	if ( !gpu::device_valid ( on ) || !lampshades_begin ( report, one ) )
		return;

	stock::list < uint8_t > pixels;

	lampshades_lamp ( one, MESH_LAMP_SPOT, "quarters.tga", 1.0f );

	if ( report.expect ( lampshades_quarters ( one, "quarters.tga" ), "a picture of four colors is written" ) && materials_draw ( report, on, one, pixels ) )
		lampshades_quartered ( report, pixels, "a picture in front of a spot light lands upright on the wall" );

	graphics::mesh_lamp& lamp = one.light.lamps [ 0 ];

	lamp.across [ 0 ] = 0.0f;
	lamp.across [ 1 ] = 1.0f;

	if ( materials_draw ( report, on, one, pixels ) )
		report.expect ( lampshades_near ( pixels, 29, 29, 0, 1, 0 ) && lampshades_near ( pixels, 34, 29, 1, 1, 1 ) && lampshades_near ( pixels, 29, 34, 1, 0, 0 ) && lampshades_near ( pixels, 34, 34, 0, 0, 1 ), "and turns a quarter to the left with the lamp" );

	lampshades_lamp ( one, MESH_LAMP_SPOT, "missing.png", 1.0f );

	if ( materials_draw ( report, on, one, pixels ) )
		report.expect ( lampshades_near ( pixels, 29, 29, 1, 1, 1 ) && lampshades_near ( pixels, 34, 34, 1, 1, 1 ), "a lamp whose picture is not there shines without it" );

	gpu::device_close ( on );
	os::folder_remove_tree ( one.root );

}

void tests::lampshades_points_throw_pictures_all_around ( check& report ) {

	materials_case one;
	gpu::device on = reference_device_open ( report );

	if ( !gpu::device_valid ( on ) || !lampshades_begin ( report, one ) )
		return;

	stock::list < uint8_t > pixels;
	graphics::mesh_lamp& lamp = lampshades_lamp ( one, MESH_LAMP_POINT, "quarters.tga", 1.0f );

	if ( report.expect ( lampshades_quarters ( one, "quarters.tga" ), "a picture of four colors is written" ) && materials_draw ( report, on, one, pixels ) )
		lampshades_quartered ( report, pixels, "a picture around a point light has its middle straight ahead" );

	lamp.toward [ 2 ] = 1.0f;
	lamp.across [ 0 ] = -1.0f;

	if ( materials_draw ( report, on, one, pixels ) )
		report.expect ( lampshades_near ( pixels, 29, 29, 0, 1, 0 ) && lampshades_near ( pixels, 34, 29, 1, 0, 0 ) && lampshades_near ( pixels, 29, 34, 1, 1, 1 ) && lampshades_near ( pixels, 34, 34, 0, 0, 1 ), "and its left and right edges meet behind it" );

	gpu::device_close ( on );
	os::folder_remove_tree ( one.root );

}

void tests::lampshades_suns_repeat_pictures ( check& report ) {

	materials_case one;
	gpu::device on = reference_device_open ( report );

	if ( !gpu::device_valid ( on ) || !lampshades_begin ( report, one ) )
		return;

	stock::list < uint8_t > near;
	stock::list < uint8_t > far;

	one.light.sun_shade = stock::name ( "quarters.tga" );
	one.light.sun_tile [ 0 ] = 1.0f;
	one.light.sun_tile [ 1 ] = 2.0f;

	for ( int32_t c = 0; c < 3; c++ )
		one.light.sun_color [ c ] = 1.0f;

	if ( report.expect ( lampshades_quarters ( one, "quarters.tga" ), "a picture of four colors is written" ) && materials_draw ( report, on, one, near ) ) {

		lampshades_quartered ( report, near, "a sun's picture has its middle where the sun stands" );
		report.expect ( lampshades_near ( near, 10, 10, 0, 1, 0 ) && lampshades_near ( near, 22, 10, 1, 0, 0 ) && lampshades_near ( near, 42, 10, 0, 1, 0 ) && lampshades_near ( near, 54, 10, 1, 0, 0 ), "and comes again every meter across and every two up" );

	}

	one.light.origin [ 0 ] = 4000000.25;
	one.light.origin [ 1 ] = -3000000.0;
	one.light.sun_place [ 0 ] = 0.25;

	if ( materials_draw ( report, on, one, far ) )
		report.expect ( materials_apart ( near, far ) <= 1, stock::writer ( ).add ( "5000 km away it falls the same, within " ).number ( materials_apart ( near, far ) ).add ( " of 255" ).get ( ) );

	gpu::device_close ( on );
	os::folder_remove_tree ( one.root );

}

void tests::lampshades_profiles_keep_their_lumens ( check& report ) {

	materials_case one;
	gpu::device on = reference_device_open ( report );

	if ( !gpu::device_valid ( on ) || !lampshades_begin ( report, one ) )
		return;

	const int32_t kinds [ 2 ] = { MESH_LAMP_POINT, MESH_LAMP_SPOT };
	const int32_t middle = ( MATERIALS_TEST_SIZE / 2 * MATERIALS_TEST_SIZE + MATERIALS_TEST_SIZE / 2 ) * 4;
	const float lumens = 2.0f;

	report.expect ( lampshades_even_profile ( one, "even.ies" ), "the profile of an evenly glowing surface is written" );

	for ( int32_t kind : kinds ) {

		stock::list < uint8_t > shaded;
		stock::list < uint8_t > plain;
		graphics::mesh_lamp& lamp = lampshades_lamp ( one, kind, "even.ies", 1.0f );
		float turn = kind == MESH_LAMP_POINT ? 4.0f * stock::pi_float : 2.0f * stock::pi_float * ( 1.0f - lamp.outer );

		lamp.real = true;
		lamp.spread = turn / ( 4.0f * stock::pi_float );

		for ( float& part : lamp.color )
			part = lumens / turn;

		bool drawn = materials_draw ( report, on, one, shaded );

		lamp.shade = stock::name ( );

		for ( float& part : lamp.color )
			part = lumens / stock::pi_float;

		if ( drawn && materials_draw ( report, on, one, plain ) )
			report.expect ( plain [ middle ] > 60 && stock::abs ( shaded [ middle ] - plain [ middle ] ) <= 1, stock::writer ( ).add ( "an even surface sends its lumens over pi straight ahead: " ).number ( shaded [ middle ] ).add ( " for " ).number ( plain [ middle ] ).get ( ) );

	}

	gpu::device_close ( on );
	os::folder_remove_tree ( one.root );

}

bool tests::lampshades_beam_profile ( const materials_case& one, const char* name ) {

	return materials_write ( one, name, "IESNA:LM-63-2002\n[TEST] a narrow beam\nTILT=NONE\n1 1000 1 5 1 1 2 0 0 0\n1 1 10\n0 10 15 20 90\n0\n500 500 0 0 0\n" );

}

void tests::lampshades_panels_take_profiles ( check& report ) {

	materials_case one;
	gpu::device on = reference_device_open ( report );

	if ( !gpu::device_valid ( on ) || !lampshades_begin ( report, one ) )
		return;

	const int32_t middle = ( MATERIALS_TEST_SIZE / 2 * MATERIALS_TEST_SIZE + MATERIALS_TEST_SIZE / 2 ) * 4;
	const int32_t aside = ( MATERIALS_TEST_SIZE / 2 * MATERIALS_TEST_SIZE + 2 ) * 4;
	graphics::mesh_lamp& lamp = lampshades_lamp ( one, MESH_LAMP_PANEL, "", 1.0f );
	stock::list < uint8_t > plain;

	report.expect ( lampshades_even_profile ( one, "even.ies" ) && lampshades_beam_profile ( one, "beam.ies" ), "an even profile and a narrow one are written" );
	lamp.half_wide = 0.1f;
	lamp.half_high = 0.1f;
	lamp.real = true;

	for ( float& part : lamp.color )
		part = 20.0f;

	bool drawn = materials_draw ( report, on, one, plain );

	for ( int32_t i = 0; drawn && i < 2; i++ ) {

		stock::list < uint8_t > even;
		stock::list < uint8_t > beam;
		stock::writer said;
		int32_t most = 0;

		lamp.spread = i == 0 ? 0.0f : 1.0f;
		lamp.shade = stock::name ( "even.ies" );
		drawn = materials_draw ( report, on, one, even );
		lamp.shade = stock::name ( "beam.ies" );
		drawn = drawn && materials_draw ( report, on, one, beam );

		if ( !drawn )
			break;

		for ( int32_t k = 0; k < plain.count ( ); k++ )
			most = stock::max ( most, stock::abs ( plain [ k ] - even [ k ] ) );

		said.add ( i == 0 ? "in candelas" : "in lumens" ).add ( ", an even profile leaves a panel as it is, off by at most " ).number ( most ).add ( ", and a beam gives " ).number ( beam [ middle ] ).add ( " ahead and " ).number ( beam [ aside ] ).add ( " aside for " ).number ( plain [ middle ] ).add ( " and " ).number ( plain [ aside ] );
		report.expect ( plain [ middle ] > 40 && plain [ aside ] > 10 && most <= 2 && beam [ aside ] <= 1 && ( i == 0 ? stock::abs ( beam [ middle ] - plain [ middle ] ) <= 2 : beam [ middle ] > plain [ middle ] + 20 ), said.get ( ) );

	}

	gpu::device_close ( on );
	os::folder_remove_tree ( one.root );

}

void tests::lampshades_are_read_from_a_pack_and_again ( check& report ) {

	materials_case one;
	gpu::device on = reference_device_open ( report );

	if ( !gpu::device_valid ( on ) || !lampshades_begin ( report, one ) )
		return;

	const char* names [ 2 ] = { "quarters.tga", "wall.material" };
	stock::list < content::billet_source > files;
	content::billet_report wrote;
	stock::list < uint8_t > pixels;
	stock::text folder = one.root;
	stock::text pack = stock::path_join ( folder, "game.billet" );
	stock::text why;

	report.expect ( lampshades_quarters ( one, "quarters.tga" ), "a picture of four colors is written" );
	lampshades_lamp ( one, MESH_LAMP_SPOT, "quarters.tga", 1.0f );

	for ( const char* name : names ) {

		content::billet_source file;

		file.path = stock::text ( name );
		file.file = stock::path_join ( folder, file.path );
		files.push ( file );

	}

	one.root = stock::path_join ( folder, "shipped" );

	if ( report.expect ( content::billet_write ( pack, files, nullptr, wrote, why ) && content::mounting_add ( one.root, pack, why ), why.empty ( ) ? "the picture is packed" : why.get ( ) ) && materials_draw ( report, on, one, pixels ) )
		lampshades_quartered ( report, pixels, "a picture that is only in a shipped game's pack is thrown" );

	content::mounting_drop ( one.root );

	graphics::mesh_drawer drawer;
	stock::name path ( "quarters.tga" );

	drawer.content_root = folder;
	graphics::lampshades_want ( drawer, path );
	drawer.lampshades [ 0 ].loaded = true;
	report.expect ( graphics::meshes_reload ( drawer, stock::path_join ( folder, "quarters.tga" ) ) == 1 && !drawer.lampshades [ 0 ].loaded, "a picture that changes on disk is read again" );

	for ( int32_t i = 1; i <= LAMPSHADES_MOST; i++ )
		graphics::lampshades_want ( drawer, stock::name ( stock::writer ( ).number ( i ).add ( ".png" ).get ( ) ) );

	report.expect ( drawer.lampshades.count ( ) == LAMPSHADES_MOST && drawer.lampshades [ 0 ].path == path, "no more than 64 are kept while all are in use" );
	drawer.lampshades [ 5 ].wanted = false;
	graphics::lampshades_want ( drawer, stock::name ( "new.png" ) );
	report.expect ( drawer.lampshades [ 5 ].path == stock::name ( "new.png" ), "and a new one takes the place of one no light uses" );
	gpu::device_close ( on );
	os::folder_remove_tree ( folder );

}

void tests::lampshades_come_from_the_component ( check& report ) {

	world::world game;
	graphics::mesh_light light;
	const double place [ 3 ] = { 3.0, 4.0, 5.0 };
	const uint32_t kinds [ 3 ] = { lathe::LIGHT_3D_SUN, lathe::LIGHT_3D_POINT, lathe::LIGHT_3D_SPOT };

	world::world_start ( game );

	for ( uint32_t kind : kinds ) {

		lathe::light_3d made;
		world::entity one = world::world_create ( game );

		made.kind = kind;
		made.unit = lathe::LIGHT_3D_LUMENS;
		made.cone = 120.0f;
		made.inner = 120.0f;
		made.size = { 20.0f, 10.0f };
		world::store_text_set ( game.data, reinterpret_cast < world::store_handle& > ( made.shade ), "leaves.png" );
		stock::bytes_copy ( world::world_add ( game, one, game.types.position ), place, 24 );
		stock::bytes_copy ( world::world_add ( game, one, game.types.light_3d ), &made, sizeof ( made ) );

	}

	play::drawing_light ( game, { }, { }, light );
	report.expect ( light.sun_shade == stock::name ( "leaves.png" ) && light.sun_tile [ 0 ] == 20.0f && light.sun_tile [ 1 ] == 10.0f && light.sun_place [ 1 ] == 4.0 && light.sun_across [ 0 ] == 1.0f, "a sun takes its picture, its size and its place" );

	if ( !report.same ( light.lamps.count ( ), 2, "both lamps are read" ) )
		return;

	for ( const graphics::mesh_lamp& lamp : light.lamps )
		report.expect ( lamp.shade == stock::name ( "leaves.png" ) && stock::abs ( lamp.spread - ( lamp.kind == MESH_LAMP_POINT ? 1.0f : 0.25f ) ) < 0.0001f, "each lamp takes its picture and the share of all directions its lumens fill, a quarter for a cone of 120 degrees" );

}

float tests::lampshades_light_apart ( const stock::list < uint8_t >& a, const stock::list < uint8_t >& b ) {

	float worst = 0.0f;

	for ( int32_t i = 0; i < a.count ( ); i += 4 ) {

		float least [ 4 ] = { 0.0f, 0.0f, 0.0f, 1.0f };
		float most [ 4 ] = { 0.0f, 0.0f, 0.0f, 1.0f };
		float low [ 4 ];
		float high [ 4 ];

		for ( int32_t c = 0; c < 3; c++ ) {

			least [ c ] = ( static_cast < float > ( stock::min ( a [ i + c ], b [ i + c ] ) ) + 0.5f ) / 255.0f;
			most [ c ] = stock::max ( ( static_cast < float > ( stock::max ( a [ i + c ], b [ i + c ] ) ) - 0.5f ) / 255.0f, 0.0f );

		}

		gpu::format_srgb_light ( least, low );
		gpu::format_srgb_light ( most, high );

		for ( int32_t c = 0; c < 3; c++ )
			worst = stock::max ( worst, high [ c ] - low [ c ] );

	}

	return worst;

}
bool tests::lampshades_draw_each ( check& report, gpu::device on, materials_case& one, stock::list < uint8_t >* pixels ) {

	one.light.sun_shade = stock::name ( );
	one.light.sun_color [ 0 ] = 0.0f;
	one.light.sun_color [ 1 ] = 0.0f;
	lampshades_lamp ( one, MESH_LAMP_SPOT, "quarters.tga", 1.0f );

	bool fine = materials_draw ( report, on, one, pixels [ 0 ] );

	lampshades_lamp ( one, MESH_LAMP_POINT, "even.ies", 0.7f );
	fine = fine && materials_draw ( report, on, one, pixels [ 1 ] );

	graphics::mesh_lamp& panel = lampshades_lamp ( one, MESH_LAMP_PANEL, "beam.ies", 1.0f );

	panel.half_wide = 0.3f;
	panel.half_high = 0.2f;

	for ( float& part : panel.color )
		part = 3.0f;

	fine = fine && materials_draw ( report, on, one, pixels [ 3 ] );
	one.light.lamps.clear ( );
	one.light.sun_shade = stock::name ( "quarters.tga" );
	one.light.sun_tile [ 0 ] = 0.1f;
	one.light.sun_color [ 0 ] = 1.0f;
	one.light.sun_color [ 1 ] = 1.0f;

	return fine && materials_draw ( report, on, one, pixels [ 2 ] );

}

void tests::lampshades_match_on_the_graphics_card ( check& report ) {

	gpu_session session;
	materials_case one;
	stock::list < uint8_t > plain [ 4 ];
	stock::list < uint8_t > pixels [ 4 ];

	bool written = lampshades_begin ( report, one ) && lampshades_quarters ( one, "quarters.tga" ) && lampshades_even_profile ( one, "even.ies" ) && lampshades_beam_profile ( one, "beam.ies" );
	gpu::device on = reference_device_open ( report );
	bool drawn = written && gpu::device_valid ( on ) && lampshades_draw_each ( report, on, one, plain );

	gpu::device_close ( on );

	if ( drawn && gpu_begin ( "lampshades_match_on_the_graphics_card", report, session ) ) {

		drawn = lampshades_draw_each ( report, session.device, one, pixels );
		gpu_end ( session );

		if ( drawn ) {

			int32_t spot = materials_apart ( plain [ 0 ], pixels [ 0 ] );
			int32_t profile = materials_apart ( plain [ 1 ], pixels [ 1 ] );
			int32_t panel = materials_apart ( plain [ 3 ], pixels [ 3 ] );
			float sun = lampshades_light_apart ( plain [ 2 ], pixels [ 2 ] ) * 256.0f;

			report.expect ( panel <= 3, stock::writer ( ).add ( "a panel shining by a profile is within " ).number ( panel ).add ( " of 255 of the processor's" ).get ( ) );

			report.expect ( spot <= 3 && profile <= 3, stock::writer ( ).add ( "a spot's picture is within " ).number ( spot ).add ( " of 255 of the processor's and a profile within " ).number ( profile ).get ( ) );
			report.expect ( sun <= 3.0f, stock::writer ( ).add ( "a sun's picture repeated every 3 pixels is, past the rounding of what is stored, within " ).fixed ( sun, 2 ).add ( " of the 256 steps a card blends in, where across, down and between sizes may each be one off" ).get ( ) );

		}

	}

	os::folder_remove_tree ( one.root );

}

bool tests::lampshades_live ( check& report, materials_case& one ) {

	const char* paint =
		"float4 live ( float4 before, live_place at ) {\n"
		"\tfloat3 made = float3 ( 1, 0, 0 );\n"
		"\tif ( at.uv.x > 0.5 )\n"
		"\t\tmade = float3 ( 0, 1, 0 );\n"
		"\tif ( at.uv.y > 0.5 )\n"
		"\t\tmade = float3 ( 0, 0, 1 );\n"
		"\tif ( at.uv.x > 0.5 && at.uv.y > 0.5 )\n"
		"\t\tmade = float3 ( 1, 1, 1 );\n"
		"\treturn float4 ( made, at.count == 0u ? 1.0 : 0.0 );\n"
		"}\n";

	if ( !lampshades_begin ( report, one ) || !report.expect ( materials_write ( one, "quarters.shade", paint ), "a live picture of four colors is written" ) )
		return false;

	living_add ( one, "quarters.shade", 0.0f, 64, 1.0f );
	lampshades_lamp ( one, MESH_LAMP_SPOT, "live:pond", 1.0f );

	return true;

}

void tests::lampshades_shine_through_live_pictures ( check& report ) {

	materials_case one;
	stock::list < uint8_t > pixels;
	gpu::device on = reference_device_open ( report );

	if ( gpu::device_valid ( on ) && lampshades_live ( report, one ) ) {

		if ( materials_draw ( report, on, one, pixels ) )
			lampshades_quartered ( report, pixels, "a picture painted by code lands upright on the wall" );

		one.light.time = 1.0f;

		if ( materials_draw ( report, on, one, pixels ) )
			report.expect ( lampshades_near ( pixels, 29, 29, 0, 0, 0 ) && lampshades_near ( pixels, 34, 34, 0, 0, 0 ), "a second later the code has made it clear, and no light comes through" );

		one.living.clear ( );
		lampshades_lamp ( one, MESH_LAMP_SPOT, "live:nothing", 1.0f );

		if ( materials_draw ( report, on, one, pixels ) )
			report.expect ( lampshades_near ( pixels, 29, 29, 1, 1, 1 ) && lampshades_near ( pixels, 34, 34, 1, 1, 1 ), "a lamp whose live picture nothing makes shines without it" );

	}

	gpu::device_close ( on );
	os::folder_remove_tree ( one.root );

}

void tests::lampshades_shine_through_graphs ( check& report ) {

	const char* graph =
		"lathe wires 1\n"
		"@1 live 600 0\n"
		"@1 color from @2\n"
		"@2 add 400 0\n"
		"@2 a from @3 three\n"
		"@2 b from @6\n"
		"@3 join 200 0\n"
		"@3 x from @4\n"
		"@4 above 0 0\n"
		"@4 a from @5 x\n"
		"@5 split -200 0\n"
		"@5 all from @7\n"
		"@6 times 200 200\n"
		"@6 a from @8 red\n"
		"@6 b 0 0 1\n"
		"@7 spot -400 0\n"
		"@8 before 0 200\n";
	materials_case one;
	stock::list < uint8_t > pixels;
	gpu::device on = reference_device_open ( report );

	if ( gpu::device_valid ( on ) && lampshades_begin ( report, one ) && report.expect ( materials_write ( one, "half.wires", graph ), "a graph that paints light is written" ) ) {

		living_add ( one, "half.wires", 0.0f, 64, 1.0f );
		lampshades_lamp ( one, MESH_LAMP_SPOT, "live:pond", 1.0f );

		if ( materials_draw ( report, on, one, pixels ) )
			report.expect ( lampshades_near ( pixels, 26, 32, 0, 0, 0 ) && lampshades_near ( pixels, 37, 32, 1, 0, 0 ), "its right half shines red and its left half not" );

		one.light.time = 1.0f;

		if ( materials_draw ( report, on, one, pixels ) )
			report.expect ( lampshades_near ( pixels, 26, 32, 0, 0, 0 ) && lampshades_near ( pixels, 37, 32, 1, 0, 1 ), "a step later the red it held has added blue" );

	}

	gpu::device_close ( on );
	os::folder_remove_tree ( one.root );

}

void tests::lampshades_live_ones_match_on_the_graphics_card ( check& report ) {

	gpu_session session;
	materials_case one;
	stock::list < uint8_t > plain;
	stock::list < uint8_t > pixels;
	gpu::device on = reference_device_open ( report );
	bool drawn = gpu::device_valid ( on ) && lampshades_live ( report, one ) && materials_draw ( report, on, one, plain );

	gpu::device_close ( on );

	if ( drawn && gpu_begin ( "lampshades_live_ones_match_on_the_graphics_card", report, session ) ) {

		drawn = materials_draw ( report, session.device, one, pixels );
		gpu_end ( session );

		if ( drawn ) {

			int32_t apart = materials_apart ( plain, pixels );

			report.expect ( apart <= 3, stock::writer ( ).add ( "light through a live picture is within " ).number ( apart ).add ( " of 255 of the processor's" ).get ( ) );

		}

	}

	os::folder_remove_tree ( one.root );

}

void tests::lampshades_tests ( suite& into ) {

	into.add ( "lampshades_profiles_read", lampshades_profiles_read );
	into.add ( "lampshades_aimed_profiles_read", lampshades_aimed_profiles_read );
	into.add ( "lampshades_profiles_dim_when_they_lean", lampshades_profiles_dim_when_they_lean );
	into.add ( "lampshades_broken_profiles_say_why", lampshades_broken_profiles_say_why );
	into.add ( "lampshades_spots_throw_pictures", lampshades_spots_throw_pictures );
	into.add ( "lampshades_points_throw_pictures_all_around", lampshades_points_throw_pictures_all_around );
	into.add ( "lampshades_suns_repeat_pictures", lampshades_suns_repeat_pictures );
	into.add ( "lampshades_profiles_keep_their_lumens", lampshades_profiles_keep_their_lumens );
	into.add ( "lampshades_panels_take_profiles", lampshades_panels_take_profiles );
	into.add ( "lampshades_are_read_from_a_pack_and_again", lampshades_are_read_from_a_pack_and_again );
	into.add ( "lampshades_come_from_the_component", lampshades_come_from_the_component );
	into.add ( "lampshades_match_on_the_graphics_card", lampshades_match_on_the_graphics_card );
	into.add ( "lampshades_shine_through_live_pictures", lampshades_shine_through_live_pictures );
	into.add ( "lampshades_shine_through_graphs", lampshades_shine_through_graphs );
	into.add ( "lampshades_live_ones_match_on_the_graphics_card", lampshades_live_ones_match_on_the_graphics_card );

}