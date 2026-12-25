#include "tests/quick_codes_tests/quick_codes_tests.h"
#include "tests/image_files_tests/image_files_tests.h"
#include "tests/older_pictures_tests/older_pictures_tests.h"
#include "image/output/output.h"
#include "image/pict/pict.h"
#include "image/quick_codes/quick_codes.h"
#include "stock/numbers/random/random.h"

void tests::quick_bytes ( const char* digits, stock::list < uint8_t >& out ) {

	int32_t held = -1;

	out.clear ( );

	for ( const char* at = digits; *at; at++ ) {

		int32_t digit = *at >= '0' && *at <= '9' ? *at - '0' : *at >= 'A' && *at <= 'F' ? *at - 'A' + 10 : -1;

		if ( digit < 0 )
			continue;

		if ( held >= 0 )
			out.push ( static_cast < uint8_t > ( held * 16 + digit ) );

		held = held >= 0 ? -1 : digit;

	}

}

image::status tests::quick_try ( const char* name, int32_t width, int32_t height, int32_t depth, const char* digits, const stock::list < uint32_t >& colors, image::picture& out ) {

	stock::list < uint8_t > head;
	stock::list < uint8_t > data;

	quick_put_head ( head, name, width, height, depth, colors );
	quick_bytes ( digits, data );

	return image::quick_read ( head.data ( ), head.count ( ), data.data ( ), data.count ( ), out );

}

bool tests::quick_shows ( const image::picture& made, const char* rows, const uint32_t* colors ) {

	int32_t i = 0;

	for ( ; rows [ i ]; i++ ) {

		if ( i >= made.width * made.height )
			return false;

		const uint8_t* pixel = made.row ( i / made.width ) + i % made.width * 3;
		uint32_t color = colors [ rows [ i ] - 'a' ];

		if ( pixel [ 0 ] != ( color >> 16 ) || pixel [ 1 ] != ( color >> 8 & 255 ) || pixel [ 2 ] != ( color & 255 ) )
			return false;

	}

	return i == made.width * made.height;

}

void tests::quick_codes_read_plain_and_runs ( check& report ) {

	const uint32_t shown [ 4 ] = { 0xFFFFFF, 0xFF0000, 0x00FF00, 0x0000FF };
	stock::list < uint32_t > none;
	stock::list < uint32_t > own;
	image::picture made;

	for ( uint32_t one : shown )
		own.push ( one );

	report.expect ( quick_try ( "raw ", 3, 2, 24, "FF0000 00FF00 0000FF 000000 FFFFFF FFFFFF FF0000 000000", none, made ) == image::status::OK && quick_shows ( made, "bcdaab", shown ), "plain pixels, in rows of a multiple of four bytes" );
	report.expect ( quick_try ( "raw ", 3, 2, 24, "FF0000 00FF00 0000FF FFFFFF FFFFFF FF0000", none, made ) == image::status::OK && quick_shows ( made, "bcdaab", shown ), "and without room between rows" );
	report.expect ( quick_try ( "raw ", 3, 1, 16, "7C00 03E0 801F 0000", none, made ) == image::status::OK && quick_shows ( made, "bcd", shown ), "sixteen bits" );
	report.expect ( quick_try ( "raw ", 2, 1, 32, "00FF0000 FF0000FF", none, made ) == image::status::OK && quick_shows ( made, "bd", shown ), "thirty-two bits" );
	report.expect ( quick_try ( "raw ", 4, 1, 2, "1B", own, made ) == image::status::OK && quick_shows ( made, "abcd", shown ), "two bits, by the colors of the file" );
	report.expect ( quick_try ( "rle ", 3, 2, 24, "00000000 0000 01 FB FF0000 FF 01 03 FF0000 00FF00 0000FF FF", none, made ) == image::status::OK && quick_shows ( made, "bbbbcd", shown ), "a row that runs over its end loses only that" );
	report.expect ( quick_try ( "rle ", 6, 3, 24, "00000000 0000 01 FE FF0000 02 00FF00 0000FF FF 02 FD 00FF00 00 02 01 FF0000 FF 00", none, made ) == image::status::OK && quick_shows ( made, "bbcdaa" "acccab" "aaaaaa", shown ), "runs, copies and gaps" );
	report.expect ( quick_try ( "rle ", 3, 3, 16, "00000000 0008 0001 0000 0001 0000 01 FD 7C00 FF", none, made ) == image::status::OK && quick_shows ( made, "aaabbbaaa", shown ), "only the rows that are named" );
	report.expect ( quick_try ( "rle ", 2, 1, 32, "00000000 0000 01 01 FFFF0000 01 000000FF FF", none, made ) == image::status::OK && quick_shows ( made, "bd", shown ), "runs of thirty-two bits" );
	report.expect ( quick_try ( "rle ", 10, 1, 8, "00000000 0000 01 FE 00010203 01 01020000 FF", own, made ) == image::status::OK && quick_shows ( made, "abcdabcdbc", shown ), "eight bits, four pixels at a time" );
	report.expect ( quick_try ( "rle ", 16, 1, 4, "00000000 0000 02 01 01230321 FF", own, made ) == image::status::OK && quick_shows ( made, "aaaaaaaaabcdadcb", shown ), "four bits, eight at a time" );
	report.expect ( quick_try ( "rle ", 16, 1, 2, "00000000 0000 01 FF", own, made ) == image::status::OK, "an empty row" );
	report.expect ( quick_try ( "8BPS", 3, 2, 24, "0002 0004 0002 0004 0002 0004 FEFF", none, made ) == image::status::TRUNCATED, "planes that end too soon" );
	report.expect ( quick_try ( "8BPS", 3, 2, 24, "0004 0002 0004 0002 0004 0002  02 FF0000 FE FF  02 00FF00 FE 00  02 0000FF FE 00", none, made ) == image::status::OK && quick_shows ( made, "bcdbbb", shown ), "one plane of packed rows for each color" );

}

void tests::quick_codes_read_blocks ( check& report ) {

	const uint32_t shown [ 8 ] = { 0xFFFFFF, 0xFF0000, 0x00FF00, 0x0000FF, 0x000000, 0xAD0000, 0x520000, 0xFFFF00 };
	stock::list < uint32_t > none;
	stock::list < uint32_t > own;
	image::picture made;

	for ( uint32_t one : shown )
		own.push ( one );

	report.expect ( quick_try ( "rpza", 8, 8, 16, "E1000000 A0 7C00 80 C0 7C00 0000 1B1B1B1B A0 001F", none, made ) == image::status::OK && image_files_pixel ( made, 3, 3, 255, 0, 0, 255 ) && image_files_pixel ( made, 4, 0, 255, 255, 255, 255 ) && image_files_pixel ( made, 0, 4, 0, 0, 0, 255 ) && image_files_pixel ( made, 1, 4, 82, 0, 0, 255 ) && image_files_pixel ( made, 2, 4, 165, 0, 0, 255 ) && image_files_pixel ( made, 3, 4, 255, 0, 0, 255 ) && image_files_pixel ( made, 7, 7, 0, 0, 255, 255 ), "blocks of one color, of four between two, and blocks left out" );
	report.expect ( quick_try ( "rpza", 4, 4, 16, "E1000000 7C00 03E0 001F 7FFF 7C00 7C00 7C00 7C00 03E0 03E0 03E0 03E0 001F 001F 001F 001F", none, made ) == image::status::OK && quick_shows ( made, "bcdabbbbccccdddd", shown ), "a block of sixteen colors" );
	report.expect ( quick_try ( "rpza", 4, 4, 16, "E1000000 7C00 801F E4E4E4E4", none, made ) == image::status::OK && image_files_pixel ( made, 0, 0, 255, 0, 0, 255 ) && image_files_pixel ( made, 3, 0, 0, 0, 255, 255 ), "and one alone of four" );
	report.expect ( quick_try ( "smc ", 8, 8, 8, "00000000 60 01 80 02 03 A5A5 90 00 5A5A 20", own, made ) == image::status::OK && quick_shows ( made, "bbbbdcdc" "bbbbcdcd" "bbbbdcdc" "bbbbcdcd" "cdcdcdcd" "dcdcdcdc" "cdcdcdcd" "dcdcdcdc", shown ), "colors in pairs, kept and used again, and a block repeated" );
	report.expect ( quick_try ( "smc ", 8, 4, 8, "00000000 A0 00 01 02 03 1B1B1B1B E0 00010203 04050607 07060504 03020100", own, made ) == image::status::OK && quick_shows ( made, "abcdabcdabcdefghabcdhgfeabcddcba", shown ), "four colors, and sixteen" );
	report.expect ( quick_try ( "smc ", 4, 4, 8, "00000000 C0 0001020304050607 053F 977A 0530", own, made ) == image::status::OK && image_files_pixel ( made, 0, 0, 255, 255, 255, 255 ) && image_files_pixel ( made, 1, 0, 255, 0, 0, 255 ) && image_files_pixel ( made, 2, 0, 0, 255, 0, 255 ) && image_files_pixel ( made, 3, 0, 0, 0, 255, 255 ) && image_files_pixel ( made, 0, 1, 0, 0, 0, 255 ), "and eight, whose last row is spread over the rest" );
	report.expect ( quick_try ( "smc ", 8, 4, 8, "00000000 20", own, made ) == image::status::BAD_DATA, "nothing to repeat is refused" );
	report.expect ( quick_try ( "cvid", 8, 4, 24, "00000000 0008 0004 0001  1000 0032 0000 0000 0004 0008  2000 000A 4080C0FF 0000  2200 000A 4080C0C0 0010  3000 000D 80000000 00000000 00", none, made ) == image::status::OK, "two books of colors" );
	report.expect ( image_files_pixel ( made, 0, 0, 0x40, 0x40, 0x40, 255 ) && image_files_pixel ( made, 1, 0, 0x80, 0x80, 0x80, 255 ) && image_files_pixel ( made, 1, 1, 255, 255, 255, 255 ) && image_files_pixel ( made, 2, 0, 0x40, 0x40, 0x40, 255 ) && image_files_pixel ( made, 4, 0, 0x60, 0x30, 0x40, 255 ) && image_files_pixel ( made, 5, 1, 0x60, 0x30, 0x40, 255 ) && image_files_pixel ( made, 7, 3, 0xE0, 0xB0, 0xC0, 255 ), "one for squares of two pixels and one for squares of four" );

}

void tests::quick_codes_have_the_usual_colors ( check& report ) {

	stock::list < uint32_t > none;
	image::picture made;

	report.expect ( quick_try ( "raw ", 8, 1, 8, "00 01 23 D7 E1 EB F5 FF", none, made ) == image::status::OK && image_files_pixel ( made, 0, 0, 255, 255, 255, 255 ) && image_files_pixel ( made, 1, 0, 255, 255, 204, 255 ) && image_files_pixel ( made, 2, 0, 255, 0, 0, 255 ) && image_files_pixel ( made, 3, 0, 238, 0, 0, 255 ) && image_files_pixel ( made, 4, 0, 0, 238, 0, 255 ) && image_files_pixel ( made, 5, 0, 0, 0, 238, 255 ) && image_files_pixel ( made, 6, 0, 238, 238, 238, 255 ) && image_files_pixel ( made, 7, 0, 0, 0, 0, 255 ), "256 colors: a cube, four ramps and black" );
	report.expect ( quick_try ( "raw ", 4, 1, 4, "03 6F", none, made ) == image::status::OK && image_files_pixel ( made, 1, 0, 0xDD, 0x08, 0x06, 255 ) && image_files_pixel ( made, 2, 0, 0, 0, 0xD4, 255 ) && image_files_pixel ( made, 3, 0, 0, 0, 0, 255 ), "sixteen" );
	report.expect ( quick_try ( "raw ", 2, 1, 40, "00 FF", none, made ) == image::status::OK && image_files_pixel ( made, 0, 0, 255, 255, 255, 255 ) && image_files_pixel ( made, 1, 0, 0, 0, 0, 255 ), "and grays, from white to black" );

}

void tests::quick_codes_show_inside_a_drawing ( check& report ) {

	stock::list < uint8_t > file;
	stock::list < uint8_t > head;
	stock::list < uint8_t > data;
	image::picture made;
	const char* excuse = "QuickTime\xAA and a";

	quick_put_head ( head, "rle ", 6, 3, 24, stock::list < uint32_t > ( ) );
	quick_bytes ( "00000000 0000 01 FA FF0000 FF 01 FA 00FF00 FF 01 FA 0000FF FF", data );
	pict_put_head ( file, 6, 3 );
	pict_put_coded ( file, 6, 3, 0x10000, head, data );
	image::put_be16 ( file, 0x28 );
	image::put_be16 ( file, 13 );
	image::put_be16 ( file, 20 );
	image::put8 ( file, 16 );
	image::put_bytes ( file, excuse, 16 );
	image::put8 ( file, 0 );
	image::put_be16 ( file, 0xFF );

	bool same = image::pict_read ( file.data ( ), file.count ( ), made ) == image::status::OK && made.width == 6 && made.height == 3;

	for ( int32_t i = 0; same && i < 18; i++ )
		same = image_files_pixel ( made, i % 6, i / 6, i / 6 == 0 ? 255 : 0, i / 6 == 1 ? 255 : 0, i / 6 == 2 ? 255 : 0, 255 );

	report.expect ( same, "a picture packed as an animation, without the words for programs that cannot read it" );
	report.expect ( image_files_survive_damage ( file, image::pict_read, 86 ), "and it can be damaged" );

}

void tests::quick_codes_survive_damage ( check& report ) {

	const char* const names [ QUICK_TESTS_KINDS ] = { "raw ", "rle ", "rle ", "rle ", "8BPS", "rpza", "smc ", "cvid", "cvid" };
	const int32_t depths [ QUICK_TESTS_KINDS ] = { 16, 24, 8, 2, 24, 16, 8, 24, 24 };
	const char* const files [ QUICK_TESTS_KINDS ] = {
		"7C00 03E0 801F 0000 7C00 03E0 801F 0000 7C00 03E0 801F 0000 7C00 03E0 801F 0000 7C00 03E0 801F 0000 7C00 03E0 801F 0000", "00000000 0000 01 FE FF0000 02 00FF00 0000FF FF 02 FD 00FF00 00 02 01 FF0000 FF 00",
		"00000000 0008 0000 0000 0003 0000 01 FE 00010203 01 01020000 FF 01 02 00010203 01020304 FF 02 FF", "00000000 0000 01 01 01020304 FF 01 FE 01020304 FF",
		"0004 0002 0004 0002 0004 0002 0004 0002 0004 0002 0004 0002 0004 0002 0004 0002 0004 0002  02 FF0000 FE FF  02 00FF00 FE 00  02 0000FF FE 00 02 FF0000 FE FF  02 00FF00 FE 00  02 0000FF FE 00 02 FF0000 FE FF  02 00FF00 FE 00  02 0000FF FE 00",
		"E1000000 A0 7C00 80 C0 7C00 0000 1B1B1B1B 7C00 801F E4E4E4E4", "00000000 60 01 80 02 03 A5A5 90 00 5A5A 20 A0 00 01 02 03 1B1B1B1B C0 0001020304050607 053F 977A 0530 E0 00010203 04050607 07060504 03020100",
		"00000000 0008 0004 0001  1000 0032 0000 0000 0004 0008  2000 000A 4080C0FF 0000  2200 000A 4080C0C0 0010  3000 000D 80000000 00000000 00", "00000000 0008 0004 0001  1100 0030 0000 0000 0004 0008  2100 000E 80000000 4080C0FF 0000  2600 0008 4080C0C0  3100 0009 E0000000 00"
	};
	stock::random_state dice = stock::random_seeded ( 0x9C0DE5ull );
	stock::list < uint32_t > none;
	int32_t opened = 0;

	for ( int32_t round = 0; round < QUICK_TESTS_ROUNDS; round++ ) {

		int32_t kind = round % QUICK_TESTS_KINDS;
		stock::list < uint8_t > head;
		stock::list < uint8_t > given;
		image::picture made;

		quick_put_head ( head, names [ kind ], 6, 6, depths [ kind ], none );
		quick_bytes ( files [ kind ], given );

		for ( uint32_t k = 0, count = stock::random_below ( dice, 4 ); k < count; k++ )
			given [ static_cast < int32_t > ( stock::random_below ( dice, static_cast < uint32_t > ( given.count ( ) ) ) ) ] = static_cast < uint8_t > ( stock::random_next ( dice ) );

		if ( round % 11 == 0 )
			head [ 32 + static_cast < int32_t > ( stock::random_below ( dice, 54 ) ) ] = static_cast < uint8_t > ( stock::random_next ( dice ) );

		if ( round % 5 == 0 )
			given.cut ( static_cast < int32_t > ( stock::random_below ( dice, static_cast < uint32_t > ( given.count ( ) ) ) ) );

		stock::list < uint8_t > data;

		data.reserve ( given.count ( ) );
		data.add ( given.data ( ), given.count ( ) );
		opened += image::quick_read ( head.data ( ), head.count ( ), data.data ( ), data.count ( ), made ) == image::status::OK ? 1 : 0;

	}

	report.expect ( opened > 0 && opened < QUICK_TESTS_ROUNDS, "damaged pictures of every kind are read as far as they make sense or refused" );

}

void tests::quick_codes_tests ( suite& into ) {

	into.add ( "quick_codes_read_plain_and_runs", quick_codes_read_plain_and_runs );
	into.add ( "quick_codes_read_blocks", quick_codes_read_blocks );
	into.add ( "quick_codes_have_the_usual_colors", quick_codes_have_the_usual_colors );
	into.add ( "quick_codes_show_inside_a_drawing", quick_codes_show_inside_a_drawing );
	into.add ( "quick_codes_survive_damage", quick_codes_survive_damage );

}