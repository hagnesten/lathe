#include "tests/bending_tests/bending_tests.h"
#include "tests/figure_tools/figure_tools.h"
#include "tests/gpu_reference_tests/gpu_reference_tests.h"
#include "tests/gpu_tests/gpu_tests.h"
#include "tests/skinning_tests/skinning_tests.h"
#include "tests/traced_tests/traced_tests.h"
#include "image/transfer/transfer.h"
#include "models/gltf/gltf.h"
#include "os/files/files/files.h"
#include "os/files/folders/folders.h"
#include "stock/math/matrices/matrices.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/transforms/transforms.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

bool tests::bending_files ( const materials_case& one ) {

	stock::list < uint8_t > file;
	stock::list < float > positions;
	stock::list < float > normals;
	stock::list < float > posed;
	stock::list < float > moves;
	stock::list < uint16_t > indices;
	models::model arm;
	figure_gltf made;
	stock::writer rest;
	stock::text why;

	figure_arm ( FIGURE_GLOWING, file );

	if ( os::file_replace ( stock::path_join ( one.root, "arm.glb" ), file.data ( ), file.count ( ) ) != os::file_error::NONE || !models::gltf_read ( file.data ( ), file.count ( ), stock::text ( ), arm, why ) )
		return false;

	figure_arm_points ( positions, normals, indices );
	skinning_posed ( arm, "Bend", 1.0f, posed );
	figure_static ( posed, indices, FIGURE_GLOWING, file );

	if ( os::file_replace ( stock::path_join ( one.root, "posed.glb" ), file.data ( ), file.count ( ) ) != os::file_error::NONE )
		return false;

	moves = arm.morphs [ 0 ].positions;
	posed = positions;

	for ( int32_t i = 0; i < posed.count ( ) && i < moves.count ( ); i++ )
		posed [ i ] += moves [ i ];

	figure_static ( posed, indices, FIGURE_GLOWING, file );

	if ( os::file_replace ( stock::path_join ( one.root, "bulged.glb" ), file.data ( ), file.count ( ) ) != os::file_error::NONE )
		return false;

	int32_t count = positions.count ( ) / 3;
	int32_t points = figure_accessor ( made, positions.data ( ), positions.count ( ) * 4, FIGURE_FLOAT, count, "VEC3" );
	int32_t moved = figure_accessor ( made, moves.data ( ), moves.count ( ) * 4, FIGURE_FLOAT, count, "VEC3" );
	int32_t listed = figure_accessor ( made, indices.data ( ), indices.count ( ) * 2, FIGURE_UNSIGNED_SHORT, indices.count ( ), "SCALAR" );

	rest.add ( "\"materials\": [ " ).add ( FIGURE_GLOWING ).add ( " ], " );
	rest.add ( "\"meshes\": [ { \"primitives\": [ { \"attributes\": { \"POSITION\": " ).number ( points ).add ( " }, \"indices\": " ).number ( listed ).add ( ", \"material\": 0, \"targets\": [ { \"POSITION\": " ).number ( moved ).add ( " } ] } ], \"weights\": [ 1 ] } ], \"nodes\": [ { \"mesh\": 0 } ], \"scenes\": [ { \"nodes\": [ 0 ] } ], \"scene\": 0" );
	figure_finish ( made, rest.get ( ), file );

	return os::file_replace ( stock::path_join ( one.root, "morphed.glb" ), file.data ( ), file.count ( ) ) == os::file_error::NONE;

}

void tests::bending_thing ( materials_case& one, const char* file, const char* clip, float time ) {

	graphics::mesh_item& thing = one.items [ one.items.count ( ) - 1 ];
	bool lit = one.light.sun_traced;
	stock::matrix4 place = stock::translation ( lit ? stock::vector3 { -2.4f, -1.0f, 2.0f } : stock::vector3 { 0.0f, -1.0f, 4.0f } );

	thing = graphics::mesh_item ( );
	stock::bytes_copy ( thing.model, &place, 64 );
	thing.file = stock::text ( file );
	thing.animated = clip != nullptr;
	thing.clip = stock::text ( clip ? clip : "" );
	thing.clip_time = time;
	thing.loop = false;

}

void tests::bending_shade ( materials_case& one ) {

	one.items [ 0 ].metal = 0.0f;
	one.mirror.rays = 0.0f;
	one.mirror.strength = 0.0f;
	one.light.sun [ 0 ] = 1.2f;
	one.light.sun [ 1 ] = 0.0f;
	one.light.sun [ 2 ] = -1.0f;
	one.light.sun_shadows = true;
	one.light.sun_traced = true;

	for ( int32_t c = 0; c < 3; c++ ) {

		one.light.sun_color [ c ] = 1.0f;
		one.light.ambient [ c ] = 0.1f;

	}

}

int32_t tests::bending_differ ( const stock::list < uint8_t >& a, const stock::list < uint8_t >& b, int32_t step ) {

	int32_t wrong = 0;

	for ( int32_t i = 0; i < a.count ( ) && i < b.count ( ); i += 4 )
		wrong += stock::abs ( a [ i ] - b [ i ] ) > step ? 1 : 0;

	return wrong;

}

double tests::bending_worst ( const stock::list < uint8_t >& a, const stock::list < uint8_t >& b ) {

	double worst = 0.0;

	for ( int32_t i = 0; i < a.count ( ) && i < b.count ( ); i += 4 )
		worst = stock::max ( worst, stock::abs ( image::srgb_to_linear ( a [ i ] / 255.0 ) - image::srgb_to_linear ( b [ i ] / 255.0 ) ) );

	return worst;

}

int32_t tests::bending_covered ( const stock::list < uint8_t >& pixels ) {

	int32_t covered = 0;

	for ( int32_t i = 0; i < pixels.count ( ); i += 4 )
		covered += pixels [ i ] > 128 ? 1 : 0;

	return covered;

}

void tests::bending_same ( check& report, const char* what, const stock::list < uint8_t >& bent, const stock::list < uint8_t >& still, const stock::list < uint8_t >& straight ) {

	int32_t covered = bending_covered ( still );
	int32_t wrong = bending_differ ( bent, still, 4 );
	int32_t turned = bending_differ ( bent, straight, 4 );

	report.expect ( covered > 60 && covered < MATERIALS_TEST_SIZE * MATERIALS_TEST_SIZE - 60 && wrong <= 2, stock::writer ( ).add ( what ).add ( " matches a still model of the same shape in all but " ).number ( wrong ).add ( " pixels, " ).number ( covered ).add ( " of them bright" ).get ( ) );
	report.expect ( turned > 20, stock::writer ( ).add ( what ).add ( " differs from the model at rest in " ).number ( turned ).add ( " pixels" ).get ( ) );

}

void tests::bending_shows_posed_models_in_mirrors ( check& report ) {

	materials_case one;
	stock::list < uint8_t > pixels [ 3 ];
	gpu::device on = reference_device_open ( report );

	if ( gpu::device_valid ( on ) && traced_begin ( report, one ) && report.expect ( bending_files ( one ), "the arms are written" ) ) {

		bending_thing ( one, "arm.glb", "Bend", 1.0f );
		bool drawn = materials_draw ( report, on, one, pixels [ 0 ], BENDING_TEST_FRAMES );
		bending_thing ( one, "posed.glb", nullptr, 0.0f );
		drawn = drawn && materials_draw ( report, on, one, pixels [ 1 ], BENDING_TEST_FRAMES );
		bending_thing ( one, "arm.glb", "Bend", 0.0f );
		drawn = drawn && materials_draw ( report, on, one, pixels [ 2 ], BENDING_TEST_FRAMES );

		if ( drawn )
			bending_same ( report, "a bent arm in a mirror", pixels [ 0 ], pixels [ 1 ], pixels [ 2 ] );

	}

	gpu::device_close ( on );
	os::folder_remove_tree ( one.root );

}

void tests::bending_shows_morphed_models_in_mirrors ( check& report ) {

	materials_case one;
	stock::list < uint8_t > pixels [ 4 ];
	gpu::device on = reference_device_open ( report );

	if ( gpu::device_valid ( on ) && traced_begin ( report, one ) && report.expect ( bending_files ( one ), "the arms are written" ) ) {

		bending_thing ( one, "arm.glb", "Flex", 1.0f );
		bool drawn = materials_draw ( report, on, one, pixels [ 0 ], BENDING_TEST_FRAMES );
		bending_thing ( one, "bulged.glb", nullptr, 0.0f );
		drawn = drawn && materials_draw ( report, on, one, pixels [ 1 ], BENDING_TEST_FRAMES );
		bending_thing ( one, "arm.glb", "Flex", 0.0f );
		drawn = drawn && materials_draw ( report, on, one, pixels [ 2 ], BENDING_TEST_FRAMES );
		bending_thing ( one, "morphed.glb", nullptr, 0.0f );
		drawn = drawn && materials_draw ( report, on, one, pixels [ 3 ], BENDING_TEST_FRAMES );

		if ( drawn ) {

			int32_t bulge = bending_differ ( pixels [ 1 ], pixels [ 2 ], 4 );

			report.expect ( bulge > 4, stock::writer ( ).add ( "the bulge shows in " ).number ( bulge ).add ( " pixels of the mirror" ).get ( ) );
			report.expect ( bending_differ ( pixels [ 0 ], pixels [ 1 ], 4 ) <= 2, stock::writer ( ).add ( "a morphed arm with bones matches the still one in all but " ).number ( bending_differ ( pixels [ 0 ], pixels [ 1 ], 4 ) ).add ( " pixels" ).get ( ) );
			report.expect ( bending_differ ( pixels [ 3 ], pixels [ 1 ], 4 ) <= 2, stock::writer ( ).add ( "a morphed model without bones matches it in all but " ).number ( bending_differ ( pixels [ 3 ], pixels [ 1 ], 4 ) ).add ( " pixels" ).get ( ) );

		}

	}

	gpu::device_close ( on );
	os::folder_remove_tree ( one.root );

}

void tests::bending_follows_a_playing_clip ( check& report ) {

	materials_case one;
	stock::list < uint8_t > pixels [ 3 ];
	gpu::device on = reference_device_open ( report );

	if ( gpu::device_valid ( on ) && traced_begin ( report, one ) && report.expect ( bending_files ( one ), "the arms are written" ) ) {

		bending_thing ( one, "arm.glb", "Bend", 1.0f - 8.0f * 0.0009765625f );
		one.playing = 0.0009765625f;
		bool drawn = materials_draw ( report, on, one, pixels [ 1 ], BENDING_TEST_PLAYED );
		bending_thing ( one, "arm.glb", "Bend", 0.0f );
		one.playing = 0.0f;
		drawn = drawn && materials_draw ( report, on, one, pixels [ 2 ], BENDING_TEST_FRAMES );
		bending_thing ( one, "arm.glb", "Bend", 0.0f );
		one.playing = 0.125f;
		drawn = drawn && materials_draw ( report, on, one, pixels [ 0 ], BENDING_TEST_PLAYED );

		if ( drawn ) {

			double worst = bending_worst ( pixels [ 0 ], pixels [ 1 ] );
			double rest = bending_worst ( pixels [ 1 ], pixels [ 2 ] );

			report.expect ( worst < 0.05, stock::writer ( ).add ( "an arm that bent all the way while it was watched in a mirror ends within " ).fixed ( worst, 3 ).add ( " of the light of one that only made the end of that move, at every pixel" ).get ( ) );
			report.expect ( rest > 0.9, stock::writer ( ).add ( "where the arm at rest is off by up to " ).fixed ( rest, 3 ).get ( ) );

		}

	}

	gpu::device_close ( on );
	os::folder_remove_tree ( one.root );

}

void tests::bending_stays_steady_in_mirrors ( check& report ) {

	materials_case one;
	stock::list < uint8_t > pixels [ 4 ];
	stock::list < uint8_t > all;
	gpu::device on = reference_device_open ( report );

	if ( gpu::device_valid ( on ) && traced_begin ( report, one ) && report.expect ( bending_files ( one ), "the arms are written" ) ) {

		double worst = 0.0;

		bending_thing ( one, "arm.glb", "Bend", 1.0f );

		bool drawn = materials_draw ( report, on, one, all, BENDING_TEST_STEADY + 3, 4 );

		for ( int32_t i = 0; drawn && i < 4; i++ )
			pixels [ i ].add ( all.data ( ) + all.count ( ) / 4 * i, all.count ( ) / 4 );

		for ( int32_t i = 1; drawn && i < 4; i++ )
			worst = stock::max ( worst, bending_worst ( pixels [ i ], pixels [ i - 1 ] ) );

		report.expect ( drawn && worst < 0.1, stock::writer ( ).add ( "a still arm in a sharp mirror changes by at most " ).fixed ( worst, 3 ).add ( " of its light from one frame to the next" ).get ( ) );

	}

	gpu::device_close ( on );
	os::folder_remove_tree ( one.root );

}

void tests::bending_casts_traced_shadows ( check& report ) {

	materials_case one;
	stock::list < uint8_t > pixels [ 3 ];
	gpu::device on = reference_device_open ( report );

	if ( gpu::device_valid ( on ) && traced_begin ( report, one ) && report.expect ( bending_files ( one ) && materials_write ( one, "ground.material", "lathe material 1\nrough 1.0\n" ), "the arms and a plain wall are written" ) ) {

		bending_shade ( one );
		bending_thing ( one, "arm.glb", "Bend", 1.0f );
		bool drawn = materials_draw ( report, on, one, pixels [ 0 ], BENDING_TEST_FRAMES );
		bending_thing ( one, "posed.glb", nullptr, 0.0f );
		drawn = drawn && materials_draw ( report, on, one, pixels [ 1 ], BENDING_TEST_FRAMES );
		bending_thing ( one, "arm.glb", "Bend", 0.0f );
		drawn = drawn && materials_draw ( report, on, one, pixels [ 2 ], BENDING_TEST_FRAMES );

		if ( drawn )
			bending_same ( report, "the traced shadow of a bent arm", pixels [ 0 ], pixels [ 1 ], pixels [ 2 ] );

	}

	gpu::device_close ( on );
	os::folder_remove_tree ( one.root );

}

void tests::bending_matches_on_the_graphics_card ( check& report ) {

	gpu_session session;
	materials_case one;
	stock::list < uint8_t > pixels [ 2 ];
	gpu::device on = reference_device_open ( report );
	bool drawn = gpu::device_valid ( on ) && traced_begin ( report, one ) && report.expect ( bending_files ( one ), "the arms are written" );

	if ( drawn )
		bending_thing ( one, "arm.glb", "Bend", 1.0f );

	drawn = drawn && materials_draw ( report, on, one, pixels [ 0 ], BENDING_TEST_FRAMES );
	gpu::device_close ( on );

	if ( drawn && gpu_begin ( "bending_matches_on_the_graphics_card", report, session ) ) {

		bool traces = gpu::device_features ( session.device ).ray_tracing;

		drawn = !traces || materials_draw ( report, session.device, one, pixels [ 1 ], BENDING_TEST_FRAMES );
		gpu_end ( session );

		int32_t off = traces && drawn ? bending_differ ( pixels [ 0 ], pixels [ 1 ], 4 ) : 0;

		report.expect ( drawn && off <= MATERIALS_TEST_SIZE * MATERIALS_TEST_SIZE / 100, stock::writer ( ).add ( "a bent arm in a mirror is within 4 of 255 of the processor's in all but " ).number ( off ).add ( " of 4096 pixels" ).get ( ) );

	}

	os::folder_remove_tree ( one.root );

}

void tests::bending_tests ( suite& into ) {

	into.add ( "bending_shows_posed_models_in_mirrors", bending_shows_posed_models_in_mirrors );
	into.add ( "bending_shows_morphed_models_in_mirrors", bending_shows_morphed_models_in_mirrors );
	into.add ( "bending_follows_a_playing_clip", bending_follows_a_playing_clip );
	into.add ( "bending_stays_steady_in_mirrors", bending_stays_steady_in_mirrors );
	into.add ( "bending_casts_traced_shadows", bending_casts_traced_shadows );
	into.add ( "bending_matches_on_the_graphics_card", bending_matches_on_the_graphics_card );

}