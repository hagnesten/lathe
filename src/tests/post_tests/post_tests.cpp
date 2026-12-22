#include "tests/post_tests/post_tests.h"
#include "tests/gpu_reference_tests/gpu_reference_tests.h"
#include "tests/gpu_tests/gpu_tests.h"
#include "graphics/offscreen/offscreen.h"
#include "graphics/sampling/sampling.h"
#include "gpu/formats/formats.h"
#include "play/drawing/drawing.h"
#include "world/resources/resources.h"
#include "stock/math/matrices/matrices.h"
#include "stock/math/inverse_trigonometry/inverse_trigonometry.h"
#include "stock/math/roots/roots.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/trigonometry/trigonometry.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/writer/writer.h"

bool tests::post_fill ( graphics::canvas& paint, gpu::commands list, void* given ) {

	const post_case& one = *static_cast < const post_case* > ( given );
	graphics::scene_view view;
	stock::matrix4 look = stock::look_at ( { one.aside, 0.0f, 3.0f }, { one.aside, 0.0f, 0.0f }, { 0.0f, 1.0f, 0.0f } );
	stock::matrix4 lens = stock::perspective ( stock::pi_float / 3.0f, 1.0f, 0.1f, 100.0f );
	stock::matrix4 both = lens * look;

	stock::bytes_copy ( view.view_projection, &both, 64 );
	view.eye [ 0 ] = one.aside;
	view.eye [ 2 ] = 3.0f;
	view.post = one.post;

	for ( int32_t c = 0; c < 4; c++ )
		view.clear [ c ] = one.clear [ c ];

	for ( int32_t c = 0; c < 3; c++ ) {

		view.light.sun [ c ] = c == 2 ? -1.0f : 0.0f;
		view.light.sun_color [ c ] = one.dim ? 0.0f : 20.0f;
		view.light.ambient [ c ] = 0.0f;

	}

	if ( one.ball ) {

		graphics::mesh_item ball;

		ball.shape = graphics::solid::SPHERE;
		ball.rough = one.rough;
		ball.metal = one.metal;
		ball.model [ 0 ] = one.ball_size;
		ball.model [ 5 ] = one.ball_size;
		ball.model [ 10 ] = one.ball_size;
		view.items.push ( ball );

	}

	if ( one.tilted ) {

		graphics::mesh_item box;
		float turn = 0.14f;

		box.shape = graphics::solid::CARD;
		box.model [ 0 ] = 1.2f * stock::cos ( turn );
		box.model [ 1 ] = 1.2f * stock::sin ( turn );
		box.model [ 4 ] = -1.2f * stock::sin ( turn );
		box.model [ 5 ] = 1.2f * stock::cos ( turn );
		box.model [ 10 ] = 1.2f;

		for ( int32_t c = 0; one.dim && c < 3; c++ )
			box.glow [ c ] = 1.0f;
		view.items.push ( box );

	}

	if ( one.handle ) {

		graphics::mesh_item cube;

		cube.color [ 1 ] = 0.5f;
		cube.color [ 2 ] = 0.1f;
		view.over_items.push ( cube );

	}

	return graphics::canvas_scene ( paint, view, 0.0f, 0.0f, static_cast < float > ( POST_TESTS_SIZE ), static_cast < float > ( POST_TESTS_SIZE ) );

}

bool tests::post_draw ( check& report, gpu::device on, const post_case& one, stock::list < uint8_t >& pixels ) {

	stock::text why;
	post_case copy = one;
	bool drawn = graphics::offscreen_draw ( on, POST_TESTS_SIZE, POST_TESTS_SIZE, nullptr, post_fill, &copy, pixels, why );

	return report.expect ( drawn && pixels.count ( ) == POST_TESTS_SIZE * POST_TESTS_SIZE * 4, why.empty ( ) ? "the scene is drawn through the post passes" : why.get ( ) );

}

int32_t tests::post_at ( const stock::list < uint8_t >& pixels, int32_t x, int32_t y, int32_t channel ) {

	return pixels [ ( y * POST_TESTS_SIZE + x ) * 4 + channel ];

}

void tests::post_tone_curves_bend_bright_light ( check& report ) {

	const float black [ 3 ] = { 0.0f, 0.0f, 0.0f };
	const float dim [ 3 ] = { 0.3f, 0.3f, 0.3f };
	const float bright [ 3 ] = { 4.0f, 4.0f, 4.0f };
	const float brighter [ 3 ] = { 16.0f, 16.0f, 16.0f };
	float out [ 3 ] = { };
	float more [ 3 ] = { };

	graphics::post_tone ( POST_TONE_NONE, bright, out );
	report.expect ( out [ 0 ] == 1.0f, "with no curve, light past one is cut off at white" );

	graphics::post_tone ( POST_TONE_FILMIC, black, out );
	report.expect ( out [ 0 ] == 0.0f, "the filmic curve keeps black black" );

	const float brightest [ 3 ] = { 6.0f, 6.0f, 6.0f };
	float most [ 3 ] = { };

	graphics::post_tone ( POST_TONE_FILMIC, bright, out );
	graphics::post_tone ( POST_TONE_FILMIC, brightest, more );
	graphics::post_tone ( POST_TONE_FILMIC, brighter, most );
	report.expect ( out [ 0 ] > 0.9f && out [ 0 ] < more [ 0 ] && more [ 0 ] < 1.0f && most [ 0 ] == 1.0f, "the filmic curve rolls bright light toward white, brighter still brighter, and reaches white past about seven" );

	graphics::post_tone ( POST_TONE_NEUTRAL, dim, out );
	report.expect ( stock::abs ( out [ 0 ] - 0.26f ) < 0.001f, "the neutral curve leaves dim light alone but for its small toe offset" );

	graphics::post_tone ( POST_TONE_NEUTRAL, bright, out );
	graphics::post_tone ( POST_TONE_NEUTRAL, brighter, more );
	report.expect ( out [ 0 ] > 0.9f && out [ 0 ] < more [ 0 ] && more [ 0 ] <= 1.0f, "the neutral curve compresses only the highlights" );

}

float tests::post_hue ( const float* color ) {

	float l = stock::cbrt ( 0.4122214708f * color [ 0 ] + 0.5363325363f * color [ 1 ] + 0.0514459929f * color [ 2 ] );
	float m = stock::cbrt ( 0.2119034982f * color [ 0 ] + 0.6806995451f * color [ 1 ] + 0.1073969566f * color [ 2 ] );
	float s = stock::cbrt ( 0.0883024619f * color [ 0 ] + 0.2817188376f * color [ 1 ] + 0.6299787005f * color [ 2 ] );
	float across = 1.9779984951f * l - 2.4285922050f * m + 0.4505937099f * s;
	float up = 0.0259040371f * l + 0.7827717662f * m - 0.8086757660f * s;

	return stock::degrees ( stock::atan2 ( up, across ) );

}

void tests::post_bright_colors_keep_their_hue ( check& report ) {

	const float colors [ 4 ] [ 3 ] = { { 0.0f, 0.0f, 1.0f }, { 1.0f, 0.3f, 0.0f }, { 1.0f, 0.0f, 0.0f }, { 0.4f, 0.0f, 1.0f } };
	const float dim [ 3 ] = { 0.7f, 0.2f, 0.1f };
	const float white [ 3 ] = { 9.0f, 9.0f, 9.0f };
	float worst = 0.0f;
	float neutral = 0.0f;
	bool brighter = true;
	float out [ 3 ] = { };

	for ( const auto& color : colors ) {

		float before = 0.0f;

		for ( float strength = 1.0f; strength <= 32.0f; strength *= 2.0f ) {

			const float light [ 3 ] = { color [ 0 ] * strength, color [ 1 ] * strength, color [ 2 ] * strength };

			graphics::post_tone ( POST_TONE_NEUTRAL, light, out );
			neutral = stock::max ( neutral, stock::abs ( post_hue ( out ) - post_hue ( light ) ) );
			graphics::post_tone ( POST_TONE_TRUE_HUE, light, out );
			worst = stock::max ( worst, stock::abs ( post_hue ( out ) - post_hue ( light ) ) );

			float seen = 0.2126f * out [ 0 ] + 0.7152f * out [ 1 ] + 0.0722f * out [ 2 ];

			brighter = brighter && seen > before;
			before = seen;

		}

	}

	report.expect ( worst < 0.2f && neutral > 15.0f, stock::writer ( ).add ( "from 1 to 32 times white, blue, orange, red and violet turn by at most " ).fixed ( worst, 3 ).add ( " degrees, where the neutral curve turns them by up to " ).fixed ( neutral, 1 ).take ( ).get ( ) );
	report.expect ( brighter, "and more light is always brighter" );
	graphics::post_tone ( POST_TONE_TRUE_HUE, dim, out );
	report.expect ( stock::bytes_equal ( out, dim, 12 ), "light under 0.76 is left as it is" );
	graphics::post_tone ( POST_TONE_TRUE_HUE, white, out );
	report.expect ( stock::abs ( out [ 0 ] - 0.9932f ) < 0.0005f && stock::abs ( out [ 0 ] - out [ 2 ] ) < 0.0005f, "nine times white is 1 less 0.24 squared over 8.48, still gray" );

}
void tests::post_tones_match_on_the_graphics_card ( check& report ) {

	gpu::device on = reference_device_open ( report );

	if ( !gpu::device_valid ( on ) )
		return;

	const float light [ 3 ] = { 4.0f, 0.5f, 0.1f };
	const int32_t tones [ 4 ] = { POST_TONE_NONE, POST_TONE_NEUTRAL, POST_TONE_FILMIC, POST_TONE_TRUE_HUE };
	const char* names [ 4 ] = { "none", "neutral", "filmic", "true hue" };

	for ( int32_t t = 0; t < 4; t++ ) {

		post_case one;
		stock::list < uint8_t > pixels;
		float wanted [ 3 ] = { };

		one.post.tone = tones [ t ];

		for ( int32_t c = 0; c < 3; c++ )
			one.clear [ c ] = light [ c ];

		if ( !post_draw ( report, on, one, pixels ) )
			break;

		graphics::post_tone ( tones [ t ], light, wanted );

		bool near = true;
		stock::writer said;

		for ( int32_t c = 0; c < 3; c++ )
			near = near && stock::abs ( post_at ( pixels, 3, 3, c ) - static_cast < int32_t > ( gpu::format_srgb_encode ( wanted [ c ] ) * 255.0f + 0.5f ) ) <= 2;

		said.add ( "the " ).add ( names [ t ] ).add ( " curve on the graphics card gives what the processor's copy of it gives: " ).number ( post_at ( pixels, 3, 3, 0 ) ).letter ( ' ' ).number ( post_at ( pixels, 3, 3, 1 ) ).letter ( ' ' ).number ( post_at ( pixels, 3, 3, 2 ) );
		report.expect ( near, said.get ( ) );

	}

	gpu::device_close ( on );

}

void tests::post_exposure_scales_light ( check& report ) {

	gpu::device on = reference_device_open ( report );

	if ( !gpu::device_valid ( on ) )
		return;

	post_case one;
	stock::list < uint8_t > darker;
	stock::list < uint8_t > lighter;

	one.clear [ 0 ] = 0.5f;
	one.post.exposure = -1.0f;

	bool fine = post_draw ( report, on, one, darker );

	one.post.exposure = 1.0f;
	fine = fine && post_draw ( report, on, one, lighter );
	gpu::device_close ( on );

	if ( !fine )
		return;

	report.expect ( stock::abs ( post_at ( darker, 5, 5, 0 ) - 137 ) <= 1, "one stop down halves the light, from half to a quarter, which a screen shows as 137" );
	report.expect ( post_at ( lighter, 5, 5, 0 ) == 255, "one stop up doubles it, to white here" );

}

void tests::post_shows_light_as_a_screen_does ( check& report ) {

	const float light [ 3 ] = { 0.2140f, 0.0030f, 0.7304f };
	const int32_t shown [ 3 ] = { 128, 10, 222 };

	gpu::device on = reference_device_open ( report );

	if ( !gpu::device_valid ( on ) )
		return;

	post_case one;
	stock::list < uint8_t > pixels;

	for ( int32_t c = 0; c < 3; c++ )
		one.clear [ c ] = light [ c ];

	bool fine = post_draw ( report, on, one, pixels );

	gpu::device_close ( on );

	if ( !fine )
		return;

	bool near = true;
	stock::writer said;

	for ( int32_t c = 0; c < 3; c++ )
		near = near && stock::abs ( post_at ( pixels, 5, 5, c ) - shown [ c ] ) <= 1;

	said.add ( "light of 21.4%, 0.3% and 73% is stored as 128, 10 and 222, as sRGB screens expect: " ).number ( post_at ( pixels, 5, 5, 0 ) ).letter ( ' ' ).number ( post_at ( pixels, 5, 5, 1 ) ).letter ( ' ' ).number ( post_at ( pixels, 5, 5, 2 ) );
	report.expect ( near, said.get ( ) );

}

void tests::post_bloom_spreads_bright_light ( check& report ) {

	gpu::device on = reference_device_open ( report );

	if ( !gpu::device_valid ( on ) )
		return;

	post_case one;
	stock::list < uint8_t > plain;
	stock::list < uint8_t > glowing;

	one.ball = true;

	bool fine = post_draw ( report, on, one, plain );

	one.post.bloom = 1.0f;
	fine = fine && post_draw ( report, on, one, glowing );
	gpu::device_close ( on );

	if ( !fine )
		return;

	stock::writer said;

	said.add ( "a very bright ball glows past its edge with bloom: " ).number ( post_at ( plain, 23, 16, 0 ) ).add ( " without, " ).number ( post_at ( glowing, 23, 16, 0 ) ).add ( " with" );
	report.expect ( post_at ( plain, 16, 16, 0 ) == 255 && post_at ( plain, 23, 16, 0 ) == 0 && post_at ( glowing, 23, 16, 0 ) > 8, said.get ( ) );
	report.expect ( post_at ( glowing, 0, 0, 0 ) < post_at ( glowing, 23, 16, 0 ), "and the glow fades with distance" );

}

void tests::post_handles_skip_the_effects ( check& report ) {

	gpu::device on = reference_device_open ( report );

	if ( !gpu::device_valid ( on ) )
		return;

	post_case one;
	stock::list < uint8_t > plain;
	stock::list < uint8_t > graded;

	one.handle = true;

	bool fine = post_draw ( report, on, one, plain );

	one.post.exposure = -4.0f;
	one.post.tone = POST_TONE_FILMIC;
	one.post.vignette = 1.0f;
	one.post.saturation = 0.0f;
	fine = fine && post_draw ( report, on, one, graded );
	gpu::device_close ( on );

	if ( !fine )
		return;

	bool same = true;

	for ( int32_t c = 0; c < 3; c++ )
		same = same && stock::abs ( post_at ( plain, 16, 16, c ) - post_at ( graded, 16, 16, c ) ) <= 1;

	report.expect ( same && post_at ( plain, 16, 16, 0 ) > post_at ( plain, 16, 16, 2 ) + 20, "editor handles are laid over the finished picture, untouched by exposure, curves and grading" );

}

void tests::post_settings_come_from_the_camera ( check& report ) {

	world::world game;
	lathe::camera_3d lens;
	lathe::post_3d look;
	play::drawing_eye eye;

	world::world_start ( game );

	world::entity camera = world::world_create ( game );
	double at [ 3 ] = { 0.0, 0.0, 5.0 };

	stock::bytes_copy ( world::world_add ( game, camera, game.types.position ), at, 24 );
	stock::bytes_copy ( world::world_add ( game, camera, game.types.camera_3d ), &lens, sizeof ( lathe::camera_3d ) );
	report.expect ( play::drawing_find_eye ( game, eye ) && graphics::post_plain ( eye.post ) && eye.post.smoothing == 1.0f, "a camera without post_3d shows the scene as it is lit, with smoothed edges" );

	look.exposure = 0.5f;
	look.tone = lathe::POST_3D_FILMIC;
	look.vignette = 7.0f;
	look.smoothing = 0.25f;
	stock::bytes_copy ( world::world_add ( game, camera, game.types.post_3d ), &look, sizeof ( lathe::post_3d ) );
	report.expect ( play::drawing_find_eye ( game, eye ) && eye.post.exposure == 0.5f && eye.post.tone == POST_TONE_FILMIC && eye.post.bloom == 0.3f && eye.post.vignette == 1.0f && eye.post.smoothing == 0.25f, "with post_3d its exposure, curve, bloom and smoothing are used, out-of-range values held in range" );

}

void tests::post_smoothing_softens_only_edges ( check& report ) {

	gpu::device on = reference_device_open ( report );

	if ( !gpu::device_valid ( on ) )
		return;

	post_case one;
	stock::list < uint8_t > sharp;
	stock::list < uint8_t > smooth;

	one.tilted = true;
	one.post.anti_aliasing = POST_ALIASED;

	bool fine = post_draw ( report, on, one, sharp );

	one.post.smoothing = 1.0f;
	fine = fine && post_draw ( report, on, one, smooth );
	gpu::device_close ( on );

	if ( !fine )
		return;

	int32_t between_sharp = 0;
	int32_t between_smooth = 0;
	int32_t strays = 0;
	int32_t hard_sharp = 0;
	int32_t hard_smooth = 0;

	for ( int32_t y = 1; y < POST_TESTS_SIZE - 1; y++ ) {

		for ( int32_t x = 1; x < POST_TESTS_SIZE - 1; x++ ) {

			int32_t was = post_at ( sharp, x, y, 0 );
			int32_t now = post_at ( smooth, x, y, 0 );
			bool beside_edge = false;

			for ( int32_t dy = -1; dy <= 1; dy++ )
				for ( int32_t dx = -1; dx <= 1; dx++ )
					beside_edge = beside_edge || stock::abs ( post_at ( sharp, x + dx, y + dy, 0 ) - was ) > 64;

			between_sharp += was > 24 && was < 231 ? 1 : 0;
			between_smooth += now > 24 && now < 231 ? 1 : 0;
			strays += now != was && !beside_edge ? 1 : 0;
			hard_sharp += stock::abs ( post_at ( sharp, x + 1, y, 0 ) - was ) > 200 ? 1 : 0;
			hard_sharp += stock::abs ( post_at ( sharp, x, y + 1, 0 ) - was ) > 200 ? 1 : 0;
			hard_smooth += stock::abs ( post_at ( smooth, x + 1, y, 0 ) - now ) > 200 ? 1 : 0;
			hard_smooth += stock::abs ( post_at ( smooth, x, y + 1, 0 ) - now ) > 200 ? 1 : 0;

		}

	}

	stock::writer said;

	said.add ( "smoothing blends the stair steps of a tilted edge: " ).number ( between_sharp ).add ( " in-between pixels and " ).number ( hard_sharp ).add ( " hard steps without, " ).number ( between_smooth ).add ( " and " ).number ( hard_smooth ).add ( " with" );
	report.expect ( between_smooth >= between_sharp + 8 && hard_smooth * 2 <= hard_sharp, said.get ( ) );
	report.expect ( strays == 0 && post_at ( smooth, 16, 16, 0 ) == 255 && post_at ( smooth, 1, 1, 0 ) == 0, "and leaves flat areas away from edges exactly as they were" );

}

void tests::post_samples_weigh_an_edge_by_its_coverage ( check& report ) {

	const int32_t shown [ 5 ] = { 0, 106, 156, 203, 255 };

	gpu::device on = reference_device_open ( report );

	if ( !gpu::device_valid ( on ) )
		return;

	post_case one;
	stock::list < uint8_t > hard;
	stock::list < uint8_t > soft;
	stock::list < uint8_t > shaded;

	one.tilted = true;
	one.dim = true;
	one.post.anti_aliasing = POST_ALIASED;

	bool fine = post_draw ( report, on, one, hard );

	one.post.anti_aliasing = POST_SAMPLES_4;
	fine = fine && post_draw ( report, on, one, soft );
	one.post.anti_aliasing = POST_SUPERSAMPLE;
	fine = fine && post_draw ( report, on, one, shaded );
	gpu::device_close ( on );

	if ( !fine )
		return;

	int32_t seen [ 5 ] = { };
	int32_t strays = 0;
	int32_t between_hard = 0;
	int32_t between_shaded = 0;

	for ( int32_t y = 0; y < POST_TESTS_SIZE; y++ ) {

		for ( int32_t x = 0; x < POST_TESTS_SIZE; x++ ) {

			int32_t now = post_at ( soft, x, y, 0 );
			int32_t covered = 0;

			while ( covered < 5 && stock::abs ( now - shown [ covered ] ) > 1 )
				covered++;

			if ( covered < 5 )
				seen [ covered ]++;
			else
				strays++;

			between_hard += post_at ( hard, x, y, 0 ) > 1 && post_at ( hard, x, y, 0 ) < 254 ? 1 : 0;
			between_shaded += post_at ( shaded, x, y, 0 ) > 1 && post_at ( shaded, x, y, 0 ) < 254 ? 1 : 0;

		}

	}

	stock::writer said;

	said.add ( "with four samples every pixel shows none, 1/7, 1/3, 3/5 or all of the light, as 0 to 4 covered samples give: " );

	for ( int32_t count : seen )
		said.number ( count ).letter ( ' ' );

	said.add ( "and " ).number ( strays ).add ( " others" );
	report.expect ( strays == 0 && seen [ 1 ] > 0 && seen [ 2 ] > 0 && seen [ 3 ] > 0, said.get ( ) );
	report.expect ( between_hard == 0 && between_shaded > 8, "without samples the edge has only hard steps, and supersampling blends it too" );

}

void tests::post_samples_match_on_the_graphics_card ( check& report ) {

	const int32_t ways [ 4 ] = { POST_SAMPLES_2, POST_SAMPLES_4, POST_SAMPLES_8, POST_SUPERSAMPLE };
	post_case one;
	gpu_session session;
	stock::list < uint8_t > wanted [ 4 ];
	gpu::device on = reference_device_open ( report );
	bool fine = gpu::device_valid ( on );

	one.tilted = true;
	one.handle = true;
	one.dim = true;

	for ( int32_t w = 0; fine && w < 4; w++ ) {

		one.post.anti_aliasing = ways [ w ];
		fine = post_draw ( report, on, one, wanted [ w ] );

	}

	gpu::device_close ( on );

	if ( !fine || !gpu_begin ( "post_samples_match_on_the_graphics_card", report, session ) )
		return;

	for ( int32_t w = 0; w < 4; w++ ) {

		stock::list < uint8_t > pixels;
		int32_t apart = 0;
		int32_t samples = ways [ w ] == POST_SUPERSAMPLE ? 1 : 1 << ways [ w ];

		one.post.anti_aliasing = ways [ w ];

		if ( graphics::sampling_fit ( session.device, samples ) != samples || !post_draw ( report, session.device, one, pixels ) )
			continue;

		for ( int64_t i = 0; i < pixels.count ( ); i++ )
			apart += stock::abs ( pixels [ i ] - wanted [ w ] [ i ] ) > 3 ? 1 : 0;

		report.expect ( apart <= 24, stock::writer ( ).add ( "way " ).number ( ways [ w ] ).add ( " of smoothing gives the reference's picture, but for " ).number ( apart ).add ( " bytes where a sample sits on an edge" ).get ( ) );

	}

	gpu_end ( session );

}

void tests::post_sharpness_stays_between_its_neighbors ( check& report ) {

	gpu::device on = reference_device_open ( report );

	if ( !gpu::device_valid ( on ) )
		return;

	post_case one;
	stock::list < uint8_t > plain;
	stock::list < uint8_t > sharp;

	one.tilted = true;
	one.dim = true;

	bool fine = post_draw ( report, on, one, plain );

	one.post.sharpness = 1.0f;
	fine = fine && post_draw ( report, on, one, sharp );
	gpu::device_close ( on );

	if ( !fine )
		return;

	int32_t moved = 0;
	int32_t outside = 0;

	for ( int32_t y = 1; y < POST_TESTS_SIZE - 1; y++ ) {

		for ( int32_t x = 1; x < POST_TESTS_SIZE - 1; x++ ) {

			int32_t around [ 5 ] = { post_at ( plain, x, y, 0 ), post_at ( plain, x - 1, y, 0 ), post_at ( plain, x + 1, y, 0 ), post_at ( plain, x, y - 1, 0 ), post_at ( plain, x, y + 1, 0 ) };
			int32_t now = post_at ( sharp, x, y, 0 );
			int32_t low = 255;
			int32_t high = 0;

			for ( int32_t value : around ) {

				low = stock::min ( low, value );
				high = stock::max ( high, value );

			}

			moved += stock::abs ( now - around [ 0 ] ) > 8 ? 1 : 0;
			outside += now < low - 1 || now > high + 1 ? 1 : 0;

		}

	}

	report.expect ( moved > 8 && outside == 0, stock::writer ( ).add ( "sharpening changes " ).number ( moved ).add ( " edge pixels and leaves " ).number ( outside ).add ( " brighter or darker than all their neighbors" ).get ( ) );

}

void tests::post_small_highlights_hold_steady ( check& report ) {

	const float pixel = 6.0f * 0.57735027f / POST_TESTS_SIZE;

	gpu::device on = reference_device_open ( report );

	if ( !gpu::device_valid ( on ) )
		return;

	post_case one;
	float least = 1000.0f;
	float most = 0.0f;

	one.ball = true;
	one.rough = 0.12f;
	one.metal = 1.0f;
	one.ball_size = 0.8f;
	one.post.exposure = -9.0f;

	for ( int32_t i = 0; i < 8; i++ ) {

		stock::list < uint8_t > pixels;
		float sum = 0.0f;

		one.aside = pixel * static_cast < float > ( i ) / 8.0f;

		if ( !post_draw ( report, on, one, pixels ) )
			break;

		for ( int32_t p = 0; p < POST_TESTS_SIZE * POST_TESTS_SIZE; p++ )
			sum += gpu::format_srgb_decode ( static_cast < float > ( pixels [ p * 4 ] ) / 255.0f );

		least = stock::min ( least, sum );
		most = stock::max ( most, sum );

	}

	gpu::device_close ( on );
	report.expect ( most < least * 1.1f, stock::writer ( ).add ( "a highlight smaller than a pixel keeps its light while the camera slides by eighths of a pixel: between " ).fixed ( static_cast < double > ( least ), 3 ).add ( " and " ).fixed ( static_cast < double > ( most ), 3 ).get ( ) );
	report.expect ( least > 0.42f && most < 0.7f, "and that is the sunlight a mirror ball of 0.4 m radius throws back evenly on all sides, 0.56 here, within a quarter" );

}

void tests::post_tests ( suite& into ) {

	into.add ( "post_tone_curves_bend_bright_light", post_tone_curves_bend_bright_light );
	into.add ( "post_bright_colors_keep_their_hue", post_bright_colors_keep_their_hue );
	into.add ( "post_tones_match_on_the_graphics_card", post_tones_match_on_the_graphics_card );
	into.add ( "post_exposure_scales_light", post_exposure_scales_light );
	into.add ( "post_shows_light_as_a_screen_does", post_shows_light_as_a_screen_does );
	into.add ( "post_bloom_spreads_bright_light", post_bloom_spreads_bright_light );
	into.add ( "post_handles_skip_the_effects", post_handles_skip_the_effects );
	into.add ( "post_settings_come_from_the_camera", post_settings_come_from_the_camera );
	into.add ( "post_smoothing_softens_only_edges", post_smoothing_softens_only_edges );
	into.add ( "post_samples_weigh_an_edge_by_its_coverage", post_samples_weigh_an_edge_by_its_coverage );
	into.add ( "post_samples_match_on_the_graphics_card", post_samples_match_on_the_graphics_card );
	into.add ( "post_sharpness_stays_between_its_neighbors", post_sharpness_stays_between_its_neighbors );
	into.add ( "post_small_highlights_hold_steady", post_small_highlights_hold_steady );

}