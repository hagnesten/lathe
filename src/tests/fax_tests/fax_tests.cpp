#include "tests/fax_tests/fax_tests.h"
#include "tests/tiff_tests/tiff_tests.h"
#include "image/tiff/tiff.h"
#include "stock/essentials/basics/basics.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/numbers/random/random.h"
#include "stock/strings/writer/writer.h"

void tests::fax_writer::put ( uint32_t code, int32_t length ) {

	for ( int32_t i = length - 1; i >= 0; i--, bits++ ) {

		if ( bits % 8 == 0 )
			out.push ( 0 );

		if ( code >> i & 1 )
			out.back ( ) |= static_cast < uint8_t > ( turned ? 1 << bits % 8 : 0x80 >> bits % 8 );

	}

}

void tests::fax_writer::run ( bool black, int32_t length ) {

	const image::fax_code* codes = black ? image::fax_black : image::fax_white;

	while ( length >= 2560 ) {

		put ( image::fax_long [ FAX_LONG - 1 ].bits, image::fax_long [ FAX_LONG - 1 ].length );
		length -= 2560;

	}

	if ( length >= 1792 )
		put ( image::fax_long [ ( length - 1792 ) / 64 ].bits, image::fax_long [ ( length - 1792 ) / 64 ].length );
	else if ( length >= 64 )
		put ( codes [ 63 + length / 64 ].bits, codes [ 63 + length / 64 ].length );

	put ( codes [ length % 64 ].bits, codes [ length % 64 ].length );

}

void tests::fax_writer::end_line ( ) {

	put ( 1, 12 );

}

void tests::fax_writer::alone ( const stock::list < int32_t >& line, int32_t across ) {

	int32_t at = 0;

	for ( int32_t i = 0; at < across; i++ ) {

		int32_t until = i < line.count ( ) ? line [ i ] : across;

		run ( ( i & 1 ) != 0, until - at );
		at = until;

	}

}

void tests::fax_writer::from_above ( const stock::list < int32_t >& line, const stock::list < int32_t >& above, int32_t across ) {

	const uint32_t near [ 7 ] = { 2, 2, 2, 1, 3, 3, 3 };
	const int32_t lengths [ 7 ] = { 7, 6, 3, 1, 3, 6, 7 };
	int32_t at = -1;
	int32_t next = 0;

	while ( at < across ) {

		int32_t first = next & 1;

		while ( first < above.count ( ) && above [ first ] <= at )
			first += 2;

		int32_t b1 = first < above.count ( ) ? above [ first ] : across;
		int32_t b2 = first + 1 < above.count ( ) ? above [ first + 1 ] : across;
		int32_t a1 = next < line.count ( ) ? line [ next ] : across;
		int32_t a2 = next + 1 < line.count ( ) ? line [ next + 1 ] : across;

		if ( b2 < a1 ) {

			put ( 1, 4 );
			at = b2;

		} else if ( a1 - b1 >= -3 && a1 - b1 <= 3 ) {

			put ( near [ a1 - b1 + 3 ], lengths [ a1 - b1 + 3 ] );
			at = a1;
			next++;

		} else {

			put ( 1, 3 );
			run ( ( next & 1 ) != 0, a1 - stock::max ( at, 0 ) );
			run ( ( next & 1 ) == 0, a2 - a1 );
			at = a2;
			next += 2;

		}

	}

}

void tests::fax_page ( uint64_t seed, int32_t across, int32_t rows, stock::list < uint8_t >& out ) {

	stock::random_state luck = stock::random_seeded ( seed );
	int32_t step = ( across + 7 ) / 8;

	out.fill ( step * rows, 0 );

	for ( int32_t shapes = stock::random_range ( luck, 0, 12 ); shapes > 0; shapes-- ) {

		int32_t left = stock::random_range ( luck, 0, across - 1 );
		int32_t wide = stock::random_range ( luck, 1, across );
		int32_t top = stock::random_range ( luck, 0, rows - 1 );
		int32_t high = stock::random_range ( luck, 1, rows );
		int32_t lean = stock::random_range ( luck, -5, 5 );

		for ( int32_t y = top; y < stock::min ( top + high, rows ); y++ )
			for ( int32_t x = stock::max ( left + ( y - top ) * lean, 0 ); x < stock::min ( left + wide + ( y - top ) * lean, across ); x++ )
				out [ y * step + x / 8 ] ^= static_cast < uint8_t > ( 0x80 >> x % 8 );

	}

	for ( int32_t dots = stock::random_range ( luck, 0, 40 ); dots > 0; dots-- ) {

		int32_t x = stock::random_range ( luck, 0, across - 1 );

		out [ stock::random_range ( luck, 0, rows - 1 ) * step + x / 8 ] ^= static_cast < uint8_t > ( 0x80 >> x % 8 );

	}

}

void tests::fax_changes ( const uint8_t* row, int32_t across, stock::list < int32_t >& out ) {

	int32_t before = 0;

	out.clear ( );

	for ( int32_t x = 0; x < across; x++ ) {

		int32_t now = row [ x / 8 ] >> ( 7 - x % 8 ) & 1;

		if ( now != before )
			out.push ( x );

		before = now;

	}

}

void tests::fax_write ( const stock::list < uint8_t >& page, int32_t across, int32_t rows, image::fax_form form, bool turned, stock::list < uint8_t >& out ) {

	fax_writer to;
	stock::list < int32_t > above;
	stock::list < int32_t > line;

	to.turned = turned;

	for ( int32_t y = 0; y < rows; y++ ) {

		bool alone = form != image::fax_form::SHEET && ( form != image::fax_form::LINES_MIXED || y % 4 == 0 );

		fax_changes ( page.data ( ) + y * ( ( across + 7 ) / 8 ), across, line );

		if ( form == image::fax_form::LINES || form == image::fax_form::LINES_MIXED )
			to.end_line ( );

		if ( form == image::fax_form::LINES_MIXED )
			to.put ( alone ? 1 : 0, 1 );

		if ( alone )
			to.alone ( line, across );
		else
			to.from_above ( line, above, across );

		if ( form == image::fax_form::ROWS )
			to.put ( 0, static_cast < int32_t > ( ( 8 - to.bits % 8 ) % 8 ) );

		above = line;

	}

	if ( form == image::fax_form::SHEET ) {

		to.end_line ( );
		to.end_line ( );

	}

	out = to.out;

}

void tests::fax_reads_what_was_written ( check& report ) {

	const char* names [ FAX_TESTS_FORMS ] = { "rows", "lines", "lines from the one above", "a sheet" };
	const int32_t sides [ 6 ] = { 1, 7, 64, 200, 1728, 5300 };

	for ( int32_t form = 0; form < FAX_TESTS_FORMS; form++ ) {

		bool same = true;

		for ( int32_t i = 0; i < FAX_TESTS_PAGES; i++ ) {

			stock::list < uint8_t > page;
			stock::list < uint8_t > packed;
			stock::list < uint8_t > read;
			int32_t across = sides [ i % 6 ];

			fax_page ( static_cast < uint64_t > ( i ), across, 30, page );
			fax_write ( page, across, 30, static_cast < image::fax_form > ( form ), i % 2 == 1, packed );
			same = same && image::fax_unpack ( packed.data ( ), packed.count ( ), across, 30, static_cast < image::fax_form > ( form ), i % 2 == 1, read ) && read.count ( ) == page.count ( ) && stock::bytes_equal ( read.data ( ), page.data ( ), page.count ( ) );

		}

		report.expect ( same, stock::writer ( ).add ( names [ form ] ).add ( " are read as they were written" ).get ( ) );

	}

}

void tests::fax_opens_in_a_tiff ( check& report ) {

	const int32_t packings [ FAX_TESTS_FORMS ] = { TIFF_FAX_ROWS, TIFF_FAX_LINES, TIFF_FAX_LINES, TIFF_FAX_SHEET };

	for ( int32_t form = 0; form < FAX_TESTS_FORMS; form++ ) {

		tiff_maker made;
		image::picture read;
		stock::list < uint8_t > page;
		stock::list < uint8_t > packed;
		stock::list < uint8_t > file;
		bool same = true;

		fax_page ( 77, 100, 20, page );
		fax_write ( page, 100, 20, static_cast < image::fax_form > ( form ), form == 2, packed );
		made.basics ( 100, 20, 1, 1, TIFF_WHITE_ZERO, packings [ form ] );
		made.tag ( 266, 3, form == 2 ? 2 : 1 );
		made.tag ( 292, 4, form == 2 ? 1 : 0 );
		made.chunks.push ( packed );
		made.finish ( file );

		if ( !report.expect ( image::tiff_read ( file.data ( ), file.count ( ), read ) == image::status::OK && read.width == 100 && read.height == 20, "a faxed picture opens" ) )
			continue;

		for ( int32_t i = 0; i < 2000; i++ ) {

			bool black = ( page [ i / 100 * 13 + i % 100 / 8 ] >> ( 7 - i % 100 % 8 ) & 1 ) != 0;

			same = same && read.row ( i / 100 ) [ i % 100 ] == ( black ? 0 : 255 );

		}

		report.expect ( same, "with black ink on white paper" );

	}

}

void tests::fax_survives_damage ( check& report ) {

	stock::random_state luck = stock::random_seeded ( 320 );
	int32_t refused = 0;
	bool whole = true;

	for ( int32_t turn = 0; turn < FAX_TESTS_DAMAGE; turn++ ) {

		stock::list < uint8_t > page;
		stock::list < uint8_t > packed;
		stock::list < uint8_t > read;
		image::fax_form form = static_cast < image::fax_form > ( turn % FAX_TESTS_FORMS );

		fax_page ( static_cast < uint64_t > ( turn ), 90, 12, page );
		fax_write ( page, 90, 12, form, false, packed );

		for ( int32_t i = stock::random_range ( luck, 1, 4 ); i > 0; i-- )
			packed [ stock::random_range ( luck, 0, packed.count ( ) - 1 ) ] ^= static_cast < uint8_t > ( 1 << stock::random_range ( luck, 0, 7 ) );

		if ( turn % 3 == 0 )
			packed.resize ( stock::random_range ( luck, 0, packed.count ( ) ) );

		bool fine = image::fax_unpack ( packed.data ( ), packed.count ( ), 90, 12, form, false, read );

		refused += fine ? 0 : 1;
		whole = whole && ( !fine || read.count ( ) == page.count ( ) );

	}

	report.expect ( whole && refused > 0, "damaged pages are refused or read whole" );

}

void tests::fax_tests ( suite& into ) {

	into.add ( "fax_reads_what_was_written", fax_reads_what_was_written );
	into.add ( "fax_opens_in_a_tiff", fax_opens_in_a_tiff );
	into.add ( "fax_survives_damage", fax_survives_damage );

}