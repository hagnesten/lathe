#include "tests/gif_tests/gif_tests.h"
#include "tests/image_files_tests/image_files_tests.h"
#include "image/aseprite/sheet/sheet.h"
#include "image/decoding/decoding.h"
#include "image/gif/gif.h"
#include "image/output/output.h"
#include "stock/essentials/basics/basics.h"
#include "stock/memory/bytes/bytes.h"

void tests::gif_head ( stock::list < uint8_t >& into, int32_t width, int32_t height, const uint8_t* palette, int32_t color_bits ) {

	into.clear ( );
	image::put_bytes ( into, reinterpret_cast < const uint8_t* > ( "GIF89a" ), 6 );
	image::put_le16 ( into, static_cast < uint32_t > ( width ) );
	image::put_le16 ( into, static_cast < uint32_t > ( height ) );
	image::put8 ( into, static_cast < uint32_t > ( 0x80 | ( color_bits - 1 ) ) );
	image::put_le16 ( into, 0 );
	image::put_bytes ( into, palette, 3 << color_bits );

}

void tests::gif_control ( stock::list < uint8_t >& into, int32_t dispose, int32_t delay, int32_t transparent ) {

	image::put_be16 ( into, 0x21F9 );
	image::put8 ( into, 4 );
	image::put8 ( into, static_cast < uint32_t > ( dispose * 4 + ( transparent >= 0 ? 1 : 0 ) ) );
	image::put_le16 ( into, static_cast < uint32_t > ( delay ) );
	image::put8 ( into, transparent >= 0 ? static_cast < uint32_t > ( transparent ) : 0 );
	image::put8 ( into, 0 );

}

void tests::gif_image ( stock::list < uint8_t >& into, const int32_t place [ 4 ], bool interlaced, int32_t least, const uint8_t* stored, bool clears ) {

	stock::list < uint8_t > packed;

	image::put8 ( into, 0x2C );

	for ( int32_t i = 0; i < 4; i++ )
		image::put_le16 ( into, static_cast < uint32_t > ( place [ i ] ) );

	image::put8 ( into, interlaced ? 0x40 : 0 );
	image::put8 ( into, static_cast < uint32_t > ( least ) );
	gif_pack ( stored, place [ 2 ] * place [ 3 ], least, clears, packed );

	for ( int32_t at = 0; at < packed.count ( ); at += 255 ) {

		int32_t size = stock::min ( 255, packed.count ( ) - at );

		image::put8 ( into, static_cast < uint32_t > ( size ) );
		image::put_bytes ( into, packed.data ( ) + at, size );

	}

	image::put8 ( into, 0 );

}

void tests::gif_pack ( const uint8_t* indices, int32_t count, int32_t least, bool clears, stock::list < uint8_t >& into ) {

	stock::list < int16_t > after;
	int32_t clear = 1 << least;
	int32_t next = clear + 2;
	int32_t bits = least + 1;
	int32_t prefix = indices [ 0 ];
	uint32_t held = static_cast < uint32_t > ( clear );
	int32_t held_bits = bits;

	after.fill ( GIF_CODES * 256, -1 );

	for ( int32_t i = 1; i <= count + 1; i++ ) {

		int32_t symbol = i < count ? indices [ i ] : 0;
		int16_t* known = i < count ? &after [ prefix * 256 + symbol ] : nullptr;

		if ( known && *known >= 0 ) {

			prefix = *known;

			continue;

		}

		held |= static_cast < uint32_t > ( i <= count ? prefix : clear + 1 ) << held_bits;
		held_bits += bits;

		if ( known && next < GIF_CODES ) {

			*known = static_cast < int16_t > ( next++ );

			if ( next > 1 << bits && bits < GIF_CODE_BITS_MOST )
				bits++;

		} else if ( known && clears ) {

			held |= static_cast < uint32_t > ( clear ) << held_bits;
			held_bits += bits;
			after.fill ( GIF_CODES * 256, -1 );
			next = clear + 2;
			bits = least + 1;

		}

		prefix = symbol;

		for ( ; held_bits >= 8; held_bits -= 8 ) {

			image::put8 ( into, held & 255 );
			held >>= 8;

		}

	}

	image::put8 ( into, held & 255 );

}

image::status tests::gif_sheet ( const uint8_t* bytes, int64_t size, image::picture& into ) {

	stock::text why;

	return image::decoding_read ( bytes, size, nullptr, into, why ) ? image::status::OK : image::status::BAD_DATA;

}

void tests::gif_shows_frames_over_each_other ( check& report ) {

	const uint8_t palette [ 12 ] = { 255, 0, 0, 0, 255, 0, 0, 0, 255, 9, 9, 9 };
	const uint8_t red [ 6 ] = { 0, 0, 0, 0, 0, 0 };
	const uint8_t dots [ 2 ] = { 1, 3 };
	const uint8_t blue [ 1 ] = { 2 };
	const int32_t whole [ 4 ] = { 0, 0, 3, 2 };
	const int32_t right [ 4 ] = { 1, 1, 2, 1 };
	const int32_t corner [ 4 ] = { 0, 0, 1, 1 };
	const char* wanted [ 5 ] = { "RRRRRR", "RRRRGR", "BRRRRR", "RRRRGR", "BRRR.." };
	const int32_t durations [ 5 ] = { 100, 200, 50, 100, 100 };
	stock::list < uint8_t > file;
	image::aseprite_file read;
	stock::text why;

	gif_head ( file, 3, 2, palette, 2 );
	gif_control ( file, GIF_KEEP, 0, -1 );
	gif_image ( file, whole, false, 2, red, true );
	gif_control ( file, GIF_RESTORE, 20, 3 );
	gif_image ( file, right, false, 2, dots, true );
	gif_control ( file, GIF_RESTORE, 5, -1 );
	gif_image ( file, corner, false, 2, blue, true );
	gif_control ( file, GIF_CLEAR, 1, 3 );
	gif_image ( file, right, false, 2, dots, true );
	gif_image ( file, corner, false, 2, blue, true );
	image::put8 ( file, 0x3B );

	if ( !report.expect ( image::gif_read ( file.data ( ), file.count ( ), read, why ) && read.frames.count ( ) == 5, why.get ( ) ) )
		return;

	for ( int32_t f = 0; f < 5; f++ ) {

		bool same = read.frames [ f ].duration == durations [ f ];

		for ( int32_t i = 0; i < 6; i++ ) {

			const uint8_t* pixel = read.cels [ f ].data.data ( ) + i * 4;
			char seen = pixel [ 3 ] == 0 ? '.' : pixel [ 0 ] == 255 ? 'R' : pixel [ 1 ] == 255 ? 'G' : 'B';

			same = same && seen == wanted [ f ] [ i ];

		}

		report.expect ( same, f == 1 ? "a clear pixel leaves the picture below" : f == 2 ? "a frame that is put back leaves no trace" : f == 4 ? "a frame that is cleared leaves a hole" : "frames show for their time, a tenth of a second when none is given" );

	}

}

void tests::gif_reads_full_code_tables ( check& report ) {

	const int32_t whole [ 4 ] = { 0, 0, 200, 150 };
	uint8_t palette [ 768 ];
	stock::list < uint8_t > indices;
	uint32_t seed = 5;

	for ( int32_t i = 0; i < 768; i++ )
		palette [ i ] = static_cast < uint8_t > ( i / 3 );

	for ( int32_t i = 0; i < 30000; i++ )
		indices.push ( static_cast < uint8_t > ( i < 20000 ? image_files_noise ( seed ) : 7 ) );

	for ( int32_t clears = 0; clears < 2; clears++ ) {

		stock::list < uint8_t > file;
		image::aseprite_file read;
		stock::text why;

		gif_head ( file, 200, 150, palette, 8 );
		gif_image ( file, whole, false, 8, indices.data ( ), clears == 1 );
		image::put8 ( file, 0x3B );

		bool same = image::gif_read ( file.data ( ), file.count ( ), read, why );

		for ( int32_t i = 0; same && i < 30000; i++ )
			same = read.cels [ 0 ].data [ i * 4 ] == indices [ i ];

		report.expect ( same, clears == 1 ? "a table that fills up and starts over reads back" : "and so does one that stays full" );

	}

}

void tests::gif_reads_interlaced_rows ( check& report ) {

	const uint8_t palette [ 12 ] = { 0, 0, 0, 1, 0, 0, 2, 0, 0, 3, 0, 0 };
	const uint8_t stored [ 10 ] = { 0, 1, 2, 3, 0, 1, 2, 3, 0, 1 };
	const uint8_t wanted [ 10 ] = { 0, 1, 3, 2, 2, 3, 0, 0, 1, 1 };
	const int32_t tall [ 4 ] = { 0, 0, 1, 10 };
	stock::list < uint8_t > file;
	image::aseprite_file read;
	stock::text why;

	gif_head ( file, 1, 10, palette, 2 );
	gif_image ( file, tall, true, 2, stored, true );
	image::put8 ( file, 0x3B );

	bool same = image::gif_read ( file.data ( ), file.count ( ), read, why );

	for ( int32_t i = 0; same && i < 10; i++ )
		same = read.cels [ 0 ].data [ i * 4 ] == wanted [ i ];

	report.expect ( same, "rows stored as 0 and 8, then 4, then 2 and 6, then the odd ones go to their places" );

}

void tests::gif_becomes_an_animated_sheet ( check& report ) {

	const uint8_t palette [ 12 ] = { 255, 0, 0, 0, 255, 0, 0, 0, 255, 9, 9, 9 };
	const int32_t whole [ 4 ] = { 0, 0, 2, 2 };
	stock::list < uint8_t > file;
	image::aseprite_file read;
	image::aseprite_sheet sheet;
	stock::text why;

	gif_head ( file, 2, 2, palette, 2 );

	for ( int32_t f = 0; f < 3; f++ ) {

		const uint8_t indices [ 4 ] = { static_cast < uint8_t > ( f ), static_cast < uint8_t > ( f ), static_cast < uint8_t > ( f ), static_cast < uint8_t > ( f ) };

		gif_control ( file, GIF_KEEP, 5, -1 );
		gif_image ( file, whole, false, 2, indices, true );

	}

	image::put8 ( file, 0x3B );
	report.expect ( image::decoding_frames ( file.data ( ), file.count ( ), read, why ) && image::aseprite_sheet_make ( read, -1, sheet, why ), why.get ( ) );
	report.expect ( sheet.columns == 2 && sheet.rows == 2 && sheet.clips.count ( ) == 1 && sheet.clips [ 0 ].count == 3 && sheet.clips [ 0 ].rate == 20.0f, "three frames of 50 ms are one clip of three cells at 20 a second" );
	report.expect ( image_files_pixel ( sheet.pixels, 0, 0, 255, 0, 0, 255 ) && image_files_pixel ( sheet.pixels, 2, 0, 0, 255, 0, 255 ) && image_files_pixel ( sheet.pixels, 0, 2, 0, 0, 255, 255 ), "laid out left to right, top to bottom" );

}

void tests::gif_survives_damage ( check& report ) {

	uint8_t palette [ 48 ] = { };
	stock::list < uint8_t > file;
	stock::list < uint8_t > indices;
	uint32_t seed = 3;
	const int32_t whole [ 4 ] = { 0, 0, 24, 16 };

	for ( int32_t i = 0; i < 384; i++ )
		indices.push ( static_cast < uint8_t > ( image_files_noise ( seed ) & 15 ) );

	gif_head ( file, 24, 16, palette, 4 );

	for ( int32_t f = 0; f < 3; f++ ) {

		gif_control ( file, f + 1, 5, f );
		gif_image ( file, whole, f == 1, 4, indices.data ( ), true );

	}

	image::put8 ( file, 0x3B );
	report.expect ( image_files_survive_damage ( file, gif_sheet, 91 ), "a file cut anywhere or scrambled 3000 times never harms" );

}

void tests::gif_tests ( suite& into ) {

	into.add ( "gif_shows_frames_over_each_other", gif_shows_frames_over_each_other );
	into.add ( "gif_reads_full_code_tables", gif_reads_full_code_tables );
	into.add ( "gif_reads_interlaced_rows", gif_reads_interlaced_rows );
	into.add ( "gif_becomes_an_animated_sheet", gif_becomes_an_animated_sheet );
	into.add ( "gif_survives_damage", gif_survives_damage );

}