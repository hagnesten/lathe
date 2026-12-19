#include "tests/apng_tests/apng_tests.h"
#include "image/png/png.h"
#include "stock/codecs/crc/crc.h"
#include "stock/math/scalar/scalar.h"
#include "stock/memory/bytes/bytes.h"

void tests::apng_pattern ( int32_t width, int32_t height, int32_t seed, stock::list < uint8_t >& out ) {

	out.clear ( );

	for ( int32_t y = 0; y < height; y++ ) {

		for ( int32_t x = 0; x < width; x++ ) {

			out.push ( static_cast < uint8_t > ( x * 7 + seed * 13 ) );
			out.push ( static_cast < uint8_t > ( y * 11 + seed ) );
			out.push ( static_cast < uint8_t > ( ( x ^ y ) * 5 + seed * 3 ) );
			out.push ( 255 );

		}

	}

}

int64_t tests::apng_find ( const stock::list < uint8_t >& file, const char* name, int32_t nth ) {

	int64_t at = PNG_SIGNATURE_BYTES;
	int32_t seen = 0;

	while ( at + 12 <= file.count ( ) ) {

		uint32_t length = image::png_load32 ( file.data ( ) + at );

		if ( stock::bytes_equal ( file.data ( ) + at + 4, name, 4 ) && seen++ == nth )
			return at;

		at += 12 + static_cast < int64_t > ( length );

	}

	return -1;

}

void tests::apng_seal ( stock::list < uint8_t >& file, int64_t chunk ) {

	uint32_t length = image::png_load32 ( file.data ( ) + chunk );
	uint32_t sum = stock::crc32 ( file.data ( ) + chunk + 4, static_cast < int64_t > ( length ) + 4 );
	uint8_t* check = file.data ( ) + chunk + 8 + length;

	check [ 0 ] = static_cast < uint8_t > ( sum >> 24 );
	check [ 1 ] = static_cast < uint8_t > ( sum >> 16 );
	check [ 2 ] = static_cast < uint8_t > ( sum >> 8 );
	check [ 3 ] = static_cast < uint8_t > ( sum );

}

bool tests::apng_matches ( const image::picture& got, const uint8_t* wanted ) {

	return got.form == image::layout::RGBA8 && !got.empty ( ) && stock::bytes_equal ( got.pixels, wanted, got.bytes ( ) );

}

void tests::apng_writes_frames_that_read_back_exactly ( check& report ) {

	const int32_t width = 32;
	const int32_t height = 24;
	stock::list < uint8_t > first;
	stock::list < uint8_t > second;
	stock::list < uint8_t > third;

	apng_pattern ( width, height, 1, first );
	second.add ( first.data ( ), first.count ( ) );

	for ( int32_t y = 5; y < 9; y++ )
		for ( int32_t x = 10; x < 15; x++ )
			second [ ( y * width + x ) * 4 ] = static_cast < uint8_t > ( 255 - second [ ( y * width + x ) * 4 ] );

	third.add ( second.data ( ), second.count ( ) );
	third [ ( 2 * width + 3 ) * 4 + 1 ] ^= 0xFF;
	third [ ( 20 * width + 28 ) * 4 + 2 ] ^= 0xFF;

	image::apng_writer writer;

	report.expect ( image::apng_begin ( writer, width, height, 1, 30 ), "a writer starts for 32 by 24 frames at 30 a second" );

	bool added = image::apng_add ( writer, first.data ( ) ) && image::apng_add ( writer, second.data ( ) ) && image::apng_add ( writer, second.data ( ) ) && image::apng_add ( writer, third.data ( ) );

	report.expect ( added, "four frames are added" );
	report.same ( writer.frames, 3, "a frame equal to the one before lengthens it instead of adding a frame" );

	stock::list < uint8_t > file;
	stock::list < image::apng_frame > frames;
	int32_t plays = -1;

	report.expect ( image::apng_finish ( writer, 0, file ), "the animation is written" );

	image::status read = image::apng_read ( file.data ( ), file.count ( ), frames, plays );

	report.expect ( read == image::status::OK, "the animation reads back" );

	if ( !report.same ( frames.count ( ), 3, "three frames read back" ) )
		return;

	report.expect ( apng_matches ( frames [ 0 ].image, first.data ( ) ) && apng_matches ( frames [ 1 ].image, second.data ( ) ) && apng_matches ( frames [ 2 ].image, third.data ( ) ), "every frame reads back to the exact pixels written" );
	report.expect ( frames [ 0 ].delay_numerator == 1 && frames [ 1 ].delay_numerator == 2 && frames [ 2 ].delay_numerator == 1 && frames [ 1 ].delay_denominator == 30, "the merged frame shows for two thirtieths of a second, the others for one" );
	report.same ( plays, 0, "the animation loops forever" );

	image::picture still;

	report.expect ( image::png_read ( file.data ( ), file.count ( ), still ) == image::status::OK && apng_matches ( still, first.data ( ) ), "a reader that knows no animation shows the first frame" );

}

void tests::apng_stores_only_the_changed_box ( check& report ) {

	const int32_t width = 32;
	const int32_t height = 24;
	stock::list < uint8_t > before;
	stock::list < uint8_t > after;
	int32_t box [ 4 ] = { -1, -1, -1, -1 };

	apng_pattern ( width, height, 4, before );
	after.add ( before.data ( ), before.count ( ) );
	report.expect ( !image::apng_changed ( before.data ( ), after.data ( ), width, height, 0, box ), "equal frames have no changed box" );

	after [ ( 7 * width + 9 ) * 4 + 3 ] = 0;
	report.expect ( image::apng_changed ( before.data ( ), after.data ( ), width, height, 0, box ) && box [ 0 ] == 9 && box [ 1 ] == 7 && box [ 2 ] == 1 && box [ 3 ] == 1, "one changed pixel is a one-pixel box" );

	after [ ( 1 * width + 30 ) * 4 ] ^= 1;
	after [ ( 22 * width + 2 ) * 4 + 1 ] ^= 1;
	report.expect ( image::apng_changed ( before.data ( ), after.data ( ), width, height, 0, box ) && box [ 0 ] == 2 && box [ 1 ] == 1 && box [ 2 ] == 29 && box [ 3 ] == 22, "far apart changes give the box around them all" );

	stock::list < uint8_t > moved;
	image::apng_writer writer;
	stock::list < uint8_t > file;

	moved.add ( before.data ( ), before.count ( ) );

	for ( int32_t y = 12; y < 16; y++ )
		for ( int32_t x = 20; x < 26; x++ )
			moved [ ( y * width + x ) * 4 + 2 ] ^= 0x55;

	image::apng_begin ( writer, width, height, 1, 60 );
	image::apng_add ( writer, before.data ( ) );
	image::apng_add ( writer, moved.data ( ) );
	image::apng_finish ( writer, 1, file );

	int64_t at = apng_find ( file, "fcTL", 1 );
	image::apng_control control;

	report.expect ( at > 0 && image::apng_control_read ( file.data ( ) + at + 8, image::png_load32 ( file.data ( ) + at ), control ), "the second frame has its control chunk" );
	report.expect ( control.x == 20 && control.y == 12 && control.width == 6 && control.height == 4 && control.sequence == 1, "the second frame holds only the six by four box that changed" );
	report.expect ( control.blend == APNG_BLEND_OVER, "an opaque change is blended over the frame before, so kept pixels in its box can be stored clear" );

	stock::list < uint8_t > part;
	int64_t stride = static_cast < int64_t > ( width ) * 4;
	int64_t corner = 12 * stride + 19 * 4;

	report.expect ( image::apng_clear_kept ( before.data ( ) + corner, moved.data ( ) + corner, stride, 8, 1, 0, part ) && part [ 3 ] == 0 && part [ 7 ] == 255 && part [ 6 ] == moved [ static_cast < int32_t > ( corner ) + 6 ], "kept pixels are stored clear and changed ones as they are" );

	moved [ static_cast < int32_t > ( corner ) + 7 ] = 200;
	report.expect ( !image::apng_clear_kept ( before.data ( ) + corner, moved.data ( ) + corner, stride, 8, 1, 0, part ), "a changed pixel that is not opaque cannot be blended over, so the box is stored as it is" );
	report.expect ( apng_find ( file, "fdAT", 0 ) > at && image::png_load32 ( file.data ( ) + apng_find ( file, "fdAT", 0 ) + 8 ) == 2, "its data follows with the next sequence number" );

}

void tests::apng_tolerance_keeps_near_pixels_without_drift ( check& report ) {

	const int32_t width = 8;
	const int32_t height = 8;
	const int32_t count = 13;
	const int32_t creeping = ( 3 * width + 4 ) * 4;
	const int32_t jumping = ( 6 * width + 1 ) * 4 + 2;
	stock::list < uint8_t > frame;
	stock::list < uint8_t > recorded;
	image::apng_writer writer;

	apng_pattern ( width, height, 2, frame );
	frame [ creeping ] = 100;
	image::apng_begin ( writer, width, height, 1, 30 );
	writer.tolerance = 6;

	for ( int32_t f = 0; f < count; f++ ) {

		if ( f > 0 )
			frame [ creeping ] = static_cast < uint8_t > ( frame [ creeping ] + 1 );

		if ( f == 9 )
			frame [ jumping ] = static_cast < uint8_t > ( frame [ jumping ] ^ 0x80 );

		image::apng_add ( writer, frame.data ( ) );
		recorded.add ( frame.data ( ), frame.count ( ) );

	}

	stock::list < uint8_t > file;
	stock::list < image::apng_frame > frames;
	int32_t plays = 0;

	image::apng_finish ( writer, 0, file );
	report.expect ( image::apng_read ( file.data ( ), file.count ( ), frames, plays ) == image::status::OK, "the animation reads back" );

	if ( !report.same ( frames.count ( ), 3, "a pixel creeping one step a frame shows a new frame only when it has moved past the tolerance, and the jump makes the third" ) )
		return;

	int32_t source = 0;
	int32_t worst = 0;

	for ( int32_t k = 0; k < frames.count ( ); k++ ) {

		for ( int32_t held = 0; held < frames [ k ].delay_numerator && source < count; held++, source++ ) {

			const uint8_t* shown = frames [ k ].image.pixels;
			const uint8_t* wanted = recorded.data ( ) + static_cast < int64_t > ( source ) * width * height * 4;

			for ( int32_t i = 0; i < width * height; i++ ) {

				int32_t apart = 0;

				for ( int32_t c = 0; c < 3; c++ )
					apart += stock::abs ( static_cast < int32_t > ( shown [ i * 4 + c ] ) - wanted [ i * 4 + c ] );

				worst = stock::max ( worst, apart );

			}

		}

	}

	report.same ( source, count, "the frames' delays cover every recorded frame" );
	report.expect ( worst <= 6, "no shown pixel is ever further from what was recorded than the tolerance, so small changes never add up" );

}

void tests::apng_reads_blending_and_disposal ( check& report ) {

	const uint8_t red [ 4 ] = { 255, 0, 0, 255 };
	const uint8_t blue [ 4 ] = { 0, 0, 255, 128 };
	const uint8_t green [ 4 ] = { 0, 255, 0, 255 };
	const uint8_t white [ 4 ] = { 255, 255, 255, 255 };
	const int32_t boxes [ 4 ] [ 4 ] = { { 0, 0, 4, 4 }, { 1, 1, 2, 2 }, { 0, 0, 1, 1 }, { 3, 3, 1, 1 } };
	const uint8_t* colors [ 4 ] = { red, blue, green, white };
	const uint8_t disposals [ 4 ] = { APNG_DISPOSE_NONE, APNG_DISPOSE_PREVIOUS, APNG_DISPOSE_BACKGROUND, APNG_DISPOSE_NONE };
	const uint8_t blends [ 4 ] = { APNG_BLEND_SOURCE, APNG_BLEND_OVER, APNG_BLEND_SOURCE, APNG_BLEND_SOURCE };
	const uint8_t signature [ PNG_SIGNATURE_BYTES ] = { 137, 80, 78, 71, 13, 10, 26, 10 };
	stock::list < uint8_t > file;
	stock::list < uint8_t > head;
	stock::list < uint8_t > animation;
	uint32_t sequence = 0;

	image::png_store32 ( head, 4 );
	image::png_store32 ( head, 4 );
	head.push ( 8 );
	head.push ( 6 );
	head.push ( 0 );
	head.push ( 0 );
	head.push ( 0 );
	image::png_store32 ( animation, 4 );
	image::png_store32 ( animation, 1 );
	file.add ( signature, PNG_SIGNATURE_BYTES );
	image::png_chunk ( file, "IHDR", head.data ( ), head.count ( ) );
	image::png_chunk ( file, "acTL", animation.data ( ), animation.count ( ) );

	for ( int32_t f = 0; f < 4; f++ ) {

		stock::list < uint8_t > pixels;
		stock::list < uint8_t > raw;
		stock::list < uint8_t > packed;
		image::apng_control control;

		for ( int32_t i = 0; i < boxes [ f ] [ 2 ] * boxes [ f ] [ 3 ]; i++ )
			pixels.add ( colors [ f ], 4 );

		image::png_filter ( pixels.data ( ), static_cast < int64_t > ( boxes [ f ] [ 2 ] ) * 4, boxes [ f ] [ 2 ], boxes [ f ] [ 3 ], 4, false, raw );
		image::png_pack ( raw, packed );
		control.sequence = sequence++;
		control.x = boxes [ f ] [ 0 ];
		control.y = boxes [ f ] [ 1 ];
		control.width = boxes [ f ] [ 2 ];
		control.height = boxes [ f ] [ 3 ];
		control.delay_numerator = 1;
		control.delay_denominator = 10;
		control.dispose = disposals [ f ];
		control.blend = blends [ f ];
		image::apng_control_write ( file, control );

		if ( f == 0 ) {

			image::png_chunk ( file, "IDAT", packed.data ( ), packed.count ( ) );

		} else {

			stock::list < uint8_t > data;

			image::png_store32 ( data, sequence++ );
			data.add ( packed.data ( ), packed.count ( ) );
			image::png_chunk ( file, "fdAT", data.data ( ), data.count ( ) );

		}

	}

	image::png_chunk ( file, "IEND", nullptr, 0 );

	stock::list < image::apng_frame > frames;
	int32_t plays = 0;

	report.expect ( image::apng_read ( file.data ( ), file.count ( ), frames, plays ) == image::status::OK, "a hand-made animation with every blend and disposal reads" );

	if ( !report.same ( frames.count ( ), 4, "four frames read back" ) )
		return;

	report.same ( plays, 1, "it plays once" );

	const uint8_t* mixed = frames [ 1 ].image.row ( 1 ) + 4;

	report.close ( mixed [ 0 ], 127.0, 1.0, "half-clear blue over red keeps half the red" );
	report.close ( mixed [ 2 ], 128.0, 1.0, "and gains half the blue" );
	report.same ( mixed [ 3 ], 255, "over an opaque frame the result stays opaque" );
	report.expect ( stock::bytes_equal ( frames [ 1 ].image.row ( 0 ), red, 4 ), "outside the blended box the red stays" );

	bool restored = true;

	for ( int32_t y = 0; y < 4; y++ )
		for ( int32_t x = 0; x < 4; x++ )
			restored = restored && stock::bytes_equal ( frames [ 2 ].image.row ( y ) + x * 4, x == 0 && y == 0 ? green : red, 4 );

	report.expect ( restored, "disposing to previous puts back what was under the blended box before the next frame" );

	const uint8_t clear [ 4 ] = { 0, 0, 0, 0 };

	report.expect ( stock::bytes_equal ( frames [ 3 ].image.row ( 0 ), clear, 4 ) && stock::bytes_equal ( frames [ 3 ].image.row ( 3 ) + 12, white, 4 ) && stock::bytes_equal ( frames [ 3 ].image.row ( 2 ) + 8, red, 4 ), "disposing to background clears the green pixel, and the white one is drawn" );

}

void tests::apng_refuses_damaged_files ( check& report ) {

	const int32_t width = 16;
	const int32_t height = 12;
	stock::list < uint8_t > frame;
	stock::list < uint8_t > file;
	image::apng_writer writer;

	image::apng_begin ( writer, width, height, 1, 30 );

	for ( int32_t seed = 1; seed <= 3; seed++ ) {

		apng_pattern ( width, height, seed, frame );
		image::apng_add ( writer, frame.data ( ) );

	}

	image::apng_finish ( writer, 0, file );

	stock::list < image::apng_frame > frames;
	int32_t plays = 0;

	report.expect ( image::apng_read ( file.data ( ), file.count ( ), frames, plays ) == image::status::OK && frames.count ( ) == 3, "the untouched file reads with three frames" );

	stock::list < uint8_t > broken;
	int64_t at = apng_find ( file, "fcTL", 1 );

	broken.add ( file.data ( ), file.count ( ) );
	broken [ static_cast < int32_t > ( at + 11 ) ] = 99;
	apng_seal ( broken, at );
	report.expect ( image::apng_read ( broken.data ( ), broken.count ( ), frames, plays ) == image::status::BAD_DATA, "a frame out of sequence is refused" );

	broken.clear ( );
	broken.add ( file.data ( ), file.count ( ) );
	broken [ static_cast < int32_t > ( at + 8 + 15 ) ] = static_cast < uint8_t > ( width );
	apng_seal ( broken, at );
	report.expect ( image::apng_read ( broken.data ( ), broken.count ( ), frames, plays ) == image::status::BAD_DATA, "a frame reaching past the canvas is refused" );

	int64_t head = apng_find ( file, "acTL", 0 );

	broken.clear ( );
	broken.add ( file.data ( ), file.count ( ) );
	broken [ static_cast < int32_t > ( head + 11 ) ] = 5;
	apng_seal ( broken, head );
	report.expect ( image::apng_read ( broken.data ( ), broken.count ( ), frames, plays ) == image::status::BAD_DATA, "an animation with fewer frames than it declares is refused" );

	int32_t accepted = 0;

	for ( int32_t cut = 0; cut < file.count ( ); cut += 7 )
		if ( image::apng_read ( file.data ( ), cut, frames, plays ) == image::status::OK )
			accepted++;

	report.same ( accepted, 0, "every cut-short copy is refused" );

	accepted = 0;
	broken.clear ( );
	broken.add ( file.data ( ), file.count ( ) );

	for ( int32_t i = 0; i < broken.count ( ); i += 5 ) {

		broken [ i ] ^= 0x24;

		if ( image::apng_read ( broken.data ( ), broken.count ( ), frames, plays ) == image::status::OK )
			accepted++;

		broken [ i ] ^= 0x24;

	}

	report.same ( accepted, 0, "a changed byte anywhere is caught" );

}

void tests::apng_tests ( suite& into ) {

	into.add ( "apng_writes_frames_that_read_back_exactly", apng_writes_frames_that_read_back_exactly );
	into.add ( "apng_stores_only_the_changed_box", apng_stores_only_the_changed_box );
	into.add ( "apng_tolerance_keeps_near_pixels_without_drift", apng_tolerance_keeps_near_pixels_without_drift );
	into.add ( "apng_reads_blending_and_disposal", apng_reads_blending_and_disposal );
	into.add ( "apng_refuses_damaged_files", apng_refuses_damaged_files );

}