#include "tests/reflections_tests/reflections_tests.h"
#include "tests/gpu_reference_tests/gpu_reference_tests.h"
#include "tests/gpu_tests/gpu_tests.h"
#include "graphics/offscreen/offscreen.h"
#include "graphics/reflections/reflections.h"
#include "image/hdr/hdr.h"
#include "os/files/files/files.h"
#include "os/files/folders/folders.h"
#include "stock/math/exponential/exponential.h"
#include "stock/math/inverse_trigonometry/inverse_trigonometry.h"
#include "stock/math/matrices/matrices.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/transforms/transforms.h"
#include "stock/math/trigonometry/trigonometry.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

float tests::reflections_spread ( float along, float rough ) {

	float square = rough * rough * rough * rough;
	float bottom = along * along * ( square - 1.0f ) + 1.0f;

	return square / ( stock::pi_float * bottom * bottom );

}

stock::vector2 tests::reflections_strength_summed ( float facing, float rough ) {

	stock::vector3 seen = { stock::sqrt ( 1.0f - facing * facing ), 0.0f, facing };
	float square = rough * rough * rough * rough;
	double all = 0.0;
	double edge = 0.0;

	for ( int32_t r = 0; r < REFLECTIONS_TEST_STEPS; r++ ) {

		float light = ( static_cast < float > ( r ) + 0.5f ) / REFLECTIONS_TEST_STEPS;
		float flat = stock::sqrt ( 1.0f - light * light );

		for ( int32_t a = 0; a < REFLECTIONS_TEST_STEPS; a++ ) {

			float turn = ( static_cast < float > ( a ) + 0.5f ) / REFLECTIONS_TEST_STEPS * 2.0f * stock::pi_float;
			stock::vector3 toward = { flat * stock::cos ( turn ), flat * stock::sin ( turn ), light };
			stock::vector3 half = stock::normalize ( seen + toward );
			float along = stock::dot ( seen, half );
			float hidden_light = 2.0f * light / ( light + stock::sqrt ( square + ( 1.0f - square ) * light * light ) );
			float shade_seen = ( stock::sqrt ( 1.0f + square * ( 1.0f / ( facing * facing ) - 1.0f ) ) - 1.0f ) * 0.5f;
			float shade_light = 1.0f / hidden_light - 1.0f;
			float value = reflections_spread ( half.z, rough ) / ( ( 1.0f + shade_seen + shade_light ) * 4.0f * facing );

			all += static_cast < double > ( value );
			edge += static_cast < double > ( value * stock::pow ( 1.0f - along, 5.0f ) );

		}

	}

	double part = 2.0 * static_cast < double > ( stock::pi_float ) / ( static_cast < double > ( REFLECTIONS_TEST_STEPS ) * REFLECTIONS_TEST_STEPS );

	return { static_cast < float > ( ( all - edge ) * part ), static_cast < float > ( edge * part ) };

}

void tests::reflections_strengths_match_a_plain_sum ( check& report ) {

	const float facings [ 4 ] = { 0.1f, 0.25f, 0.6f, 1.0f };
	const float roughs [ 3 ] = { 0.4f, 0.7f, 1.0f };
	float worst = 0.0f;

	for ( float facing : facings ) {

		for ( float rough : roughs ) {

			stock::vector2 wanted = reflections_strength_summed ( facing, rough );
			stock::vector2 got = graphics::reflections_strength ( facing, rough );

			worst = stock::max ( worst, stock::max ( stock::abs ( got.x - wanted.x ), stock::abs ( got.y - wanted.y ) ) );

		}

	}

	stock::writer said;

	said.add ( "how much a surface reflects, by angle and roughness, matches a sum over 40,000 directions within " ).real ( worst );
	report.expect ( worst < 0.005f, said.get ( ) );

}

void tests::reflections_levels_match_a_plain_sum ( check& report ) {

	image::picture sky;
	graphics::reflection_cube cube;
	const float ups [ 3 ] = { 1.0f, 0.0f, -0.6f };
	float worst = 0.0f;

	sky.create ( 256, 128, image::layout::RGBA32F );

	for ( int32_t y = 0; y < 128; y++ ) {

		for ( int32_t x = 0; x < 256; x++ ) {

			const float color [ 4 ] = { y < 64 ? 4.0f : 0.0f, 1.0f, 0.0f, 1.0f };

			stock::bytes_copy ( sky.row ( y ) + x * 16, color, 16 );

		}

	}

	graphics::reflections_cube_make ( sky, cube );

	for ( int32_t level = 1; level < REFLECTIONS_LEVELS; level++ ) {

		image::picture made;
		float rough = graphics::reflections_level_rough ( level );

		graphics::reflections_level_make ( cube, level, made );

		for ( float up : ups ) {

			stock::vector3 toward = { stock::sqrt ( 1.0f - up * up ), up, 0.0f };
			double bright = 0.0;
			double total = 0.0;

			for ( int32_t r = 0; r < REFLECTIONS_TEST_STEPS; r++ ) {

				float rise = ( static_cast < float > ( r ) + 0.5f ) * 2.0f / REFLECTIONS_TEST_STEPS - 1.0f;
				float flat = stock::sqrt ( 1.0f - rise * rise );

				for ( int32_t a = 0; a < REFLECTIONS_TEST_STEPS; a++ ) {

					float turn = ( static_cast < float > ( a ) + 0.5f ) / REFLECTIONS_TEST_STEPS * 2.0f * stock::pi_float;
					stock::vector3 light = { flat * stock::cos ( turn ), rise, flat * stock::sin ( turn ) };
					float along = stock::dot ( light, toward );

					if ( along <= 0.0f )
						continue;

					double weight = static_cast < double > ( reflections_spread ( stock::sqrt ( ( 1.0f + along ) * 0.5f ), rough ) * along );

					bright += rise > 0.0f ? weight * 4.0 : 0.0;
					total += weight;

				}

			}

			int32_t row = stock::min ( static_cast < int32_t > ( ( 0.5f - stock::asin ( up ) / stock::pi_float ) * static_cast < float > ( made.height ) ), made.height - 1 );
			float above [ 4 ] = { };
			float below [ 4 ] = { };

			made.read ( made.width * 3 / 4, stock::max ( row - ( up == 0.0f ? 1 : 0 ), 0 ), above );
			made.read ( made.width * 3 / 4, row, below );
			worst = stock::max ( worst, stock::abs ( ( above [ 0 ] + below [ 0 ] ) * 0.5f - static_cast < float > ( bright / total ) ) );
			worst = stock::max ( worst, stock::abs ( above [ 1 ] - 1.0f ) );

		}

	}

	stock::writer said;

	said.add ( "a sky four times as bright above as an even one, spread by each roughness, matches a sum over 40,000 directions within " ).real ( worst );
	report.expect ( worst < 0.15f, said.get ( ) );

}

bool tests::reflections_sky_write ( check& report, reflections_case& one, bool split ) {

	image::picture sky;
	stock::list < uint8_t > file;

	if ( !report.expect ( os::folder_temp_make ( "lathe-reflections", one.root ) == os::file_error::NONE, "a temporary folder is made" ) )
		return false;

	sky.create ( 64, 32, image::layout::RGB32F );

	for ( int32_t y = 0; y < 32; y++ ) {

		for ( int32_t x = 0; x < 64; x++ ) {

			const float even [ 3 ] = { 0.5f, 0.5f, 0.5f };
			const float parts [ 3 ] = { x < 32 ? 0.8f : 0.1f, y < 16 ? 0.6f : 0.2f, x % 16 < 8 ? 0.7f : 0.3f };

			stock::bytes_copy ( sky.row ( y ) + x * 12, split ? parts : even, 12 );

		}

	}

	image::hdr_write ( sky, file );
	one.light.sky = true;
	one.light.sky_light = 1.0f;

	for ( int32_t i = 0; i < 3; i++ ) {

		one.light.sun_color [ i ] = 0.0f;
		one.light.sky_top [ i ] = 0.5f;
		one.light.sky_horizon [ i ] = 0.5f;
		one.light.sky_ground [ i ] = 0.5f;

	}

	return report.expect ( os::file_replace ( stock::path_join ( one.root, "sky.hdr" ), file.data ( ), file.count ( ) ) == os::file_error::NONE, "a sky picture is written" );

}

bool tests::reflections_fill ( graphics::canvas& paint, gpu::commands list, void* given ) {

	const reflections_case& one = *static_cast < const reflections_case* > ( given );
	graphics::scene_view view;
	graphics::mesh_item ball;
	stock::matrix4 both = stock::perspective ( stock::pi_float / 3.0f, 1.0f, 0.1f, 100.0f ) * stock::look_at ( { 0.0f, 0.0f, 2.0f }, { 0.0f, 0.0f, 0.0f }, { 0.0f, 1.0f, 0.0f } );
	stock::matrix4 size = stock::scaling ( { 1.6f, 1.6f, 1.6f } );

	paint.content_root = one.root;
	stock::bytes_copy ( view.view_projection, &both, 64 );
	stock::bytes_copy ( ball.model, &size, 64 );
	view.eye [ 2 ] = 2.0f;
	view.light = one.light;
	ball.shape = graphics::solid::SPHERE;
	ball.metal = one.metal;
	ball.rough = one.rough;

	for ( int32_t i = 0; i < 3; i++ )
		ball.color [ i ] = 1.0f;

	view.items.push ( ball );

	return graphics::canvas_scene ( paint, view, 0.0f, 0.0f, REFLECTIONS_TEST_SIZE, REFLECTIONS_TEST_SIZE );

}

void tests::reflections_white_ball_vanishes_in_an_even_sky ( check& report ) {

	gpu::device on = reference_device_open ( report );

	if ( !gpu::device_valid ( on ) )
		return;

	reflections_case one;
	const float roughs [ 3 ] = { 0.1f, 0.5f, 1.0f };
	stock::list < uint8_t > pixels;
	stock::text why;
	int32_t least = 255;
	int32_t most = 0;
	bool drawn = reflections_sky_write ( report, one, false );

	for ( int32_t k = 0; drawn && k < 12; k++ ) {

		one.light.sky_picture = stock::name ( k < 6 ? "sky.hdr" : "" );
		one.metal = k / 3 % 2 == 0 ? 0.0f : 1.0f;
		one.rough = roughs [ k % 3 ];
		drawn = graphics::offscreen_draw ( on, REFLECTIONS_TEST_SIZE, REFLECTIONS_TEST_SIZE, nullptr, reflections_fill, &one, pixels, why );

		for ( int32_t i = 0; i < pixels.count ( ); i += 4 ) {

			least = stock::min < int32_t > ( least, pixels [ i ] );
			most = stock::max < int32_t > ( most, pixels [ i ] );

		}

	}

	gpu::device_close ( on );
	os::folder_remove_tree ( one.root );

	stock::writer said;

	said.add ( "a white ball, metal or not, smooth or rough, sends back all the light of an even sky, so nothing of it shows: every pixel is from " ).number ( least ).add ( " to " ).number ( most );
	report.expect ( drawn && least >= 186 && most <= 190, why.empty ( ) ? said.get ( ) : why.get ( ) );

}

bool tests::reflections_draw_four ( gpu::device on, reflections_case& one, stock::list < uint8_t >* pixels, stock::text& why ) {

	const float roughs [ 4 ] = { 0.05f, 0.2f, 0.45f, 0.9f };

	one.light.sky_picture = stock::name ( "sky.hdr" );

	for ( int32_t i = 0; i < 3; i++ )
		one.light.sun_color [ i ] = 0.5f;

	for ( int32_t k = 0; k < 4; k++ ) {

		one.rough = roughs [ k ];
		one.metal = k % 2 == 0 ? 1.0f : 0.3f;

		if ( !graphics::offscreen_draw ( on, REFLECTIONS_TEST_SIZE, REFLECTIONS_TEST_SIZE, nullptr, reflections_fill, &one, pixels [ k ], why ) || pixels [ k ].count ( ) != REFLECTIONS_TEST_SIZE * REFLECTIONS_TEST_SIZE * 4 )
			return false;

	}

	return true;

}

void tests::reflections_match_on_the_graphics_card ( check& report ) {

	gpu_session session;
	reflections_case one;
	stock::list < uint8_t > plain [ 4 ];
	stock::list < uint8_t > pixels [ 4 ];
	stock::text why;
	int32_t worst = 0;
	int32_t apart = 0;
	gpu::device on = reference_device_open ( report );

	if ( !gpu::device_valid ( on ) )
		return;

	bool drawn = reflections_sky_write ( report, one, true ) && reflections_draw_four ( on, one, plain, why );

	gpu::device_close ( on );

	if ( !gpu_begin ( "reflections_match_on_the_graphics_card", report, session ) ) {

		os::folder_remove_tree ( one.root );

		return;

	}

	drawn = drawn && reflections_draw_four ( session.device, one, pixels, why );
	gpu_end ( session );
	os::folder_remove_tree ( one.root );

	for ( int32_t k = 0; drawn && k < 4; k++ ) {

		for ( int32_t i = 0; i < plain [ k ].count ( ); i++ ) {

			int32_t off = stock::abs ( static_cast < int32_t > ( plain [ k ] [ i ] ) - static_cast < int32_t > ( pixels [ k ] [ i ] ) );

			worst = stock::max ( worst, off );
			apart += off > 2 ? 1 : 0;

		}

	}

	stock::writer said;

	said.add ( "a ball reflecting a split sky at four roughnesses is the same on the graphics card as on the reference renderer: " ).number ( apart ).add ( " of " ).number ( REFLECTIONS_TEST_SIZE * REFLECTIONS_TEST_SIZE * 16 ).add ( " values more than 2 apart, the worst by " ).number ( worst );
	report.expect ( drawn && apart < REFLECTIONS_TEST_SIZE * REFLECTIONS_TEST_SIZE * 16 / 200, why.empty ( ) ? said.get ( ) : why.get ( ) );

}

void tests::reflections_tests ( suite& into ) {

	into.add ( "reflections_strengths_match_a_plain_sum", reflections_strengths_match_a_plain_sum );
	into.add ( "reflections_levels_match_a_plain_sum", reflections_levels_match_a_plain_sum );
	into.add ( "reflections_white_ball_vanishes_in_an_even_sky", reflections_white_ball_vanishes_in_an_even_sky );
	into.add ( "reflections_match_on_the_graphics_card", reflections_match_on_the_graphics_card );

}