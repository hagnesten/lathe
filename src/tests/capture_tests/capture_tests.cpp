#include "tests/capture_tests/capture_tests.h"
#include "tests/gpu_tests/gpu_tests.h"
#include "tests/gpu_reference_tests/gpu_reference_tests.h"
#include "program/capture/capture.h"
#include "image/png/png.h"
#include "stock/math/scalar/scalar.h"
#include "stock/strings/writer/writer.h"

void tests::capture_reads_sizes ( check& report ) {

	int32_t width = 1;
	int32_t height = 1;

	report.expect ( program::capture_size ( "1280x720", width, height ) && width == 1280 && height == 720, "a size reads as width x height" );
	report.expect ( program::capture_size ( nullptr, width, height ) && width == 1280, "no size keeps the default" );
	report.expect ( !program::capture_size ( "1280", width, height ) && !program::capture_size ( "8x8", width, height ) && !program::capture_size ( "100x100x" , width, height ) && !program::capture_size ( "99999x10", width, height ), "sizes without both sides, too small, with extra letters or too large are refused" );

}

void tests::capture_draws_the_showcase_on_the_reference ( check& report ) {

	gpu::device on = reference_device_open ( report );

	if ( !gpu::device_valid ( on ) )
		return;

	stock::list < uint8_t > pixels;
	stock::text why;
	bool drawn = program::capture_frame ( on, CAPTURE_TEST_WIDTH, CAPTURE_TEST_HEIGHT, nullptr, pixels, why );

	gpu::device_close ( on );

	if ( !report.expect ( drawn, drawn ? "the showcase is drawn on the reference" : why.get ( ) ) )
		return;

	auto at = [ & ] ( int32_t x, int32_t y, int32_t c ) { return static_cast < int32_t > ( pixels [ ( y * CAPTURE_TEST_WIDTH + x ) * 4 + c ] ); };

	report.expect ( at ( 2, 2, 0 ) == 18 && at ( 2, 2, 1 ) == 20 && at ( 2, 2, 2 ) == 23, "the background is the clear color" );
	report.expect ( at ( 30, 90, 0 ) == 27 && at ( 30, 90, 1 ) == 30 && at ( 30, 90, 2 ) == 35, "panels are their own gray" );
	report.expect ( at ( 14, 24, 2 ) > 200 && at ( 14, 24, 0 ) < 100, "the first circle is blue" );

	image::picture shot;
	image::picture back;
	stock::list < uint8_t > encoded;

	shot.create ( CAPTURE_TEST_WIDTH, CAPTURE_TEST_HEIGHT, image::layout::RGBA8 );
	stock::bytes_copy ( shot.pixels, pixels.data ( ), shot.bytes ( ) );
	report.expect ( image::png_write ( shot, encoded ) && image::png_read ( encoded.data ( ), encoded.count ( ), back ) == image::status::OK && back.same ( shot ), "the frame survives the trip through PNG" );

}

void tests::capture_matches_vulkan ( check& report ) {

	stock::list < uint8_t > hardware;
	stock::list < uint8_t > reference;
	stock::text why;
	gpu_session session;

	if ( !gpu_begin ( "capture_matches_vulkan", report, session ) )
		return;

	bool drawn = program::capture_frame ( session.device, CAPTURE_TEST_WIDTH, CAPTURE_TEST_HEIGHT, nullptr, hardware, why );

	gpu_end ( session );

	if ( !report.expect ( drawn, "the showcase is drawn on Vulkan" ) )
		return;

	gpu::device on = reference_device_open ( report );

	if ( !gpu::device_valid ( on ) )
		return;

	report.expect ( program::capture_frame ( on, CAPTURE_TEST_WIDTH, CAPTURE_TEST_HEIGHT, nullptr, reference, why ), "and on the reference" );
	gpu::device_close ( on );

	int32_t far = 0;
	int32_t worst = 0;

	for ( int32_t i = 0; i < hardware.count ( ); i++ ) {

		int32_t miss = stock::abs ( static_cast < int32_t > ( hardware [ i ] ) - reference [ i ] );

		worst = stock::max ( worst, miss );
		far += miss > 3 ? 1 : 0;

	}

	stock::writer line;

	line.add ( "the whole showcase matches the hardware within three steps (worst " ).number ( worst ).letter ( ')' );
	report.same ( far, 0, line.get ( ) );

}

void tests::capture_tests ( suite& into ) {

	into.add ( "capture_reads_sizes", capture_reads_sizes );
	into.add ( "capture_draws_the_showcase_on_the_reference", capture_draws_the_showcase_on_the_reference );
	into.add ( "capture_matches_vulkan", capture_matches_vulkan );

}