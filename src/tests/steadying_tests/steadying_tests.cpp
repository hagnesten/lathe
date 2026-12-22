#include "tests/steadying_tests/steadying_tests.h"
#include "tests/gpu_tests/gpu_tests.h"
#include "tests/streaks_tests/streaks_tests.h"
#include "os/files/folders/folders.h"
#include "stock/math/quaternions/quaternions.h"
#include "tests/gpu_reference_tests/gpu_reference_tests.h"
#include "graphics/offscreen/offscreen.h"
#include "graphics/steadying/steadying.h"
#include "gpu/formats/formats.h"
#include "stock/math/matrices/matrices.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/trigonometry/trigonometry.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/writer/writer.h"

bool tests::steadying_fill ( graphics::canvas& paint, gpu::commands list, void* given ) {

	steadying_case& one = *static_cast < steadying_case* > ( given );

	if ( one.frame > 0 )
		one.look.aside += one.pan;

	one.frame++;

	return post_fill ( paint, list, &one.look );

}

bool tests::steadying_draw ( check& report, gpu::device on, float from, float pan, int32_t frames, int32_t way, stock::list < uint8_t >& pixels ) {

	steadying_case one;
	stock::text why;

	one.look.tilted = true;
	one.look.dim = true;
	one.look.aside = from;
	one.look.post.anti_aliasing = way;
	one.pan = pan;

	return report.expect ( graphics::offscreen_draw ( on, POST_TESTS_SIZE, POST_TESTS_SIZE, nullptr, steadying_fill, &one, pixels, why, frames ), why.empty ( ) ? "the frames are drawn" : why.get ( ) );

}

float tests::steadying_covered ( const stock::list < uint8_t >& pixels, int32_t x, int32_t y ) {

	float light = gpu::format_srgb_decode ( static_cast < float > ( post_at ( pixels, x, y, 0 ) ) / 255.0f );

	return 2.0f * light / ( 1.0f + light );

}

float tests::steadying_truth ( float aside, int32_t x, int32_t y ) {

	const float high = 3.0f * 0.57735027f;
	int32_t inside = 0;

	for ( int32_t i = 0; i < 1024; i++ ) {

		float across = ( ( static_cast < float > ( x ) + ( static_cast < float > ( i % 32 ) + 0.5f ) / 32.0f ) * 2.0f / POST_TESTS_SIZE - 1.0f ) * high + aside;
		float up = ( 1.0f - ( static_cast < float > ( y ) + ( static_cast < float > ( i / 32 ) + 0.5f ) / 32.0f ) * 2.0f / POST_TESTS_SIZE ) * high;
		float along = across * stock::cos ( 0.14f ) + up * stock::sin ( 0.14f );
		float over = up * stock::cos ( 0.14f ) - across * stock::sin ( 0.14f );

		inside += stock::abs ( along ) < 0.6f && stock::abs ( over ) < 0.6f ? 1 : 0;

	}

	return static_cast < float > ( inside ) / 1024.0f;

}

tests::steadying_error tests::steadying_measure ( const stock::list < uint8_t >& pixels, float aside ) {

	steadying_error made;
	int32_t middle = static_cast < int32_t > ( ( 1.0f - aside / ( 3.0f * 0.57735027f ) ) * POST_TESTS_SIZE / 2 );

	for ( int32_t y = 0; y < POST_TESTS_SIZE; y++ ) {

		float row = 0.0f;
		int32_t soft = 0;

		for ( int32_t x = 0; x < middle; x++ ) {

			float off = steadying_covered ( pixels, x, y ) - steadying_truth ( aside, x, y );

			made.cover += stock::abs ( off );
			made.worst = stock::max ( made.worst, stock::abs ( off ) );
			row += off;
			soft += steadying_covered ( pixels, x, y ) > 0.02f && steadying_covered ( pixels, x, y ) < 0.98f ? 1 : 0;

		}

		if ( y >= 13 && y < 19 ) {

			made.place = stock::max ( made.place, stock::abs ( row ) );
			made.width = stock::max ( made.width, soft );

		}

	}

	return made;

}
void tests::steadying_places_fill_the_pixel ( check& report ) {

	bool halves [ 2 ] [ 8 ] = { };
	float middle [ 2 ] = { };
	bool inside = true;

	for ( int32_t i = 0; i < STEADYING_STEPS; i++ ) {

		float x = 0.0f;
		float y = 0.0f;

		graphics::steadying_place ( i, x, y );
		inside = inside && x >= -0.5f && x < 0.5f && y >= -0.5f && y < 0.5f;
		halves [ 0 ] [ static_cast < int32_t > ( ( x + 0.5f ) * 8.0f ) ] = true;
		halves [ 1 ] [ static_cast < int32_t > ( ( y + 0.5f ) * 3.0f ) ] = true;
		middle [ 0 ] += x / STEADYING_STEPS;
		middle [ 1 ] += y / STEADYING_STEPS;

	}

	bool spread = halves [ 1 ] [ 0 ] && halves [ 1 ] [ 1 ] && halves [ 1 ] [ 2 ];

	for ( int32_t i = 1; i < 8; i++ )
		spread = spread && halves [ 0 ] [ i ];

	report.expect ( inside && spread, "the eight places stay in the pixel, reach every eighth across but the first, and every third down" );
	report.expect ( stock::abs ( middle [ 0 ] ) < 0.07f && stock::abs ( middle [ 1 ] ) < 0.07f, "and their middle is the pixel's, so the picture does not lean" );

}

void tests::steadying_finds_where_a_point_was ( check& report ) {

	stock::matrix4 lens = stock::perspective ( stock::pi_float / 2.0f, 1.0f, 0.5f, 100.0f );
	stock::matrix4 before = lens * stock::look_at ( { 0.0f, 0.0f, 4.0f }, { 0.0f, 0.0f, 0.0f }, { 0.0f, 1.0f, 0.0f } );
	stock::matrix4 now = lens * stock::look_at ( { 1.0f, 0.0f, 4.0f }, { 1.0f, 0.0f, 0.0f }, { 0.0f, 1.0f, 0.0f } );
	const double here [ 3 ] = { };
	const double there [ 3 ] = { 7.0, 0.0, 0.0 };
	const double walked [ 3 ] = { 8.0, 0.0, 0.0 };
	stock::matrix4 back;
	stock::vector4 seen = now * stock::vector4 { 2.0f, 1.0f, 0.0f, 1.0f };

	graphics::steadying_back ( &now.columns [ 0 ].x, here, &before.columns [ 0 ].x, here, &back.columns [ 0 ].x );

	stock::vector4 was = back * ( seen / seen.w );

	report.expect ( stock::abs ( seen.x / seen.w - 0.25f ) < 0.0001f && stock::abs ( was.x / was.w - 0.5f ) < 0.0001f && stock::abs ( was.y / was.w - 0.25f ) < 0.0001f, "a point 4 m ahead and 2 m aside was at half the view's width before the camera stepped 1 m toward it, and is at a quarter now" );

	graphics::steadying_back ( &before.columns [ 0 ].x, walked, &before.columns [ 0 ].x, there, &back.columns [ 0 ].x );
	was = back * ( seen / seen.w );
	report.expect ( stock::abs ( was.x / was.w - 0.5f ) < 0.0001f && stock::abs ( was.y / was.w - 0.25f ) < 0.0001f, "and the same when the picture is drawn around the camera, which walked from 7 m to 8 m" );

}

void tests::steadying_gathers_an_edge ( check& report ) {

	gpu::device on = reference_device_open ( report );

	if ( !gpu::device_valid ( on ) )
		return;

	stock::list < uint8_t > samples;
	stock::list < uint8_t > hard;
	stock::list < uint8_t > settled;
	stock::list < uint8_t > after;
	bool fine = steadying_draw ( report, on, 0.0f, 0.0f, 1, POST_SAMPLES_8, samples ) && steadying_draw ( report, on, 0.0f, 0.0f, 1, POST_ALIASED, hard ) && steadying_draw ( report, on, 0.0f, 0.0f, 48, POST_TEMPORAL, settled ) && steadying_draw ( report, on, 0.0f, 0.0f, 49, POST_TEMPORAL, after );

	gpu::device_close ( on );

	if ( !fine )
		return;

	steadying_error eight = steadying_measure ( samples, 0.0f );
	steadying_error one = steadying_measure ( hard, 0.0f );
	steadying_error many = steadying_measure ( settled, 0.0f );
	float shimmer = 0.0f;

	for ( int32_t i = 0; i < POST_TESTS_SIZE * POST_TESTS_SIZE; i++ )
		shimmer = stock::max ( shimmer, stock::abs ( steadying_covered ( settled, i % POST_TESTS_SIZE, i / POST_TESTS_SIZE ) - steadying_covered ( after, i % POST_TESTS_SIZE, i / POST_TESTS_SIZE ) ) );

	stock::writer said;

	said.add ( "the cover of a still edge is off by " ).fixed ( static_cast < double > ( many.cover ), 2 ).add ( " pixels in all once gathered, " ).fixed ( static_cast < double > ( eight.cover ), 2 ).add ( " with eight samples and " ).fixed ( static_cast < double > ( one.cover ), 2 ).add ( " with one" );
	report.expect ( many.cover < one.cover * 0.35f && many.worst < 0.25f, said.get ( ) );
	report.expect ( shimmer <= 0.05f, stock::writer ( ).add ( "and the next frame changes no pixel's cover by more than " ).fixed ( static_cast < double > ( shimmer ), 3 ).get ( ) );

}

void tests::steadying_follows_a_moving_camera ( check& report ) {

	const float pan = 0.037f;

	gpu::device on = reference_device_open ( report );

	if ( !gpu::device_valid ( on ) )
		return;

	stock::list < uint8_t > hard;
	stock::list < uint8_t > moving;
	bool fine = steadying_draw ( report, on, pan * 15.0f, 0.0f, 1, POST_ALIASED, hard ) && steadying_draw ( report, on, 0.0f, pan, 16, POST_TEMPORAL, moving );

	gpu::device_close ( on );

	if ( !fine )
		return;

	steadying_error one = steadying_measure ( hard, pan * 15.0f );
	steadying_error many = steadying_measure ( moving, pan * 15.0f );
	stock::writer said;

	said.add ( "while the camera slides a third of a pixel a frame, no row of the edge lies more than " ).fixed ( static_cast < double > ( many.place ), 2 ).add ( " of a pixel from its place, " ).fixed ( static_cast < double > ( one.place ), 2 ).add ( " with one sample" );
	report.expect ( many.place < one.place * 0.4f, said.get ( ) );
	report.expect ( many.width <= 3, stock::writer ( ).add ( "and it is at most " ).number ( many.width ).add ( " pixels wide, so nothing trails behind it" ).get ( ) );

}
double tests::steadying_apart ( const stock::list < uint8_t >& a, const stock::list < uint8_t >& b ) {

	double sum = 0.0;

	for ( int32_t i = 0; i < a.count ( ) && i < b.count ( ); i += 4 )
		sum += static_cast < double > ( stock::abs ( gpu::format_srgb_decode ( static_cast < float > ( a [ i ] ) / 255.0f ) - gpu::format_srgb_decode ( static_cast < float > ( b [ i ] ) / 255.0f ) ) );

	return sum / 0.2140;

}

void tests::steadying_follows_what_moves ( check& report ) {

	materials_case one;
	stock::list < uint8_t > truth;
	stock::list < uint8_t > pixels;
	gpu::device on = reference_device_open ( report );
	const int32_t frames = 10;
	const float step = 0.134f;

	if ( gpu::device_valid ( on ) && streaks_begin ( report, one ) ) {

		stock::matrix4 tilted = stock::rotation ( stock::axis_angle ( { 0.0f, 0.0f, 1.0f }, 0.14f ) );

		one.motion.shutter = 0.0f;
		one.size = 64;
		one.time_step = 1.0 / 60.0;
		stock::bytes_copy ( one.items [ 0 ].model, &tilted, 64 );
		one.items [ 0 ].model [ 12 ] = step * static_cast < float > ( frames - 1 ) - 0.7f;
		one.anti_aliasing = POST_SAMPLES_8;

		bool drawn = materials_draw ( report, on, one, truth );
		double off [ 5 ] = { };

		one.anti_aliasing = POST_ALIASED;

		if ( drawn && materials_draw ( report, on, one, pixels ) )
			off [ 0 ] = steadying_apart ( pixels, truth );

		one.anti_aliasing = POST_TEMPORAL;

		if ( drawn && materials_draw ( report, on, one, pixels, frames ) )
			off [ 4 ] = steadying_apart ( pixels, truth );

		one.slide = step;

		for ( int32_t way = 0; drawn && way < 3; way++ ) {

			one.items [ 0 ].model [ 12 ] = -0.7f;
			one.moved_over = way == 1 ? 1.0 / 30.0 : 0.0;
			one.origin_step = way == 2 ? static_cast < double > ( -step ) : 0.0;

			if ( materials_draw ( report, on, one, pixels, frames ) )
				off [ way + 1 ] = steadying_apart ( pixels, truth );

		}

		stock::writer said;

		said.add ( "a tilted pane that slides 4.3 pixels a frame is " ).fixed ( off [ 2 ], 1 ).add ( " pixels of light from one drawn with eight samples, " ).fixed ( off [ 0 ], 1 ).add ( " with one sample and " ).fixed ( off [ 1 ], 1 ).add ( " when its motion is not known, and " ).fixed ( off [ 4 ], 1 ).add ( " when it stands still" );
		report.expect ( off [ 2 ] > 0.0 && off [ 2 ] < off [ 0 ] * 0.8 && off [ 2 ] < off [ 1 ] * 0.25, said.get ( ) );
		report.expect ( off [ 3 ] > 0.0 && off [ 3 ] < off [ 0 ] * 0.8, stock::writer ( ).add ( "and " ).fixed ( off [ 3 ], 1 ).add ( " when it is the camera that walks past" ).get ( ) );

	}

	gpu::device_close ( on );
	os::folder_remove_tree ( one.root );

}

void tests::steadying_matches_on_the_graphics_card ( check& report ) {

	gpu_session session;
	stock::list < uint8_t > wanted;
	stock::list < uint8_t > pixels;
	gpu::device on = reference_device_open ( report );
	bool fine = gpu::device_valid ( on ) && steadying_draw ( report, on, 0.0f, 0.037f, 10, POST_TEMPORAL, wanted );

	gpu::device_close ( on );

	if ( !fine || !gpu_begin ( "steadying_matches_on_the_graphics_card", report, session ) )
		return;

	fine = steadying_draw ( report, session.device, 0.0f, 0.037f, 10, POST_TEMPORAL, pixels );
	gpu_end ( session );

	if ( !fine )
		return;

	float worst = 0.0f;

	for ( int32_t i = 0; i < POST_TESTS_SIZE * POST_TESTS_SIZE; i++ )
		worst = stock::max ( worst, stock::abs ( steadying_covered ( pixels, i % POST_TESTS_SIZE, i / POST_TESTS_SIZE ) - steadying_covered ( wanted, i % POST_TESTS_SIZE, i / POST_TESTS_SIZE ) ) );

	report.expect ( worst < 0.05f, stock::writer ( ).add ( "after ten sliding frames every pixel's cover is within " ).fixed ( static_cast < double > ( worst ), 3 ).add ( " of the reference's" ).get ( ) );

}

void tests::steadying_tests ( suite& into ) {

	into.add ( "steadying_places_fill_the_pixel", steadying_places_fill_the_pixel );
	into.add ( "steadying_finds_where_a_point_was", steadying_finds_where_a_point_was );
	into.add ( "steadying_gathers_an_edge", steadying_gathers_an_edge );
	into.add ( "steadying_follows_a_moving_camera", steadying_follows_a_moving_camera );
	into.add ( "steadying_follows_what_moves", steadying_follows_what_moves );
	into.add ( "steadying_matches_on_the_graphics_card", steadying_matches_on_the_graphics_card );

}