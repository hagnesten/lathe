#include "tests/grading_tests/grading_tests.h"
#include "tests/gpu_reference_tests/gpu_reference_tests.h"
#include "tests/gpu_tests/gpu_tests.h"
#include "content/packs/mounting/mounting.h"
#include "content/packs/writing/writing.h"
#include "graphics/offscreen/offscreen.h"
#include "os/files/files/files.h"
#include "os/files/folders/folders.h"
#include "play/drawing/drawing.h"
#include "stock/math/scalar/scalar.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

bool tests::grading_fill ( graphics::canvas& paint, gpu::commands list, void* given ) {

	const grading_case& one = *static_cast < const grading_case* > ( given );
	bool fine = true;

	paint.content_root = one.root;

	for ( int32_t i = 0; fine && i < ( one.ramp ? GRADING_TEST_ACROSS / GRADING_TEST_SIZE : 1 ); i++ ) {

		graphics::scene_view view;

		view.post.grading = one.grading;

		for ( int32_t c = 0; c < 3; c++ )
			view.clear [ c ] = one.ramp ? static_cast < float > ( ( i * 3 + c * 2 ) % 5 ) * 0.25f : one.light [ c ];

		fine = graphics::canvas_scene ( paint, view, static_cast < float > ( i * GRADING_TEST_SIZE ), 0.0f, GRADING_TEST_SIZE, GRADING_TEST_SIZE );

	}

	return fine;

}

bool tests::grading_draw ( check& report, gpu::device on, grading_case& one, stock::list < uint8_t >& pixels ) {

	stock::text why;
	bool drawn = graphics::offscreen_draw ( on, GRADING_TEST_ACROSS, GRADING_TEST_SIZE, nullptr, grading_fill, &one, pixels, why );

	return report.expect ( drawn && pixels.count ( ) == GRADING_TEST_ACROSS * GRADING_TEST_SIZE * 4, why.empty ( ) ? "the scene is drawn" : why.get ( ) );

}

bool tests::grading_shows ( check& report, gpu::device on, grading_case& one, const int32_t* wanted, int32_t off, const char* what ) {

	stock::list < uint8_t > pixels;

	if ( !grading_draw ( report, on, one, pixels ) )
		return false;

	const uint8_t* got = pixels.data ( ) + ( GRADING_TEST_SIZE / 2 * GRADING_TEST_ACROSS + GRADING_TEST_SIZE / 2 ) * 4;
	stock::writer said;

	said.add ( what ).add ( ": " );

	for ( int32_t c = 0; c < 3; c++ )
		said.number ( got [ c ] ).add ( " for " ).number ( wanted [ c ] ).add ( c < 2 ? ", " : "" );

	return report.expect ( stock::abs ( got [ 0 ] - wanted [ 0 ] ) <= off && stock::abs ( got [ 1 ] - wanted [ 1 ] ) <= off && stock::abs ( got [ 2 ] - wanted [ 2 ] ) <= off, said.get ( ) );

}

bool tests::grading_cube_write ( check& report, grading_case& one, const char* words ) {

	if ( one.root.empty ( ) && !report.expect ( os::folder_temp_make ( "lathe-grading", one.root ) == os::file_error::NONE, "a temporary folder is made" ) )
		return false;

	one.grading.table = stock::name ( "look.cube" );

	return report.expect ( os::file_replace ( stock::path_join ( one.root, "look.cube" ), words, stock::length ( words ) ) == os::file_error::NONE, "a color table is written" );

}

void tests::grading_wheels_and_mixer_do_their_sums ( check& report ) {

	gpu::device on = reference_device_open ( report );

	if ( !gpu::device_valid ( on ) )
		return;

	grading_case one;
	const int32_t same [ 3 ] = { 0, 188, 137 };
	const int32_t mixed [ 3 ] = { 188, 188, 0 };
	const int32_t gained [ 3 ] = { 0, 94, 137 };
	const int32_t lifted [ 3 ] = { 51, 188, 137 };
	const int32_t bent [ 3 ] = { 0, 188, 187 };

	one.light [ 1 ] = 0.5f;
	one.light [ 2 ] = 0.25f;
	one.grading.on = true;

	grading_case mixer = one;
	grading_case gain = one;
	grading_case lift = one;
	grading_case gamma = one;

	mixer.grading.mix [ 0 ] [ 0 ] = 0.0f;
	mixer.grading.mix [ 0 ] [ 1 ] = 1.0f;
	mixer.grading.mix [ 2 ] [ 2 ] = 0.0f;
	gain.grading.gain [ 1 ] = 0.5f;
	lift.grading.lift [ 0 ] = 0.2f;
	gamma.grading.gamma [ 2 ] = 2.0f;

	bool fine = grading_shows ( report, on, one, same, 1, "untouched grading changes nothing" ) && grading_shows ( report, on, mixer, mixed, 1, "the mixer makes red from green and drops blue" ) && grading_shows ( report, on, gain, gained, 1, "a gain of one half halves what is shown of green" ) && grading_shows ( report, on, lift, lifted, 1, "a lift of a fifth raises black red to a fifth" ) && grading_shows ( report, on, gamma, bent, 1, "a gamma of two shows blue as its square root" );

	gpu::device_close ( on );
	report.expect ( fine, "every wheel does its own sum" );

}

void tests::grading_turns_colors_by_hue ( check& report ) {

	const float lights [ 5 ] [ 3 ] = { { 0.0f, 0.5f, 0.0f }, { 0.0f, 0.5f, 0.0f }, { 0.0f, 0.5f, 0.0f }, { 0.25f, 0.25f, 0.25f }, { 0.11134f, 0.5f, 0.0f } };
	const float greens [ 5 ] [ 3 ] = { { 60.0f, 1.0f, 1.0f }, { 0.0f, 0.5f, 1.0f }, { 0.0f, 1.0f, 0.5f }, { 90.0f, 0.0f, 0.0f }, { 0.0f, 1.0f, 0.5f } };
	const int32_t wanted [ 5 ] [ 3 ] = { { 0, 188, 188 }, { 67, 161, 67 }, { 0, 94, 0 }, { 137, 137, 137 }, { 70, 141, 0 } };
	const char* said [ 5 ] = { "green turned a sixth of the circle is cyan", "at half strength it is halfway to its own gray", "at half brightness it is halved", "gray has no hue and stays", "a color halfway from yellow to green is changed by half" };
	gpu::device on = reference_device_open ( report );

	if ( !gpu::device_valid ( on ) )
		return;

	for ( int32_t i = 0; i < 5; i++ ) {

		grading_case one;

		stock::bytes_copy ( one.light, lights [ i ], 12 );
		stock::bytes_copy ( one.grading.hues [ 2 ], greens [ i ], 12 );
		one.grading.on = true;
		grading_shows ( report, on, one, wanted [ i ], 1, said [ i ] );

	}

	gpu::device_close ( on );

}

void tests::grading_lamplight_turns_gray ( check& report ) {

	gpu::device on = reference_device_open ( report );

	if ( !gpu::device_valid ( on ) )
		return;

	grading_case one;
	const float lamp [ 3 ] = { 1.84512f, 0.82606f, 0.23325f };
	const int32_t gray [ 3 ] = { 170, 170, 170 };

	for ( int32_t c = 0; c < 3; c++ )
		one.light [ c ] = lamp [ c ] * 0.4f;

	one.grading.on = true;
	one.grading.temperature = 2856.0f;
	grading_shows ( report, on, one, gray, 6, "the light of a 2856 K lamp, standard light A, shows as gray when the white is set to it" );

	stock::list < uint8_t > pixels;

	one.grading.temperature = 6500.0f;
	one.grading.tint = 0.5f;

	for ( float& light : one.light )
		light = 0.4f;

	if ( grading_draw ( report, on, one, pixels ) )
		report.expect ( pixels [ 1 ] + 8 < pixels [ 0 ] && pixels [ 1 ] + 8 < pixels [ 2 ], "a tint above zero takes green out of gray" );

	gpu::device_close ( on );

}

void tests::grading_finds_the_white_of_a_light ( check& report ) {

	const float lights [ 5 ] [ 3 ] = { { 1.84512f, 0.82606f, 0.23325f }, { 0.4f, 0.4f, 0.4f }, { 0.6f, 0.8f, 1.1f }, { 0.02f, 0.016f, 0.009f }, { 0.5f, 0.62f, 0.45f } };
	float temperature = 0.0f;
	float tint = 0.0f;

	for ( const float ( &light ) [ 3 ] : lights ) {

		graphics::grading_settings settings;
		float matrix [ 9 ] = { };
		float shown [ 3 ] = { };
		bool found = graphics::grading_white_find ( light, settings.temperature, settings.tint );

		graphics::grading_matrix ( settings, matrix );

		for ( int32_t i = 0; i < 3; i++ )
			shown [ i ] = matrix [ i * 3 ] * light [ 0 ] + matrix [ i * 3 + 1 ] * light [ 1 ] + matrix [ i * 3 + 2 ] * light [ 2 ];

		float least = stock::min ( shown [ 0 ], stock::min ( shown [ 1 ], shown [ 2 ] ) );
		float most = stock::max ( shown [ 0 ], stock::max ( shown [ 1 ], shown [ 2 ] ) );

		report.expect ( found && most - least < most * 0.005f, stock::writer ( ).add ( "with the white found for it at " ).fixed ( settings.temperature, 0 ).add ( " K and " ).fixed ( settings.tint, 3 ).add ( " a light is gray within half a percent: " ).fixed ( ( most - least ) / most, 5 ).get ( ) );

	}

	bool lamp = graphics::grading_white_find ( lights [ 0 ], temperature, tint );

	report.expect ( lamp && stock::abs ( temperature - 2856.0f ) < 60.0f && stock::abs ( tint + 0.106f ) < 0.02f, stock::writer ( ).add ( "standard light A is found at its 2856 K, and as much less green than daylight as a glowing body is, 0.0053 in y or a tint of -0.106: " ).fixed ( temperature, 0 ).add ( " K, " ).fixed ( tint, 3 ).get ( ) );

	const float leaf [ 3 ] = { 0.05f, 0.9f, 0.05f };

	report.expect ( !graphics::grading_white_find ( leaf, temperature, tint ) && tint == 1.0f, "a green too strong for the tint is said to be out of reach" );

}

bool tests::grading_probe_fill ( graphics::canvas& paint, gpu::commands list, void* given ) {

	grading_probe_case& one = *static_cast < grading_probe_case* > ( given );
	bool fine = true;

	if ( one.frame++ == 0 )
		graphics::probing_ask ( paint.probe, one.x, GRADING_TEST_SIZE * 0.5f );
	else if ( one.state != graphics::probe_state::FOUND && one.state != graphics::probe_state::MISSED )
		one.state = graphics::probing_take ( paint.on, paint.probe, one.light );

	for ( int32_t i = 0; fine && i < 2; i++ ) {

		graphics::scene_view view;

		view.post.exposure = 3.0f;
		view.clear [ 0 ] = i == 0 ? 0.25f : 2.0f;
		view.clear [ 1 ] = i == 0 ? 0.5f : 1.0f;
		view.clear [ 2 ] = i == 0 ? 0.75f : 0.125f;
		fine = graphics::canvas_scene ( paint, view, static_cast < float > ( i * GRADING_TEST_SIZE ), 0.0f, GRADING_TEST_SIZE, GRADING_TEST_SIZE );

	}

	return fine;

}

void tests::grading_reads_the_light_under_a_point ( check& report ) {

	gpu::device on = reference_device_open ( report );

	if ( !gpu::device_valid ( on ) )
		return;

	grading_probe_case cases [ 3 ];
	stock::list < uint8_t > pixels;
	stock::text why;
	bool drawn = true;

	for ( int32_t i = 0; drawn && i < 3; i++ ) {

		cases [ i ].x = static_cast < float > ( i * GRADING_TEST_SIZE ) + 1.0f;
		drawn = graphics::offscreen_draw ( on, GRADING_TEST_ACROSS, GRADING_TEST_SIZE, nullptr, grading_probe_fill, &cases [ i ], pixels, why, 8 );

	}

	gpu::device_close ( on );

	if ( !report.expect ( drawn, why.empty ( ) ? "the scenes are drawn" : why.get ( ) ) )
		return;

	report.expect ( cases [ 0 ].state == graphics::probe_state::FOUND && cases [ 0 ].light [ 0 ] == 0.25f && cases [ 0 ].light [ 1 ] == 0.5f && cases [ 0 ].light [ 2 ] == 0.75f, "a point over the left scene reads its light, before exposure and grading" );
	report.expect ( cases [ 1 ].state == graphics::probe_state::FOUND && cases [ 1 ].light [ 0 ] == 2.0f && cases [ 1 ].light [ 1 ] == 1.0f && cases [ 1 ].light [ 2 ] == 0.125f, "one over the right scene reads that one's, brighter than white" );
	report.expect ( cases [ 2 ].state == graphics::probe_state::MISSED, "and one beside them finds none" );

}

void tests::grading_tones_dark_and_bright_apart ( check& report ) {

	gpu::device on = reference_device_open ( report );

	if ( !gpu::device_valid ( on ) )
		return;

	grading_case one;
	const int32_t red [ 3 ] = { 100, 64, 64 };
	const int32_t less [ 3 ] = { 76, 64, 64 };

	for ( float& light : one.light )
		light = 0.05088f;

	one.grading.on = true;
	one.grading.dark [ 0 ] = 1.0f;
	grading_shows ( report, on, one, red, 1, "a red tone for the dark reaches three quarters into a quarter gray" );
	one.grading.dark [ 0 ] = 0.5f;
	one.grading.bright [ 0 ] = 1.0f;
	grading_shows ( report, on, one, less, 1, "and one for the bright only a quarter" );
	gpu::device_close ( on );

}

void tests::grading_tables_change_colors ( check& report ) {

	gpu::device on = reference_device_open ( report );

	if ( !gpu::device_valid ( on ) )
		return;

	grading_case one;
	const int32_t turned [ 3 ] = { 191, 191, 0 };
	const int32_t half [ 3 ] = { 128, 128, 128 };
	const int32_t left [ 3 ] = { 64, 64, 255 };

	one.light [ 0 ] = 0.05088f;
	one.light [ 1 ] = 0.05088f;
	one.light [ 2 ] = 1.0f;
	one.grading.on = true;

	if ( grading_cube_write ( report, one, "TITLE \"negative\"\r\nLUT_3D_SIZE 2\r\n1 1 1\r\n0 1 1\r\n1 0 1\r\n0 0 1\r\n1 1 0\r\n0 1 0\r\n1 0 0\r\n0 0 0\r\n" ) ) {

		grading_shows ( report, on, one, turned, 1, "a table that turns colors around shows the negative" );
		one.grading.table_share = 0.5f;
		grading_shows ( report, on, one, half, 1, "half of it lands in the middle" );
		one.grading.table_share = 1.0f;
		one.grading.table = stock::name ( "missing.cube" );
		grading_shows ( report, on, one, left, 1, "a table that is not there changes nothing" );

	}

	gpu::device_close ( on );
	os::folder_remove_tree ( one.root );

}

void tests::grading_tables_are_read_from_a_pack ( check& report ) {

	gpu::device on = reference_device_open ( report );

	if ( !gpu::device_valid ( on ) )
		return;

	grading_case one;
	const int32_t turned [ 3 ] = { 191, 191, 0 };
	stock::list < content::billet_source > files;
	content::billet_source table;
	content::billet_report wrote;
	stock::text why;

	one.light [ 0 ] = 0.05088f;
	one.light [ 1 ] = 0.05088f;
	one.light [ 2 ] = 1.0f;
	one.grading.on = true;

	if ( grading_cube_write ( report, one, "LUT_3D_SIZE 2\n1 1 1\n0 1 1\n1 0 1\n0 0 1\n1 1 0\n0 1 0\n1 0 0\n0 0 0\n" ) ) {

		stock::text folder = one.root;
		stock::text pack = stock::path_join ( folder, "game.billet" );

		table.path = stock::text ( "look.cube" );
		table.file = stock::path_join ( folder, table.path );
		files.push ( table );
		one.root = stock::path_join ( folder, "shipped" );
		report.expect ( content::billet_write ( pack, files, nullptr, wrote, why ) && content::mounting_add ( one.root, pack, why ), why.empty ( ) ? "the table is packed" : why.get ( ) );
		grading_shows ( report, on, one, turned, 1, "a table that is only in a shipped game's pack shows the negative" );
		content::mounting_drop ( one.root );
		one.root = folder;

	}

	gpu::device_close ( on );
	os::folder_remove_tree ( one.root );

}
void tests::grading_matches_on_the_graphics_card ( check& report ) {

	gpu_session session;
	grading_case one;
	stock::list < uint8_t > plain;
	stock::list < uint8_t > pixels;
	int32_t worst = 0;

	one.ramp = true;
	one.grading.on = true;
	one.grading.temperature = 4200.0f;
	one.grading.tint = -0.2f;
	one.grading.mix [ 0 ] [ 1 ] = 0.2f;
	one.grading.lift [ 2 ] = 0.05f;
	one.grading.gamma [ 0 ] = 1.3f;
	one.grading.gain [ 1 ] = 0.9f;
	one.grading.dark [ 2 ] = 0.7f;
	one.grading.bright [ 0 ] = 0.65f;
	one.grading.balance = 0.2f;
	one.grading.hues [ 0 ] [ 0 ] = 25.0f;
	one.grading.hues [ 2 ] [ 1 ] = 0.4f;
	one.grading.hues [ 4 ] [ 2 ] = 0.6f;

	gpu::device on = reference_device_open ( report );
	bool drawn = gpu::device_valid ( on ) && grading_cube_write ( report, one, "LUT_1D_SIZE 3\n0 0.1 0\n0.6 0.5 0.4\n1 0.9 1\n" ) && grading_draw ( report, on, one, plain );

	gpu::device_close ( on );

	if ( drawn && gpu_begin ( "grading_matches_on_the_graphics_card", report, session ) ) {

		drawn = grading_draw ( report, session.device, one, pixels );
		gpu_end ( session );

		for ( int32_t i = 0; drawn && i < plain.count ( ); i++ )
			worst = stock::max ( worst, stock::abs ( static_cast < int32_t > ( plain [ i ] ) - static_cast < int32_t > ( pixels [ i ] ) ) );

		stock::writer said;

		said.add ( "all of the grading together gives the same colors on the graphics card, the worst " ).number ( worst ).add ( " apart" );
		report.expect ( drawn && worst <= 1, said.get ( ) );

	}

	os::folder_remove_tree ( one.root );

}

void tests::grading_comes_from_the_camera ( check& report ) {

	world::world game;
	lathe::camera_3d lens;
	lathe::grading_3d look;
	lathe::hues_3d hues;
	play::drawing_eye eye;
	graphics::grading_settings plain;

	world::world_start ( game );

	world::entity camera = world::world_create ( game );
	double at [ 3 ] = { 0.0, 0.0, 5.0 };

	stock::bytes_copy ( world::world_add ( game, camera, game.types.position ), at, 24 );
	stock::bytes_copy ( world::world_add ( game, camera, game.types.camera_3d ), &lens, sizeof ( lathe::camera_3d ) );
	report.expect ( play::drawing_find_eye ( game, eye ) && !eye.post.grading.on, "a camera without grading_3d is not graded" );

	uint8_t* cell = world::world_add ( game, camera, game.types.grading_3d );

	report.expect ( stock::bytes_equal ( cell, &look, sizeof ( lathe::grading_3d ) ), "a new grading_3d holds the values the game header gives it" );
	report.expect ( play::drawing_find_eye ( game, eye ) && eye.post.grading.on && stock::bytes_equal ( eye.post.grading.mix, plain.mix, sizeof ( plain.mix ) ) && stock::bytes_equal ( eye.post.grading.gain, plain.gain, sizeof ( plain.gain ) ) && eye.post.grading.table.empty ( ), "which change nothing" );
	look.green.x = 0.25f;
	look.gain.z = 2.0f;
	look.bright.y = 0.75f;
	stock::bytes_copy ( cell, &look, sizeof ( lathe::grading_3d ) );
	report.expect ( play::drawing_find_eye ( game, eye ) && eye.post.grading.mix [ 1 ] [ 0 ] == 0.25f && eye.post.grading.gain [ 2 ] == 2.0f && eye.post.grading.bright [ 1 ] == 0.75f, "its fields reach the view" );
	hues.blue = { -30.0f, 0.5f, 2.0f };
	stock::bytes_copy ( world::world_add ( game, camera, game.types.hues_3d ), &hues, sizeof ( hues ) );
	report.expect ( play::drawing_find_eye ( game, eye ) && eye.post.grading.hues [ 4 ] [ 0 ] == -30.0f && eye.post.grading.hues [ 4 ] [ 1 ] == 0.5f && eye.post.grading.hues [ 4 ] [ 2 ] == 2.0f && eye.post.grading.gain [ 2 ] == 2.0f, "and hues_3d adds its own beside them" );

}

void tests::grading_cube_files_read ( check& report ) {

	image::cube_table made;
	const char* cube = "# a note\nTITLE \"look\"\nDOMAIN_MIN -1 0 0\nDOMAIN_MAX 1 2 4\n\nLUT_3D_SIZE 2\n0 0 0\n1 0 0\n0 1 0\n1 1 0\n0 0 1\n1 0 1\n0 1 1\n1 1 .5e0";
	const char* curve = "LUT_1D_SIZE 2\nLUT_1D_INPUT_RANGE 0 2\n0 0 1\n1 0.5 0\n";

	report.expect ( image::cube_read ( cube, stock::length ( cube ), made ) && made.size == 2 && made.colors.count ( ) == 24 && made.colors [ 3 ] == 1.0f && made.colors [ 23 ] == 0.5f && made.least [ 0 ] == -1.0f && made.most [ 2 ] == 4.0f, "a cube is read with its range, notes and blank lines skipped" );
	report.expect ( image::cube_read ( curve, stock::length ( curve ), made ) && made.size == CUBE_FROM_CURVE && made.most [ 1 ] == 2.0f, "a curve is read as a cube" );

	int32_t middle = ( 16 + 32 * CUBE_FROM_CURVE + 8 * CUBE_FROM_CURVE * CUBE_FROM_CURVE ) * 3;

	report.expect ( made.colors [ middle ] == 0.5f && made.colors [ middle + 1 ] == 0.5f && made.colors [ middle + 2 ] == 0.75f, "each channel follows its own curve" );

}

void tests::grading_broken_cube_files_say_where ( check& report ) {

	const char* files [ 8 ] = { "", "0 0 0\n", "LUT_3D_SIZE 1\n", "LUT_3D_SIZE 2\n0 0\n", "LUT_3D_SIZE 2\n0 0 0\n", "LUT_1D_SIZE 2\n0 0 0\n1 1 1\n1 1 1\n", "LUT_1D_SIZE 2\nDOMAIN_MAX 0 1 1\n0 0 0\n1 1 1\n", "LUT_3D_SIZE 2\nLUT_1D_SIZE 2\n" };
	const char* said [ 8 ] = { "line 0: no size is given", "line 1: the colors come before the size", "line 1: a cube has 2 to 65 colors a side", "line 2: a color is three numbers", "line 2: there are fewer colors than the size says", "line 4: there are more colors than the size says", "line 4: the range is empty", "line 2: the size is given twice" };

	for ( int32_t i = 0; i < 8; i++ ) {

		image::cube_table made;

		report.expect ( !image::cube_read ( files [ i ], stock::length ( files [ i ] ), made ) && made.problem == said [ i ], stock::writer ( ).add ( "a broken table says " ).add ( said [ i ] ).add ( ", got " ).add ( made.problem ).get ( ) );

	}

}

void tests::grading_tests ( suite& into ) {

	into.add ( "grading_wheels_and_mixer_do_their_sums", grading_wheels_and_mixer_do_their_sums );
	into.add ( "grading_turns_colors_by_hue", grading_turns_colors_by_hue );
	into.add ( "grading_lamplight_turns_gray", grading_lamplight_turns_gray );
	into.add ( "grading_finds_the_white_of_a_light", grading_finds_the_white_of_a_light );
	into.add ( "grading_reads_the_light_under_a_point", grading_reads_the_light_under_a_point );
	into.add ( "grading_tones_dark_and_bright_apart", grading_tones_dark_and_bright_apart );
	into.add ( "grading_tables_change_colors", grading_tables_change_colors );
	into.add ( "grading_tables_are_read_from_a_pack", grading_tables_are_read_from_a_pack );
	into.add ( "grading_matches_on_the_graphics_card", grading_matches_on_the_graphics_card );
	into.add ( "grading_comes_from_the_camera", grading_comes_from_the_camera );
	into.add ( "grading_cube_files_read", grading_cube_files_read );
	into.add ( "grading_broken_cube_files_say_where", grading_broken_cube_files_say_where );

}