#include "tests/tiff_tests/tiff_tests.h"
#include "tests/image_files_tests/image_files_tests.h"
#include "tests/jpeg_tests/jpeg_tests.h"
#include "tests/jpeg_tools/jpeg_tools.h"
#include "image/decoding/decoding.h"
#include "image/output/output.h"
#include "image/tiff/tiff.h"
#include "stock/codecs/deflate/deflate.h"
#include "stock/essentials/basics/basics.h"
#include "stock/math/half/half.h"
#include "stock/math/scalar/scalar.h"
#include "stock/strings/writer/writer.h"

void tests::tiff_maker::number ( stock::list < uint8_t >& into, uint64_t value, int32_t bytes ) const {

	for ( int32_t i = 0; i < bytes; i++ )
		into.push ( static_cast < uint8_t > ( value >> ( ( big ? bytes - 1 - i : i ) * 8 ) ) );

}

void tests::tiff_maker::many ( int32_t which, int32_t type, const uint64_t* from, int32_t count ) {

	stock::list < uint64_t > held;

	held.add ( from, count );
	tags.push ( which );
	types.push ( type );
	values.push ( held );

}

void tests::tiff_maker::tag ( int32_t which, int32_t type, uint64_t value ) {

	many ( which, type, &value, 1 );

}

void tests::tiff_maker::basics ( int32_t across, int32_t down, int32_t bits, int32_t samples, int32_t look, int32_t packing ) {

	uint64_t depths [ 8 ] = { };

	for ( uint64_t& one : depths )
		one = static_cast < uint64_t > ( bits );

	tag ( 256, 4, static_cast < uint64_t > ( across ) );
	tag ( 257, 3, static_cast < uint64_t > ( down ) );
	many ( 258, 3, depths, samples );
	tag ( 259, 3, static_cast < uint64_t > ( packing ) );
	tag ( 262, 3, static_cast < uint64_t > ( look ) );
	tag ( 277, 3, static_cast < uint64_t > ( samples ) );

}

void tests::tiff_maker::finish ( stock::list < uint8_t >& out ) {

	stock::list < uint64_t > places;
	stock::list < uint64_t > sizes;
	stock::list < uint8_t > lines;
	int32_t step = wide ? 8 : 4;

	out.clear ( );
	image::put8 ( out, big ? 'M' : 'I' );
	image::put8 ( out, big ? 'M' : 'I' );
	number ( out, wide ? 43 : 42, 2 );

	if ( wide ) {

		number ( out, 8, 2 );
		number ( out, 0, 2 );

	}

	int64_t place = out.count ( ) + step;

	for ( const stock::list < uint8_t >& one : chunks ) {

		places.push ( static_cast < uint64_t > ( place ) );
		sizes.push ( static_cast < uint64_t > ( one.count ( ) ) );
		place += one.count ( );

	}

	many ( tiled ? 324 : 273, 4, places.data ( ), places.count ( ) );
	many ( tiled ? 325 : 279, 4, sizes.data ( ), sizes.count ( ) );

	int64_t table = place;

	for ( int32_t i = 0; i < tags.count ( ); i++ )
		table += image::tiff_type_bytes ( types [ i ] ) * values [ i ].count ( ) > step ? image::tiff_type_bytes ( types [ i ] ) * values [ i ].count ( ) : 0;

	number ( out, static_cast < uint64_t > ( table ), step );

	for ( const stock::list < uint8_t >& one : chunks )
		out.add ( one.data ( ), one.count ( ) );

	number ( lines, static_cast < uint64_t > ( tags.count ( ) ), wide ? 8 : 2 );

	for ( int32_t i = 0; i < tags.count ( ); i++ ) {

		int32_t bytes = image::tiff_type_bytes ( types [ i ] );
		stock::list < uint8_t > held;

		number ( lines, static_cast < uint64_t > ( tags [ i ] ), 2 );
		number ( lines, static_cast < uint64_t > ( types [ i ] ), 2 );
		number ( lines, static_cast < uint64_t > ( values [ i ].count ( ) ), step );

		for ( uint64_t value : values [ i ] )
			number ( held, value, bytes );

		if ( held.count ( ) > step ) {

			number ( lines, static_cast < uint64_t > ( out.count ( ) ), step );
			out.add ( held.data ( ), held.count ( ) );

		} else {

			lines.add ( held.data ( ), held.count ( ) );
			image::put_zeros ( lines, step - held.count ( ) );

		}

	}

	number ( lines, 0, step );
	out.add ( lines.data ( ), lines.count ( ) );

}

void tests::tiff_put_codes ( const stock::list < uint8_t >& from, stock::list < uint8_t >& out ) {

	stock::list < int32_t > before;
	stock::list < uint8_t > last;
	uint64_t held = 0;
	int32_t count = 0;
	int32_t width = 9;
	int32_t next = 258;
	int32_t current = -1;
	stock::list < int32_t > codes;
	stock::list < int32_t > widths;

	codes.push ( 256 );
	widths.push ( 9 );

	for ( int32_t i = 0; i <= from.count ( ); i++ ) {

		int32_t found = -1;

		for ( int32_t k = 0; i < from.count ( ) && current >= 0 && k < before.count ( ) && found < 0; k++ )
			if ( before [ k ] == current && last [ k ] == from [ i ] )
				found = 258 + k;

		if ( i < from.count ( ) && ( current < 0 || found >= 0 ) ) {

			current = current < 0 ? from [ i ] : found;

			continue;

		}

		if ( current < 0 )
			break;

		codes.push ( current );
		widths.push ( width );

		if ( i == from.count ( ) )
			break;

		before.push ( current );
		last.push ( uint8_t { from [ i ] } );
		next++;
		current = from [ i ];

		if ( next == 1 << width && width < 12 )
			width++;

		if ( next == 4094 ) {

			codes.push ( 256 );
			widths.push ( 12 );
			before.clear ( );
			last.clear ( );
			next = 258;
			width = 9;

		}

	}

	for ( int32_t i = 0; i < codes.count ( ); i++ ) {

		held = held << widths [ i ] | static_cast < uint64_t > ( codes [ i ] );
		count += widths [ i ];

		while ( count >= 8 ) {

			count -= 8;
			out.push ( static_cast < uint8_t > ( held >> count ) );

		}

	}

	if ( count > 0 )
		out.push ( static_cast < uint8_t > ( held << ( 8 - count ) ) );

}

void tests::tiff_put_runs ( const stock::list < uint8_t >& from, stock::list < uint8_t >& out ) {

	int32_t at = 0;

	while ( at < from.count ( ) ) {

		int32_t same = 1;

		while ( at + same < from.count ( ) && same < 128 && from [ at + same ] == from [ at ] )
			same++;

		if ( same > 1 ) {

			out.push ( static_cast < uint8_t > ( 1 - same ) );
			out.push ( uint8_t { from [ at ] } );
			at += same;

			continue;

		}

		int32_t apart = stock::min ( 5, from.count ( ) - at );

		out.push ( static_cast < uint8_t > ( apart - 1 ) );
		out.add ( from.data ( ) + at, apart );
		out.push ( 0x80 );
		at += apart;

	}

}

void tests::tiff_pack ( const stock::list < uint8_t >& from, int32_t packing, stock::list < uint8_t >& out ) {

	out.clear ( );

	if ( packing == TIFF_LZW )
		tiff_put_codes ( from, out );
	else if ( packing == TIFF_RUNS )
		tiff_put_runs ( from, out );
	else if ( packing == TIFF_PLAIN )
		out = from;
	else
		stock::deflate_zlib ( from.data ( ), from.count ( ), out );

}

void tests::tiff_color_file ( const image::picture& from, int32_t packing, int32_t guess, int32_t shape, tiff_maker& made ) {

	int32_t channels = from.channels ( );
	bool apart = shape == 2;
	int32_t wide = shape == 1 ? 16 : from.width;
	int32_t high = shape == 1 ? 16 : 7;
	int32_t together = apart ? 1 : channels;

	made.basics ( from.width, from.height, 8, channels, 2, packing );
	made.tag ( 317, 3, static_cast < uint64_t > ( guess ) );
	made.tiled = shape == 1;

	if ( channels == 4 )
		made.tag ( 338, 3, 2 );

	if ( apart )
		made.tag ( 284, 3, 2 );

	if ( made.tiled ) {

		made.tag ( 322, 3, 16 );
		made.tag ( 323, 3, 16 );

	} else {

		made.tag ( 278, 3, 7 );

	}

	for ( int32_t plane = 0; plane < ( apart ? channels : 1 ); plane++ ) {

		for ( int32_t top = 0; top < from.height; top += high ) {

			for ( int32_t left = 0; left < from.width; left += wide ) {

				stock::list < uint8_t > loose;
				stock::list < uint8_t > packed;
				int32_t rows = made.tiled ? high : stock::min ( high, from.height - top );

				for ( int32_t y = top; y < top + rows; y++ ) {

					for ( int32_t x = left; x < left + wide; x++ ) {

						for ( int32_t k = 0; k < together; k++ ) {

							int32_t place = ( x * channels ) + ( apart ? plane : k );
							int32_t earlier = place - channels;
							bool inside = x < from.width && y < from.height;
							int32_t value = inside ? from.row ( y ) [ place ] : 0;
							int32_t last = x > left && x - 1 < from.width && y < from.height ? from.row ( y ) [ earlier ] : 0;

							loose.push ( static_cast < uint8_t > ( guess == 2 ? value - last : value ) );

						}

					}

				}

				tiff_pack ( loose, packing, packed );
				made.chunks.push ( packed );

			}

		}

	}

}

void tests::tiff_reads_every_packing_and_shape ( check& report ) {

	const int32_t packings [ 4 ] = { TIFF_PLAIN, TIFF_LZW, TIFF_ZLIB, TIFF_RUNS };
	image::picture source;
	image::picture read;
	stock::list < uint8_t > file;

	jpeg_test_picture ( source, TIFF_TESTS_WIDE, TIFF_TESTS_HIGH, image::layout::RGBA8 );

	for ( int32_t i = 0; i < 48; i++ ) {

		tiff_maker made;
		int32_t packing = packings [ i % 4 ];
		int32_t shape = i / 4 % 3;
		int32_t guess = 1 + i / 12 % 2;

		made.big = i >= 24;
		made.wide = i % 5 == 0;
		tiff_color_file ( source, packing, guess, shape, made );
		made.finish ( file );

		image::status how = image::tiff_read ( file.data ( ), file.count ( ), read );

		report.expect ( how == image::status::OK && read.same ( source ), stock::writer ( ).add ( "packing " ).number ( packing ).add ( ", shape " ).number ( shape ).add ( ", guess " ).number ( guess ).add ( ": " ).add ( image::status_name ( how ) ).get ( ) );

	}

	tiff_maker turned;
	image::picture noise;

	image_files_random ( noise, 90, 60, image::layout::RGB8, 5 );
	tiff_color_file ( noise, TIFF_LZW, 1, 0, turned );
	turned.finish ( file );
	report.expect ( image::tiff_read ( file.data ( ), file.count ( ), read ) == image::status::OK && read.same ( noise ), "codes of every length" );

	tiff_maker whole;

	whole.tag ( 274, 3, 3 );
	tiff_color_file ( noise, TIFF_PLAIN, 1, 0, whole );
	whole.finish ( file );
	report.expect ( image::tiff_read ( file.data ( ), file.count ( ), read ) == image::status::OK && read.row ( 0 ) [ 0 ] == noise.row ( 59 ) [ 89 * 3 ], "a turned page is set upright" );
	report.expect ( image::decoding_sniff ( file.data ( ), file.count ( ) ) == image::decoding_kind::TIFF, "it is known by its first bytes" );

}

void tests::tiff_reads_every_depth ( check& report ) {

	const uint64_t colors [ 12 ] = { 0, 65535, 0, 257 * 9, 0, 0, 65535, 257 * 8, 0, 0, 0, 257 * 7 };
	stock::list < uint8_t > file;
	stock::list < uint8_t > data;
	image::picture read;

	tiff_maker bits;

	bits.basics ( 10, 2, 1, 1, TIFF_WHITE_ZERO, TIFF_PLAIN );

	const uint8_t two [ 4 ] = { 0xA0, 0x40, 0x00, 0x80 };

	data.add ( two, 4 );
	bits.chunks.push ( data );
	bits.finish ( file );
	report.expect ( image::tiff_read ( file.data ( ), file.count ( ), read ) == image::status::OK && read.form == image::layout::GRAY8 && read.pixels [ 0 ] == 0 && read.pixels [ 1 ] == 255 && read.pixels [ 9 ] == 0 && read.pixels [ 18 ] == 0 && read.pixels [ 19 ] == 255, "one bit, where zero is white" );

	tiff_maker named;

	named.basics ( 5, 1, 2, 1, TIFF_PALETTE, TIFF_PLAIN );
	named.many ( 320, 3, colors, 12 );
	data.clear ( );
	data.push ( 0x1B );
	data.push ( 0x40 );
	named.chunks.push ( data );
	named.finish ( file );
	report.expect ( image::tiff_read ( file.data ( ), file.count ( ), read ) == image::status::OK && image_files_pixel ( read, 1, 0, 255, 0, 0, 255 ) && image_files_pixel ( read, 3, 0, 9, 8, 7, 255 ) && image_files_pixel ( read, 4, 0, 255, 0, 0, 255 ), "two bits that name a color" );

	for ( int32_t big = 0; big < 2; big++ ) {

		tiff_maker deep;
		const uint64_t deeps [ 4 ] = { 0x1234, 0x8000, 0xFFFF, 0x0001 };

		deep.big = big == 1;
		deep.basics ( 2, 1, 16, 2, TIFF_BLACK_ZERO, TIFF_PLAIN );
		deep.tag ( 338, 3, 1 );
		data.clear ( );

		for ( uint64_t one : deeps )
			deep.number ( data, one, 2 );

		deep.chunks.push ( data );
		deep.finish ( file );
		report.expect ( image::tiff_read ( file.data ( ), file.count ( ), read ) == image::status::OK && read.form == image::layout::GRAY_ALPHA16 && read.premultiplied && image::load16 ( read.pixels ) == 0x1234 && image::load16 ( read.pixels + 6 ) == 1, "sixteen bits in either byte order, with alpha" );

	}

	tiff_maker signs;

	signs.basics ( 2, 1, 8, 1, TIFF_BLACK_ZERO, TIFF_PLAIN );
	signs.tag ( 339, 3, 2 );
	data.clear ( );
	data.push ( 0x80 );
	data.push ( 0x7F );
	signs.chunks.push ( data );
	signs.finish ( file );
	report.expect ( image::tiff_read ( file.data ( ), file.count ( ), read ) == image::status::OK && read.pixels [ 0 ] == 0 && read.pixels [ 1 ] == 255, "numbers with a sign fill the whole range" );

}

void tests::tiff_float_file ( const float* from, int32_t count, int32_t bits, bool guessed, bool big, stock::list < uint8_t >& out ) {

	tiff_maker made;
	stock::list < uint8_t > data;
	int32_t bytes = bits / 8;

	made.big = big;
	made.basics ( count, 1, bits, 1, TIFF_BLACK_ZERO, TIFF_ZLIB );
	made.tag ( 339, 3, 3 );
	made.tag ( 317, 3, guessed ? 3 : 1 );

	for ( int32_t i = 0; i < count; i++ ) {

		uint32_t whole = stock::float_bits ( from [ i ] );
		uint32_t shorter = ( whole >> 31 << 23 ) | ( whole << 1 == 0 ? 0 : ( ( whole >> 23 & 255 ) - 64 ) << 16 ) | ( whole >> 7 & 0xFFFF );
		uint64_t value = bits == 16 ? stock::half_from_float ( from [ i ] ) : bits == 24 ? shorter : bits == 32 ? whole : stock::double_bits ( from [ i ] );

		made.number ( data, value, bytes );

	}

	if ( guessed ) {

		stock::list < uint8_t > apart;

		for ( int32_t b = 0; b < bytes; b++ )
			for ( int32_t i = 0; i < count; i++ )
				apart.push ( uint8_t { data [ i * bytes + ( big ? b : bytes - 1 - b ) ] } );

		data = apart;

		for ( int32_t i = data.count ( ) - 1; i > 0; i-- )
			data [ i ] = static_cast < uint8_t > ( data [ i ] - data [ i - 1 ] );

	}

	stock::list < uint8_t > packed;

	tiff_pack ( data, TIFF_ZLIB, packed );
	made.chunks.push ( packed );
	made.finish ( out );

}

void tests::tiff_reads_floats ( check& report ) {

	const float values [ 6 ] = { 0.0f, 1.0f, -2.5f, 100.25f, 0.125f, 3.0f };
	const int32_t depths [ 4 ] = { 16, 24, 32, 64 };
	stock::list < uint8_t > file;
	image::picture read;

	for ( int32_t i = 0; i < 16; i++ ) {

		tiff_float_file ( values, 6, depths [ i % 4 ], ( i & 4 ) != 0, i >= 8, file );

		bool fine = image::tiff_read ( file.data ( ), file.count ( ), read ) == image::status::OK && read.form == image::layout::GRAY32F && !read.srgb;

		for ( int32_t k = 0; fine && k < 6; k++ )
			fine = image::load_float ( read.pixels + k * 4 ) == values [ k ];

		report.expect ( fine, stock::writer ( ).number ( depths [ i % 4 ] ).add ( "-bit floats, case " ).number ( i ).get ( ) );

	}

}

void tests::tiff_reads_inks_and_spread_colors ( check& report ) {

	stock::list < uint8_t > file;
	stock::list < uint8_t > data;
	image::picture read;
	tiff_maker inks;
	const uint8_t ink [ 8 ] = { 0, 255, 255, 0, 0, 0, 0, 255 };

	inks.basics ( 2, 1, 8, 4, TIFF_CMYK, TIFF_PLAIN );
	data.add ( ink, 8 );
	inks.chunks.push ( data );
	inks.finish ( file );
	report.expect ( image::tiff_read ( file.data ( ), file.count ( ), read ) == image::status::OK && image_files_pixel ( read, 0, 0, 255, 0, 0, 255 ) && image_files_pixel ( read, 1, 0, 0, 0, 0, 255 ), "four inks" );

	tiff_maker spread;
	const uint64_t two [ 2 ] = { 2, 2 };
	const uint8_t units [ 12 ] = { 10, 20, 30, 40, 128, 128, 76, 76, 76, 76, 85, 255 };

	spread.basics ( 3, 2, 8, 3, TIFF_YCBCR, TIFF_PLAIN );
	spread.many ( 530, 3, two, 2 );
	data.clear ( );
	data.add ( units, 12 );
	spread.chunks.push ( data );
	spread.finish ( file );
	report.expect ( image::tiff_read ( file.data ( ), file.count ( ), read ) == image::status::OK && image_files_pixel ( read, 1, 0, 20, 20, 20, 255 ) && image_files_pixel ( read, 0, 1, 30, 30, 30, 255 ) && image_files_pixel ( read, 2, 1, 254, 0, 0, 255 ), "brightness for each pixel, color for each four" );

}

void tests::tiff_reads_jpeg_strips ( check& report ) {

	stock::list < uint8_t > whole;
	stock::list < uint8_t > file;
	image::picture source;
	image::picture alone;
	image::picture read;
	jpeg_options options;

	jpeg_test_picture ( source, 40, 24, image::layout::RGB8 );
	jpeg_write ( source, options, whole );

	tiff_maker made;

	made.basics ( 40, 24, 8, 3, TIFF_YCBCR, TIFF_JPEG );
	made.chunks.push ( whole );
	made.finish ( file );

	bool fine = image::jpeg_read ( whole.data ( ), whole.count ( ), alone ) == image::status::OK && image::tiff_read ( file.data ( ), file.count ( ), read ) == image::status::OK;

	report.expect ( fine && read.width == 40 && read.height == 24 && jpeg_test_far ( read, alone ) == 0, "a strip packed as a JPEG gives the JPEG's pixels" );

	stock::list < uint8_t > tables;
	stock::list < uint8_t > strip;
	int32_t at = 2;

	image::put_be16 ( tables, 0xFFD8 );
	image::put_be16 ( strip, 0xFFD8 );

	while ( at + 4 < whole.count ( ) && whole [ at + 1 ] != 0xDA ) {

		int32_t length = ( whole [ at + 2 ] << 8 | whole [ at + 3 ] ) + 2;
		bool shared = whole [ at + 1 ] == 0xDB || whole [ at + 1 ] == 0xC4;

		( shared ? tables : strip ).add ( whole.data ( ) + at, length );
		at += length;

	}

	strip.add ( whole.data ( ) + at, whole.count ( ) - at );
	image::put_be16 ( tables, 0xFFD9 );

	stock::list < uint64_t > wide;

	for ( uint8_t one : tables )
		wide.push ( one );

	tiff_maker split;

	split.basics ( 40, 24, 8, 3, TIFF_YCBCR, TIFF_JPEG );
	split.many ( 347, 7, wide.data ( ), wide.count ( ) );
	split.chunks.push ( strip );
	split.finish ( file );
	fine = image::tiff_read ( file.data ( ), file.count ( ), read ) == image::status::OK;
	report.expect ( fine && jpeg_test_far ( read, alone ) == 0, "with its tables once for the whole file" );

}

void tests::tiff_survives_damage ( check& report ) {

	const float values [ 6 ] = { 0.0f, 1.0f, -2.5f, 100.25f, 0.125f, 3.0f };
	stock::list < uint8_t > file;
	image::picture source;

	jpeg_test_picture ( source, TIFF_TESTS_WIDE, TIFF_TESTS_HIGH, image::layout::RGBA8 );

	for ( int32_t i = 0; i < 4; i++ ) {

		const int32_t packings [ 4 ] = { TIFF_LZW, TIFF_ZLIB, TIFF_RUNS, TIFF_PLAIN };
		tiff_maker made;

		made.big = i == 1;
		made.wide = i == 2;
		tiff_color_file ( source, packings [ i ], 1 + i % 2, i % 3, made );
		made.finish ( file );
		report.expect ( image_files_survive_damage ( file, image::tiff_read, 70u + static_cast < uint32_t > ( i ) ), "a file cut anywhere or scrambled never harms" );

	}

	tiff_float_file ( values, 6, 32, true, false, file );
	report.expect ( image_files_survive_damage ( file, image::tiff_read, 75 ), "nor does one of floats" );

}

void tests::tiff_tests ( suite& into ) {

	into.add ( "tiff_reads_every_packing_and_shape", tiff_reads_every_packing_and_shape );
	into.add ( "tiff_reads_every_depth", tiff_reads_every_depth );
	into.add ( "tiff_reads_floats", tiff_reads_floats );
	into.add ( "tiff_reads_inks_and_spread_colors", tiff_reads_inks_and_spread_colors );
	into.add ( "tiff_reads_jpeg_strips", tiff_reads_jpeg_strips );
	into.add ( "tiff_survives_damage", tiff_survives_damage );

}