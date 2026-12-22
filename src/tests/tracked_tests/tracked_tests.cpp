#include "tests/tracked_tests/tracked_tests.h"
#include "tests/song_tests/song_tests.h"
#include "os/files/files/files.h"
#include "os/files/folders/folders.h"
#include "play/music/music.h"
#include "sound/sources/stream/stream.h"
#include "sound/sources/tracked_feed/tracked_feed.h"
#include "sound/tracked/it_file/it_file.h"
#include "stock/math/exponential/exponential.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/trigonometry/trigonometry.h"
#include "stock/strings/paths/paths.h"

void tests::tracked_bits::put ( int32_t value, int32_t count ) {

	for ( int32_t i = 0; i < count; i++, at++ ) {

		if ( ( at & 7 ) == 0 )
			bytes.push ( 0 );

		bytes [ at >> 3 ] = static_cast < uint8_t > ( bytes [ at >> 3 ] | ( value >> i & 1 ) << ( at & 7 ) );

	}

}

double tests::tracked_sound::hertz ( int32_t from, int32_t count ) const {

	double first = -1.0;
	double last = 0.0;
	int32_t turns = 0;

	for ( int32_t i = from + 1; i < from + count; i++ ) {

		double before = static_cast < double > ( left [ i - 1 ] );
		double after = static_cast < double > ( left [ i ] );

		if ( before > 0.0 || after <= 0.0 )
			continue;

		last = i - after / ( after - before );
		turns += first >= 0.0 ? 1 : 0;
		first = first < 0.0 ? last : first;

	}

	return turns > 0 ? turns * 48000.0 / ( last - first ) : 0.0;

}

void tests::tracked_put ( stock::list < uint8_t >& out, int32_t at, int64_t value, int32_t count ) {

	for ( int32_t i = 0; i < count; i++ )
		out [ at + i ] = static_cast < uint8_t > ( value >> ( i * 8 ) );

}

void tests::tracked_word ( stock::list < uint8_t >& out, int32_t at, const char* words ) {

	for ( int32_t i = 0; words [ i ]; i++ )
		out [ at + i ] = static_cast < uint8_t > ( words [ i ] );

}

int32_t tests::tracked_wave_value ( int32_t which, int32_t i ) {

	return which == 0 ? stock::round_to_int32 ( 120.0 * stock::sin ( 2.0 * stock::pi * ( i + 0.5 ) / 32.0 ) ) : 64;

}

void tests::tracked_mod ( stock::list < uint8_t >& out, const uint8_t* orders, int32_t order_count, int32_t patterns ) {

	int32_t data = 1084 + patterns * 1024;

	out.clear ( );
	out.resize ( data + 128 );
	tracked_word ( out, 1080, "M.K." );
	out [ 950 ] = static_cast < uint8_t > ( order_count );

	for ( int32_t i = 0; i < order_count; i++ )
		out [ 952 + i ] = orders [ i ];

	for ( int32_t s = 0; s < 2; s++ ) {

		out [ 20 + s * 30 + 23 ] = 32;
		out [ 20 + s * 30 + 25 ] = 64;
		out [ 20 + s * 30 + 29 ] = 32;

		for ( int32_t i = 0; i < 64; i++ )
			out [ data + s * 64 + i ] = static_cast < uint8_t > ( tracked_wave_value ( s, i ) );

	}

}

void tests::tracked_mod_cell ( stock::list < uint8_t >& out, int32_t row, int32_t channel, int32_t period, int32_t sample, int32_t effect, int32_t value ) {

	int32_t at = 1084 + ( row * 4 + channel ) * 4;

	out [ at ] = static_cast < uint8_t > ( period >> 8 );
	out [ at + 1 ] = static_cast < uint8_t > ( period );
	out [ at + 2 ] = static_cast < uint8_t > ( sample << 4 | effect );
	out [ at + 3 ] = static_cast < uint8_t > ( value );

}

void tests::tracked_s3m ( stock::list < uint8_t >& out, const uint8_t* packed, int32_t size, int32_t rate ) {

	out.clear ( );
	out.resize ( 384 + stock::max ( size, 64 ) );
	out [ 28 ] = 26;
	out [ 29 ] = 16;
	tracked_put ( out, 32, 2, 2 );
	tracked_put ( out, 34, 1, 2 );
	tracked_put ( out, 36, 1, 2 );
	tracked_put ( out, 42, 2, 2 );
	tracked_word ( out, 44, "SCRM" );
	out [ 48 ] = 64;
	out [ 49 ] = 6;
	out [ 50 ] = 125;
	out [ 51 ] = 48;

	for ( int32_t i = 0; i < 32; i++ )
		out [ 64 + i ] = static_cast < uint8_t > ( i < 2 ? i : 255 );

	out [ 96 ] = 0;
	out [ 97 ] = 255;
	tracked_put ( out, 98, 10, 2 );
	tracked_put ( out, 100, 20, 2 );
	out [ 160 ] = 1;
	tracked_put ( out, 160 + 14, 15, 2 );
	tracked_put ( out, 160 + 16, 64, 4 );
	tracked_put ( out, 160 + 24, 64, 4 );
	out [ 160 + 28 ] = 64;
	out [ 160 + 31 ] = 1;
	tracked_put ( out, 160 + 32, rate, 4 );

	for ( int32_t i = 0; i < 64; i++ )
		out [ 240 + i ] = static_cast < uint8_t > ( tracked_wave_value ( 0, i ) + 128 );

	tracked_put ( out, 320, size + 2, 2 );

	for ( int32_t i = 0; i < size; i++ )
		out [ 322 + i ] = packed [ i ];

}

void tests::tracked_xm ( stock::list < uint8_t >& out, const uint8_t* packed, int32_t size, int32_t rows, bool even ) {

	int32_t pattern = 336;
	int32_t player = pattern + 9 + size;
	int32_t heads = player + 263;
	int32_t data = heads + 40;
	int32_t before = 0;

	out.clear ( );
	out.resize ( data + 64 );
	tracked_word ( out, 0, "Extended Module: " );
	tracked_put ( out, 58, 0x104, 2 );
	tracked_put ( out, 60, 276, 4 );
	tracked_put ( out, 64, 1, 2 );
	tracked_put ( out, 68, 2, 2 );
	tracked_put ( out, 70, 1, 2 );
	tracked_put ( out, 72, 1, 2 );
	tracked_put ( out, 74, even ? 1 : 0, 2 );
	tracked_put ( out, 76, 6, 2 );
	tracked_put ( out, 78, 125, 2 );
	tracked_put ( out, pattern, 9, 4 );
	tracked_put ( out, pattern + 5, rows, 2 );
	tracked_put ( out, pattern + 7, size, 2 );

	for ( int32_t i = 0; i < size; i++ )
		out [ pattern + 9 + i ] = packed [ i ];

	tracked_put ( out, player, 263, 4 );
	tracked_put ( out, player + 27, 1, 2 );
	tracked_put ( out, player + 29, 40, 4 );
	tracked_put ( out, player + 129 + 2, 64, 2 );
	tracked_put ( out, player + 129 + 4, 16, 2 );
	tracked_put ( out, player + 129 + 6, 0, 2 );
	out [ player + 225 ] = 2;
	tracked_put ( out, heads, 64, 4 );
	tracked_put ( out, heads + 8, 64, 4 );
	out [ heads + 12 ] = 64;
	out [ heads + 14 ] = 1;
	out [ heads + 15 ] = 128;

	for ( int32_t i = 0; i < 64; i++ ) {

		int32_t value = tracked_wave_value ( 0, i );

		out [ data + i ] = static_cast < uint8_t > ( value - before );
		before = value;

	}

}

void tests::tracked_it ( stock::list < uint8_t >& out, const uint8_t* packed, int32_t size, int32_t rows ) {

	int32_t player = 224;
	int32_t sample = player + 554;
	int32_t data = sample + 80;
	int32_t pattern = data + 64;

	out.clear ( );
	out.resize ( pattern + 8 + size );
	tracked_word ( out, 0, "IMPM" );
	tracked_put ( out, 32, 2, 2 );
	tracked_put ( out, 34, 1, 2 );
	tracked_put ( out, 36, 1, 2 );
	tracked_put ( out, 38, 1, 2 );
	tracked_put ( out, 42, 0x214, 2 );
	tracked_put ( out, 44, 1 | 4 | 8, 2 );
	out [ 48 ] = 128;
	out [ 49 ] = 48;
	out [ 50 ] = 6;
	out [ 51 ] = 125;

	for ( int32_t i = 0; i < 64; i++ ) {

		out [ 64 + i ] = 32;
		out [ 128 + i ] = 64;

	}

	out [ 193 ] = 255;
	tracked_put ( out, 194, player, 4 );
	tracked_put ( out, 198, sample, 4 );
	tracked_put ( out, 202, pattern, 4 );
	tracked_word ( out, player, "IMPI" );
	out [ player + 24 ] = 128;
	out [ player + 25 ] = 128;

	for ( int32_t i = 0; i < 120; i++ ) {

		out [ player + 64 + i * 2 ] = static_cast < uint8_t > ( i );
		out [ player + 65 + i * 2 ] = 1;

	}

	tracked_word ( out, sample, "IMPS" );
	out [ sample + 17 ] = 64;
	out [ sample + 18 ] = 1 | 16;
	out [ sample + 19 ] = 64;
	out [ sample + 46 ] = 1;
	tracked_put ( out, sample + 48, 64, 4 );
	tracked_put ( out, sample + 56, 64, 4 );
	tracked_put ( out, sample + 60, 8363, 4 );
	tracked_put ( out, sample + 72, data, 4 );

	for ( int32_t i = 0; i < 64; i++ )
		out [ data + i ] = static_cast < uint8_t > ( tracked_wave_value ( 0, i ) );

	tracked_put ( out, pattern, size, 2 );
	tracked_put ( out, pattern + 2, rows, 2 );

	for ( int32_t i = 0; i < size; i++ )
		out [ pattern + 8 + i ] = packed [ i ];

}

bool tests::tracked_play ( check& report, const stock::list < uint8_t >& bytes, int32_t frames, tracked_sound& out ) {

	sound::tracked_feed feed;
	stock::text why;

	if ( !report.expect ( sound::tracked_feed_open ( feed, bytes, 48000, why ), why.empty ( ) ? "the module opens" : why.get ( ) ) )
		return false;

	out.length = feed.last;
	out.loop_start = feed.loop_start;
	out.left.clear ( );
	out.right.clear ( );
	out.left.resize ( frames );
	out.right.resize ( frames );

	float* planes [ 2 ] = { out.left.data ( ), out.right.data ( ) };

	sound::tracked_feed_read ( feed, planes, frames );

	return true;

}

void tests::tracked_mod_plays_in_time_and_tune ( check& report ) {

	const uint8_t orders [ 1 ] = { 0 };
	const double level = 0.25;
	stock::list < uint8_t > bytes;
	tracked_sound heard;

	tracked_mod ( bytes, orders, 1, 1 );
	tracked_mod_cell ( bytes, 1, 0, 428, 1, 0, 0 );
	tracked_mod_cell ( bytes, 2, 0, 214, 1, 0, 0 );
	tracked_mod_cell ( bytes, 3, 0, 428, 2, 0, 0 );
	tracked_mod_cell ( bytes, 4, 0, 0, 0, 12, 32 );
	tracked_mod_cell ( bytes, 5, 0, 0, 0, 14, 0xc3 );
	tracked_mod_cell ( bytes, 6, 0, 428, 2, 15, 3 );
	tracked_mod_cell ( bytes, 7, 0, 428, 2, 8, 255 );
	tracked_mod_cell ( bytes, 8, 0, 428, 2, 15, 250 );

	if ( !tracked_play ( report, bytes, TRACKED_TEST_ROW * 9, heard ) )
		return;

	const float* left = heard.left.data ( );
	const float* right = heard.right.data ( );
	int32_t row = TRACKED_TEST_ROW;

	report.expect ( song_loudness ( left, 0, row ) == 0.0 && left [ row ] != 0.0f, "a note begins on the first frame of its row" );
	report.close ( heard.hertz ( row, row ), TRACKED_TEST_HERTZ, 0.05, "period 428 plays a 32 long wave at 8363 / 32" );
	report.close ( heard.hertz ( row * 2 + 300, row - 300 ), TRACKED_TEST_HERTZ * 2.0, 0.1, "half the period is an octave up" );
	report.close ( static_cast < double > ( left [ row * 3 + 3000 ] ), level * stock::sqrt ( 0.75 ), 1.0e-4, "the first channel is mostly on the left" );
	report.close ( static_cast < double > ( right [ row * 3 + 3000 ] ), level * stock::sqrt ( 0.25 ), 1.0e-4, "and heard softer on the right" );
	report.close ( static_cast < double > ( left [ row * 4 + 3000 ] ), level * 0.5 * stock::sqrt ( 0.75 ), 1.0e-4, "volume 32 is half of 64" );
	report.expect ( left [ row * 5 + 2879 ] > 0.1f && left [ row * 5 + 3100 ] == 0.0f, "a cut at tick 3 silences it there" );
	report.expect ( left [ row * 6 + 2000 ] > 0.2f && right [ row * 6 + 2879 ] > 0.1f && right [ row * 6 + 2880 + 200 ] > 0.249f, "at 3 ticks a row the next row comes in half the time" );
	report.close ( static_cast < double > ( left [ row * 7 - 100 ] ), 0.0, 1.0e-6, "and a note placed right is not heard left" );
	report.same ( static_cast < int32_t > ( heard.length ), row * 6 + 2880 * 2 + 1440 * 56, "tempo 250 halves each tick" );

}

void tests::tracked_slides_move_by_the_tick ( check& report ) {

	const uint8_t orders [ 1 ] = { 0 };
	stock::list < uint8_t > bytes;
	tracked_sound heard;
	int32_t row = TRACKED_TEST_ROW;
	int32_t tick = TRACKED_TEST_TICK;

	tracked_mod ( bytes, orders, 1, 1 );
	tracked_mod_cell ( bytes, 0, 0, 428, 1, 1, 4 );
	tracked_mod_cell ( bytes, 1, 0, 428, 1, 0, 0x4c );
	tracked_mod_cell ( bytes, 2, 0, 214, 0, 3, 32 );
	tracked_mod_cell ( bytes, 3, 0, 0, 0, 3, 0 );
	tracked_mod_cell ( bytes, 4, 0, 428, 2, 10, 4 );
	tracked_mod_cell ( bytes, 5, 0, 0, 0, 14, 0xa8 );
	tracked_mod_cell ( bytes, 6, 0, 428, 1, 4, 0x4f );
	tracked_mod_cell ( bytes, 7, 0, 428, 1, 14, 0x51 );

	if ( !tracked_play ( report, bytes, row * 8, heard ) )
		return;

	const float* left = heard.left.data ( );

	for ( int32_t i = 0; i < 6; i++ )
		report.close ( heard.hertz ( tick * i, tick ), TRACKED_TEST_HERTZ * 428.0 / ( 428.0 - 4.0 * i ), 1.0, "a slide takes 4 off the period on every tick but the first" );

	const double steps [ 3 ] = { 0.0, 4.0, 12.0 };

	for ( int32_t i = 1; i < 6; i++ )
		report.close ( heard.hertz ( row + tick * i, tick ), TRACKED_TEST_HERTZ * stock::exp2 ( steps [ i % 3 ] / 12.0 ), 1.0, "three pitches follow each other tick by tick" );

	report.close ( heard.hertz ( row * 2 + tick * 5, tick ), TRACKED_TEST_HERTZ * 428.0 / 268.0, 1.0, "a glide nears its note by 32 a tick" );
	report.close ( heard.hertz ( row * 3 + tick * 2, tick * 4 ), TRACKED_TEST_HERTZ * 2.0, 0.2, "and stops on it" );
	report.close ( static_cast < double > ( left [ row * 5 - 10 ] ) / ( 0.25 * stock::sqrt ( 0.75 ) ), 44.0 / 64.0, 1.0e-3, "a fade takes 4 on five ticks" );
	report.close ( static_cast < double > ( left [ row * 5 + 500 ] ) / ( 0.25 * stock::sqrt ( 0.75 ) ), 52.0 / 64.0, 1.0e-3, "a fine one adds 8 at once" );

	double low = 1000.0;
	double high = 0.0;

	for ( int32_t i = 0; i < 6; i++ ) {

		double one = heard.hertz ( row * 6 + tick * i, tick );

		low = stock::min ( low, one );
		high = stock::max ( high, one );

	}

	report.expect ( high > TRACKED_TEST_HERTZ * 1.06 && high < TRACKED_TEST_HERTZ * 1.09, "vibrato 15 bends by up to 30 of 428" );
	report.expect ( low > TRACKED_TEST_HERTZ * 0.99, "and starts upward" );
	report.close ( heard.hertz ( row * 7 + 300, row - 300 ), TRACKED_TEST_HERTZ * stock::exp2 ( 1.0 / 96.0 ), 0.05, "a tuning of 1 is an eighth of a key" );

}

void tests::tracked_rows_are_held_repeated_and_jumped ( check& report ) {

	const uint8_t orders [ 3 ] = { 0, 1, 1 };
	stock::list < uint8_t > bytes;
	tracked_sound heard;
	int32_t row = TRACKED_TEST_ROW;

	tracked_mod ( bytes, orders, 1, 1 );
	tracked_mod_cell ( bytes, 0, 0, 428, 2, 14, 0xe2 );
	tracked_mod_cell ( bytes, 1, 0, 0, 0, 14, 0x60 );
	tracked_mod_cell ( bytes, 2, 0, 428, 2, 14, 0xc1 );
	tracked_mod_cell ( bytes, 3, 0, 0, 0, 14, 0x62 );
	tracked_mod_cell ( bytes, 4, 0, 428, 2, 14, 0xd2 );
	tracked_mod_cell ( bytes, 5, 0, 0, 0, 13, 0 );

	if ( !tracked_play ( report, bytes, row * 15, heard ) )
		return;

	const float* left = heard.left.data ( );

	report.same ( static_cast < int32_t > ( heard.length ), row * ( 3 + 3 * 3 + 2 ), "a row held twice more, three rows played three times, then a break" );

	for ( int32_t i = 0; i < 3; i++ ) {

		int32_t at = row * ( 4 + i * 3 );

		report.expect ( left [ at + 500 ] > 0.2f && left [ at + TRACKED_TEST_TICK + 200 ] == 0.0f, "the note between the marks sounds on each round" );

	}

	report.expect ( left [ row * 12 + 1919 ] == 0.0f && left [ row * 12 + 1920 ] > 0.1f, "a late note waits two ticks" );
	tracked_mod ( bytes, orders, 3, 2 );
	tracked_mod_cell ( bytes, 9, 0, 0, 0, 13, 0x12 );
	tracked_mod_cell ( bytes, 64 + 63, 0, 0, 0, 11, 1 );

	if ( !tracked_play ( report, bytes, row, heard ) )
		return;

	report.same ( static_cast < int32_t > ( heard.length ), row * ( 10 + 52 + 12 ), "a break lands on row 12 and a jump on order 1, up to the row that was heard" );
	report.same ( static_cast < int32_t > ( heard.loop_start ), row * 10, "from where it goes round" );

}

void tests::tracked_s3m_plays_packed_patterns ( check& report ) {

	const uint8_t packed [ ] = { 0x20 | 0x80, 0x40, 1, 6, 0x08, 0, 0x20 | 0x40, 0x50, 1, 32, 0, 0x20 | 0x80, 0x40, 1, 6, 0xf8, 0, 0x80, 6, 0, 0, 0x20, 254, 0, 0, 0xa1, 0x40, 1, 3, 0 };
	stock::list < uint8_t > bytes;
	tracked_sound heard;
	int32_t row = TRACKED_TEST_ROW;

	tracked_s3m ( bytes, packed, sizeof ( packed ), 8363 );

	if ( !tracked_play ( report, bytes, row * 6, heard ) )
		return;

	const float* left = heard.left.data ( );

	report.close ( heard.hertz ( TRACKED_TEST_TICK * 5, TRACKED_TEST_TICK ), TRACKED_TEST_HERTZ * 1712.0 / ( 1712.0 - 160.0 ), 1.0, "a slide of 8 takes 32 off a period of 1712 on five ticks" );
	report.close ( heard.hertz ( row + 300, row - 300 ), TRACKED_TEST_HERTZ * 2.0, 0.1, "the next octave is an octave up" );
	report.close ( song_loudness ( left, row + 1000, 4594 ) / song_loudness ( left, 1000, 4594 ), 0.5, 0.02, "at half the volume" );
	report.close ( heard.hertz ( row * 2 + 300, row - 300 ), TRACKED_TEST_HERTZ * 1712.0 / ( 1712.0 - 32.0 ), 0.1, "a fine slide moves once" );
	report.close ( heard.hertz ( row * 3 + 300, row - 300 ), TRACKED_TEST_HERTZ * 1712.0 / ( 1712.0 - 64.0 ), 0.1, "and again when the value is left out" );
	report.expect ( song_loudness ( left, row * 4 + 200, 5000 ) == 0.0, "a note cut ends it" );
	report.same ( static_cast < int32_t > ( heard.length ), row * 6, "and a break ends the pattern" );
	tracked_s3m ( bytes, packed, sizeof ( packed ), 16726 );

	if ( tracked_play ( report, bytes, row * 2, heard ) )
		report.close ( heard.hertz ( row + 300, row - 300 ), TRACKED_TEST_HERTZ * 4.0, 0.2, "a sample recorded at twice the rate plays an octave up" );

}

void tests::tracked_xm_plays_envelopes_and_loops ( check& report ) {

	const uint8_t packed [ ] = { 0x8b, 49, 1, 1, 0x80, 0x9b, 49, 1, 1, 16, 0x80, 0x87, 49, 1, 0x30, 0x80, 0x81, 97, 0x80, 0x83, 61, 1, 0x80, 0x80, 0x80 };
	stock::list < uint8_t > bytes;
	tracked_sound heard;
	int32_t row = TRACKED_TEST_ROW;
	int32_t player = 336 + 9 + static_cast < int32_t > ( sizeof ( packed ) );

	tracked_xm ( bytes, packed, sizeof ( packed ), 6, true );

	if ( !tracked_play ( report, bytes, row * 6, heard ) )
		return;

	report.close ( heard.hertz ( 300, row - 300 ), TRACKED_TEST_HERTZ, 0.05, "key 49 plays its sample as it is" );
	report.close ( heard.hertz ( row + TRACKED_TEST_TICK * 5, TRACKED_TEST_TICK ), TRACKED_TEST_HERTZ * stock::exp2 ( 5.0 / 12.0 ), 1.5, "16 slides a whole key on each of five ticks" );
	report.close ( song_loudness ( heard.left.data ( ), row * 2 + 1000, 4594 ) / song_loudness ( heard.left.data ( ), 1000, 4594 ), 0.5, 0.01, "0x30 in the volume column is half" );
	report.expect ( song_loudness ( heard.left.data ( ), row * 3 + 200, 5000 ) == 0.0, "a key lifted without an envelope is silent" );
	report.close ( heard.hertz ( row * 4 + 300, row - 300 ), TRACKED_TEST_HERTZ * 2.0, 0.1, "12 keys up is an octave" );
	bytes [ player + 233 ] = 1;
	tracked_play ( report, bytes, row * 6, heard );

	double first = song_loudness ( heard.left.data ( ), row * 4 + TRACKED_TEST_TICK * 4 + 200, 550 );
	double next = song_loudness ( heard.left.data ( ), row * 4 + TRACKED_TEST_TICK * 8 + 200, 550 );

	report.close ( next / first, 8.0 / 12.0, 0.01, "an envelope falls in a line from 64 to 0 over 16 ticks" );
	bytes [ player + 233 ] = 0;
	bytes [ player + 263 + 14 ] = 2;
	tracked_put ( bytes, player + 263 + 8, 32, 4 );
	tracked_play ( report, bytes, row * 6, heard );
	report.close ( heard.hertz ( 300, row - 300 ), TRACKED_TEST_HERTZ * 0.5, 0.05, "a loop there and back turns at its ends, so its wave takes twice as long" );

}

void tests::tracked_it_plays_behind_its_notes ( check& report ) {

	const uint8_t packed [ ] = { 0x81, 3, 60, 1, 0, 0x81, 3, 72, 1, 0, 0, 0x81, 1, 255, 0, 0x81, 11, 60, 1, 26, 40, 0, 0, 0 };
	stock::list < uint8_t > bytes;
	tracked_sound heard;
	tracked_sound alone;
	int32_t row = TRACKED_TEST_ROW;

	tracked_it ( bytes, packed, sizeof ( packed ), 7 );

	if ( !tracked_play ( report, bytes, row * 7, alone ) )
		return;

	report.close ( alone.hertz ( 300, row - 300 ), TRACKED_TEST_HERTZ, 0.05, "note 60 plays its sample as it is" );
	report.close ( alone.hertz ( row + 300, row - 300 ), TRACKED_TEST_HERTZ * 2.0, 0.1, "note 72 is an octave up and cuts the one before" );
	report.expect ( song_loudness ( alone.left.data ( ), row * 5, row ) < song_loudness ( alone.left.data ( ), 0, row ), "a low pass at 40 takes some of it away" );
	bytes [ 224 + 17 ] = 1;
	tracked_put ( bytes, 224 + 20, 64, 2 );
	tracked_play ( report, bytes, row * 7, heard );

	double both = song_loudness ( heard.left.data ( ), row + 960, 4594 );
	double one = song_loudness ( alone.left.data ( ), row + 960, 4594 );

	report.close ( both / one, stock::sqrt ( 2.0 ), 0.01, "a note that goes on sounds behind the next" );
	report.expect ( song_loudness ( heard.left.data ( ), row * 3 + TRACKED_TEST_TICK * 3, 960 ) > 0.05, "and does not hear the key lifted" );

	double before = song_loudness ( alone.left.data ( ), row * 2 + 960, 734 );

	alone.left.clear ( );
	bytes [ 224 + 17 ] = 0;
	tracked_play ( report, bytes, row * 7, heard );
	report.close ( song_loudness ( heard.left.data ( ), row * 3 + TRACKED_TEST_TICK * 3 + 128, 734 ) / before, 0.75, 0.02, "a lifted key fades by 64 of 1024 each tick" );

}

void tests::tracked_it_unpacks_its_samples ( check& report ) {

	for ( int32_t mode = 0; mode < 4; mode++ ) {

		const int32_t widths [ 6 ] = { 9, 5, 8, 3, 7, 9 };
		const int32_t wide_widths [ 6 ] = { 17, 6, 12, 3, 15, 17 };
		bool wide = ( mode & 1 ) != 0;
		bool twice = ( mode & 2 ) != 0;
		int32_t widest = wide ? 17 : 9;
		int32_t width = widest;
		int32_t sum = 0;
		int32_t total = 0;
		tracked_bits bits;
		stock::list < uint8_t > block;
		stock::list < float > wanted;
		stock::list < float > got;

		for ( int32_t i = 0; i < 600; i++ ) {

			int32_t next = wide ? wide_widths [ i / 100 ] : widths [ i / 100 ];
			int32_t delta = i * 7 % 5 - 2;

			if ( next != width ) {

				int32_t code = next < width ? next : next - 1;

				if ( width == widest ) {

					bits.put ( 1 << ( widest - 1 ) | ( next - 1 ), width );

				} else if ( width < 7 ) {

					bits.put ( 1 << ( width - 1 ), width );
					bits.put ( code - 1, wide ? 4 : 3 );

				} else {

					bits.put ( ( ( ( 1 << ( widest - 1 ) ) - 1 ) >> ( widest - width ) ) - ( wide ? 8 : 4 ) + code, width );

				}

				width = next;

			}

			bits.put ( width == widest ? delta & ( 1 << ( widest - 1 ) ) - 1 : delta, width );
			sum += delta;
			total += sum;
			wanted.push ( wide ? static_cast < float > ( twice ? total : sum ) / 32768.0f : static_cast < float > ( static_cast < int8_t > ( twice ? total : sum ) ) / 128.0f );

		}

		block.push ( static_cast < uint8_t > ( bits.bytes.count ( ) ) );
		block.push ( static_cast < uint8_t > ( bits.bytes.count ( ) >> 8 ) );
		block.add ( bits.bytes.data ( ), bits.bytes.count ( ) );
		block.push ( 0 );
		sound::it_file_unpack ( { block.data ( ), block.count ( ) }, 0, 600, wide, twice, got );

		bool same = got.count ( ) == wanted.count ( );

		for ( int32_t i = 0; i < got.count ( ) && same; i++ )
			same = got [ i ] == wanted [ i ];

		report.expect ( same, wide ? "16 bit samples unpack exactly through six widths" : "8 bit samples unpack exactly through six widths" );

	}

}

void tests::tracked_songs_loop_as_streams ( check& report ) {

	const uint8_t orders [ 2 ] = { 0, 1 };
	stock::list < uint8_t > bytes;
	stock::list < float > heard;
	sound::stream_source source;
	tracked_sound whole;
	stock::text why;
	int32_t row = TRACKED_TEST_ROW;
	double worst = 0.0;

	tracked_mod ( bytes, orders, 2, 2 );
	tracked_mod_cell ( bytes, 0, 0, 428, 2, 15, 1 );
	tracked_mod_cell ( bytes, 64, 0, 428, 1, 0, 0 );
	tracked_mod_cell ( bytes, 64 + 40, 0, 428, 2, 0, 0 );
	tracked_mod_cell ( bytes, 64 + 63, 0, 0, 0, 11, 1 );
	row = TRACKED_TEST_TICK;

	if ( !tracked_play ( report, bytes, row * 128, whole ) || !report.expect ( sound::stream_open_tracked ( source, bytes, 48000, true, why ), "the module opens as a stream" ) )
		return;

	report.expect ( source.loop_start == row * 64 && source.loop_end == row * 128, "it goes round from order 1" );
	heard.resize ( row * 256 );

	for ( int32_t at = 0; at < heard.count ( ); at += 480 ) {

		sound::stream_fill ( source );
		sound::stream_gather ( source, 0, at, 480, heard.data ( ) + at );
		sound::stream_release ( source, at + 480 );

	}

	for ( int32_t i = 0; i < heard.count ( ); i++ ) {

		int32_t in = i < row * 128 ? i : row * 64 + ( i - row * 64 ) % ( row * 64 );

		if ( i < row * 128 || in >= row * 64 + 256 )
			worst = stock::max ( worst, static_cast < double > ( stock::abs ( heard [ i ] - whole.left [ in ] ) ) );

	}

	report.expect ( worst < 1.0e-5, "each time round is the same to the sample" );
	report.expect ( heard [ row * 128 + 20 ] > 0.1f, "and the note before rings into the new round for a moment" );
	sound::stream_open_tracked ( source, bytes, 48000, false, why );
	sound::stream_seek ( source, row * 70 + 123 );
	sound::stream_fill ( source, 1 );
	sound::stream_gather ( source, 0, 0, 480, heard.data ( ) );
	worst = 0.0;

	for ( int32_t i = 0; i < 480; i++ )
		worst = stock::max ( worst, static_cast < double > ( stock::abs ( heard [ i ] - whole.left [ row * 70 + 123 + i ] ) ) );

	report.expect ( worst < 1.0e-5, "a seek lands on the sample" );
	report.same ( static_cast < int32_t > ( source.frames ), row * 128 + TRACKED_FALL, "without a loop it ends after one round and a short fall" );

}

void tests::tracked_songs_refuse_what_is_damaged ( check& report ) {

	const uint8_t orders [ 1 ] = { 0 };
	const uint8_t letters [ ] = { 0x20 | 0x80, 0x40, 1, 6, 0x08, 0 };
	const uint8_t notes [ ] = { 0x9f, 49, 1, 1, 16, 4, 0x80 };
	const uint8_t cells [ ] = { 0x81, 15, 60, 1, 32, 8, 0x44, 0 };
	stock::list < uint8_t > whole [ 4 ];
	stock::text why;
	uint32_t seed = 1;
	int32_t played = 0;

	tracked_mod ( whole [ 0 ], orders, 1, 1 );
	tracked_mod_cell ( whole [ 0 ], 0, 0, 428, 1, 4, 0x44 );
	tracked_s3m ( whole [ 1 ], letters, sizeof ( letters ), 8363 );
	tracked_xm ( whole [ 2 ], notes, sizeof ( notes ), 2, false );
	tracked_it ( whole [ 3 ], cells, sizeof ( cells ), 2 );

	for ( const stock::list < uint8_t >& one : whole ) {

		for ( int32_t size = 0; size < one.count ( ); size += size < 600 ? 1 : 37 ) {

			sound::tracked_song song;

			why = stock::text ( );

			if ( !sound::tracked_read ( one.data ( ), size, song, why ) && why.empty ( ) )
				report.expect ( false, "a refusal says why" );

		}

		for ( int32_t turn = 0; turn < 300; turn++ ) {

			stock::list < uint8_t > hurt = one;
			sound::tracked_feed feed;
			float room [ 2 ] [ 2000 ];
			float* planes [ 2 ] = { room [ 0 ], room [ 1 ] };

			for ( int32_t i = 0; i < 6; i++ ) {

				seed = seed * 1664525u + 1013904223u;
				hurt [ static_cast < int32_t > ( ( seed >> 8 ) % static_cast < uint32_t > ( hurt.count ( ) ) ) ] = static_cast < uint8_t > ( seed );

			}

			if ( !sound::tracked_feed_open ( feed, hurt, 8000, why ) )
				continue;

			played++;

			for ( int32_t k = 0; k < 4; k++ )
				sound::tracked_feed_read ( feed, planes, 2000 );

		}

	}

	report.expect ( played > 300, "1200 files with six bytes changed are played or refused" );

	stock::list < uint8_t > words = whole [ 0 ];

	tracked_word ( words, 1080, "what" );

	sound::tracked_song song;

	report.expect ( !sound::tracked_read ( words.data ( ), words.count ( ), song, why ) && why == "it is not a module of a kind that is known", why.get ( ) );

}

void tests::tracked_songs_play_from_a_game ( check& report ) {

	const uint8_t orders [ 1 ] = { 0 };
	stock::list < uint8_t > bytes;
	sound::stream_source source;
	stock::text folder;
	stock::text why;

	if ( !report.expect ( os::folder_temp_make ( "lathe-tracked", folder ) == os::file_error::NONE, "a temporary folder is made" ) )
		return;

	stock::text path = stock::path_join ( folder, "tune.mod" );

	tracked_mod ( bytes, orders, 1, 1 );
	report.expect ( !play::music_open ( source, path, true, why ) && why == "the file is missing", why.get ( ) );
	os::file_save ( path, bytes );
	report.expect ( play::music_open ( source, path, true, why ) && source.channels == 2 && source.kind == sound::stream_kind::TRACKED, "a module plays without a bank beside it" );
	sound::stream_close ( source );
	os::folder_remove_tree ( folder );

}

void tests::tracked_tests ( suite& all ) {

	all.add ( "tracked_mod_plays_in_time_and_tune", tracked_mod_plays_in_time_and_tune );
	all.add ( "tracked_slides_move_by_the_tick", tracked_slides_move_by_the_tick );
	all.add ( "tracked_rows_are_held_repeated_and_jumped", tracked_rows_are_held_repeated_and_jumped );
	all.add ( "tracked_s3m_plays_packed_patterns", tracked_s3m_plays_packed_patterns );
	all.add ( "tracked_xm_plays_envelopes_and_loops", tracked_xm_plays_envelopes_and_loops );
	all.add ( "tracked_it_plays_behind_its_notes", tracked_it_plays_behind_its_notes );
	all.add ( "tracked_it_unpacks_its_samples", tracked_it_unpacks_its_samples );
	all.add ( "tracked_songs_loop_as_streams", tracked_songs_loop_as_streams );
	all.add ( "tracked_songs_refuse_what_is_damaged", tracked_songs_refuse_what_is_damaged );
	all.add ( "tracked_songs_play_from_a_game", tracked_songs_play_from_a_game );

}