#include "tests/vorbis_tests/vorbis_tests.h"
#include "tests/vorbis_data/vorbis_data.h"
#include "sound/formats/reading/reading.h"
#include "sound/formats/ogg/ogg.h"
#include "sound/formats/vorbis/bits/bits.h"
#include "sound/formats/vorbis/books/books.h"
#include "sound/formats/vorbis/transform/transform.h"
#include "stock/math/trigonometry/trigonometry.h"
#include "stock/math/exponential/exponential.h"
#include "stock/math/scalar/scalar.h"
#include "stock/numbers/random/random.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/writer/writer.h"

double tests::vorbis_noise_ratio ( const sound::clip& made, int32_t channel, double tone, double loudness ) {

	const float* plane = made.plane ( channel );
	double signal = 0.0;
	double noise = 0.0;

	for ( int32_t i = VORBIS_TESTS_EDGE; i < made.frames - VORBIS_TESTS_EDGE; i++ ) {

		double wanted = loudness * stock::sin ( 2.0 * stock::pi * tone * static_cast < double > ( i ) / VORBIS_TESTS_RATE );
		double got = plane [ i ];

		signal += wanted * wanted;
		noise += ( got - wanted ) * ( got - wanted );

	}

	return noise <= 0.0 ? 200.0 : 10.0 * stock::log10 ( signal / noise );

}

void tests::vorbis_decodes_tones_close_to_the_source ( check& report ) {

	sound::clip one;
	sound::clip two;
	stock::text why;

	report.expect ( sound::reading_clip ( vorbis_one_tone, VORBIS_DATA_ONE_TONE, one, why ), why.get ( ) );
	report.expect ( one.channels == 2 && one.sample_rate == VORBIS_TESTS_RATE && one.frames == VORBIS_TESTS_FRAMES, "an Ogg Vorbis file reads with its channels, rate and every frame its last page counts" );

	if ( one.frames == VORBIS_TESTS_FRAMES && one.channels == 2 ) {

		double spread = 0.5 / stock::sqrt ( 2.0 );
		double left = vorbis_noise_ratio ( one, 0, 1000.0, spread );
		double right = vorbis_noise_ratio ( one, 1, 1000.0, spread );
		float peak = 0.0f;

		for ( int32_t i = 0; i < one.frames; i++ )
			peak = stock::max ( peak, stock::abs ( one.plane ( 0 ) [ i ] ) );

		report.expect ( left > 30.0 && right > 30.0, stock::text ( stock::writer ( ).add ( "a 1 kHz tone spread on both channels at 3 dB less, as the encoder made it from one channel, comes back within 30 dB: " ).fixed ( left, 1 ).add ( " and " ).fixed ( right, 1 ).add ( " dB" ).get ( ) ).get ( ) );
		report.expect ( peak > spread * 0.9 && peak < spread * 1.1, "at that loudness" );

	}

	report.expect ( sound::reading_clip ( vorbis_two_tones, VORBIS_DATA_TWO_TONES, two, why ), why.get ( ) );
	report.expect ( two.channels == 2 && two.sample_rate == VORBIS_TESTS_RATE && two.frames == VORBIS_TESTS_FRAMES, "a file with a tone on each channel too" );

	if ( two.frames == VORBIS_TESTS_FRAMES && two.channels == 2 ) {

		double left = vorbis_noise_ratio ( two, 0, 440.0, 0.5 );
		double right = vorbis_noise_ratio ( two, 1, 660.0, 0.5 );

		report.expect ( left > 30.0 && right > 30.0, stock::text ( stock::writer ( ).add ( "each channel keeps its own tone: " ).fixed ( left, 1 ).add ( " and " ).fixed ( right, 1 ).add ( " dB" ).get ( ) ).get ( ) );
		report.expect ( vorbis_noise_ratio ( two, 0, 660.0, 0.5 ) < 3.0, "and the channels are not swapped" );

	}

	report.expect ( sound::reading_known ( stock::text ( "music/theme.OGG" ) ) && sound::reading_known ( stock::text ( "hit.wav" ) ) && !sound::reading_known ( stock::text ( "hit.mp3" ) ), "WAV and Ogg Vorbis are the sound files Lathe reads" );

}

void tests::vorbis_checks_pages_and_survives_damage ( check& report ) {

	sound::ogg_stream stream;
	stock::text why;

	report.expect ( sound::ogg_read ( vorbis_one_tone, VORBIS_DATA_ONE_TONE, stream, why ) && stream.pages >= 3 && stream.bad_pages == 0 && stream.ended && stream.packets.count ( ) >= 4, "the pages read, each one's checksum right, ending on the last page" );

	uint32_t stored = static_cast < uint32_t > ( vorbis_one_tone [ 22 ] ) | static_cast < uint32_t > ( vorbis_one_tone [ 23 ] ) << 8 | static_cast < uint32_t > ( vorbis_one_tone [ 24 ] ) << 16 | static_cast < uint32_t > ( vorbis_one_tone [ 25 ] ) << 24;
	int64_t second = sound::ogg_find ( vorbis_one_tone, VORBIS_DATA_ONE_TONE, 4 );

	report.expect ( second > 0 && sound::ogg_page_crc ( vorbis_one_tone, second ) == stored, "a page's checksum is the Ogg CRC of the page with that field zeroed" );
	report.expect ( sound::ogg_crc ( reinterpret_cast < const uint8_t* > ( "" ), 0, 0 ) == 0u, "and nothing sums to zero" );

	stock::list < uint8_t > damaged;

	damaged.resize ( VORBIS_DATA_ONE_TONE );
	stock::bytes_copy ( damaged.data ( ), vorbis_one_tone, VORBIS_DATA_ONE_TONE );
	damaged [ VORBIS_DATA_ONE_TONE / 2 ] ^= 0x5Au;

	sound::ogg_stream hurt;

	sound::ogg_read ( damaged.data ( ), damaged.count ( ), hurt, why );
	report.expect ( hurt.bad_pages == 1, "a damaged page is found by its checksum and left out" );

	sound::clip cut;

	report.expect ( !sound::reading_clip ( vorbis_one_tone, 3000, cut, why ) || cut.frames < VORBIS_TESTS_FRAMES, "a file cut short reads only what is there" );
	report.expect ( !sound::reading_clip ( vorbis_one_tone, 40, cut, why ) && !why.empty ( ), "and one cut inside its headers is refused with a reason" );
	report.expect ( !sound::reading_clip ( reinterpret_cast < const uint8_t* > ( "OggS" ), 4, cut, why ) && !sound::reading_clip ( nullptr, 0, cut, why ), "so are four bytes and nothing" );

	stock::random_state random = stock::random_seeded ( 9817 );
	int32_t survived = 0;

	for ( int32_t round = 0; round < VORBIS_TESTS_FUZZ; round++ ) {

		stock::list < uint8_t > bytes;
		const uint8_t* source = round % 2 == 0 ? vorbis_one_tone : vorbis_two_tones;
		int32_t size = round % 2 == 0 ? VORBIS_DATA_ONE_TONE : VORBIS_DATA_TWO_TONES;
		int32_t flips = 1 + static_cast < int32_t > ( stock::random_next ( random ) % 8 );

		bytes.resize ( size );
		stock::bytes_copy ( bytes.data ( ), source, size );

		for ( int32_t i = 0; i < flips; i++ ) {

			int32_t at = static_cast < int32_t > ( stock::random_next ( random ) % static_cast < uint32_t > ( size ) );

			bytes [ at ] = static_cast < uint8_t > ( stock::random_next ( random ) );

		}

		if ( round % 5 == 0 ) {

			int32_t at = 58 + static_cast < int32_t > ( stock::random_next ( random ) % 3000u );

			for ( int32_t i = at; i < at + 4 && i < size; i++ )
				bytes [ i ] = 0;

		}

		sound::clip made;
		bool fine = sound::reading_clip ( bytes.data ( ), bytes.count ( ), made, why );

		if ( !fine || ( made.frames >= 0 && made.frames <= VORBIS_TESTS_FRAMES * 2 && made.channels >= 1 && made.channels <= 2 ) )
			survived++;

	}

	report.same ( survived, VORBIS_TESTS_FUZZ, "random damage to either file is refused or read without going wrong" );

}

void tests::vorbis_reads_floats_codewords_and_the_inverse_transform ( check& report ) {

	report.expect ( sound::vorbis_float ( 0x60100000u ) == 1.0f && sound::vorbis_float ( 0x80000000u | ( 767u << 21 ) | 0x100000u ) == -0.5f, "Vorbis floats unpack: mantissa times two to the exponent less 788" );
	report.expect ( sound::vorbis_ilog ( 0 ) == 0 && sound::vorbis_ilog ( 1 ) == 1 && sound::vorbis_ilog ( 3 ) == 2 && sound::vorbis_ilog ( 4 ) == 3 && sound::vorbis_ilog ( 0x7FFFFFFFu ) == 31, "ilog counts the bits a value needs" );
	report.expect ( sound::books_lookup1 ( 16, 2 ) == 4 && sound::books_lookup1 ( 17, 2 ) == 4 && sound::books_lookup1 ( 26, 3 ) == 2 && sound::books_lookup1 ( 27, 3 ) == 3, "lookup 1 books find the largest side whose power fits" );

	uint8_t stream [ 4 ] = { 0xB5u, 0x00u, 0x00u, 0x00u };
	sound::vorbis_bits bits = sound::vorbis_bits_over ( stream, 4 );

	report.expect ( sound::vorbis_read ( bits, 3 ) == 5u && sound::vorbis_read ( bits, 5 ) == 22u && sound::vorbis_bit ( bits ) == 0, "bits come out least significant first" );

	sound::vorbis_book book;
	stock::text why;
	const uint8_t lengths [ 8 ] = { 2, 4, 4, 4, 4, 2, 3, 3 };
	const char* codes [ 8 ] = { "00", "0100", "0101", "0110", "0111", "10", "110", "111" };
	const int32_t order [ 8 ] = { 5, 0, 7, 1, 6, 4, 2, 3 };

	book.entries = 8;
	book.used = 8;
	book.dimensions = 1;

	for ( uint8_t length : lengths )
		book.lengths.push ( length );

	bool built = sound::books_words ( book, why ) && sound::books_tree ( book, why );
	uint8_t packed [ 8 ] = { };
	int32_t bit = 0;

	for ( int32_t entry : order ) {

		for ( const char* letter = codes [ entry ]; *letter; letter++ ) {

			if ( *letter == '1' )
				packed [ bit / 8 ] = static_cast < uint8_t > ( packed [ bit / 8 ] | ( 1u << ( bit % 8 ) ) );

			bit++;

		}

	}

	sound::vorbis_bits reading = sound::vorbis_bits_over ( packed, 8 );
	bool same = built;

	for ( int32_t entry : order )
		same = same && sound::books_decode ( book, reading ) == entry;

	report.expect ( same, "codewords are built from their lengths as the specification's example shows, and read back in order" );

	book.lengths [ 1 ] = 1;
	report.expect ( !sound::books_words ( book, why ), "lengths that overfill the tree are refused" );

	sound::vorbis_transform plan;
	const int32_t size = 256;
	stock::list < float > spectrum;
	stock::list < float > out;
	stock::random_state random = stock::random_seeded ( 77 );
	double worst = 0.0;

	spectrum.resize ( size / 2 );
	out.resize ( size );

	for ( int32_t k = 0; k < size / 2; k++ )
		spectrum [ k ] = static_cast < float > ( static_cast < int32_t > ( stock::random_next ( random ) % 2001u ) - 1000 ) / 1000.0f;

	report.expect ( sound::transform_prepare ( plan, size ), "a transform is prepared for a block size" );
	sound::transform_inverse ( plan, spectrum.data ( ), out.data ( ) );

	for ( int32_t i = 0; i < size; i++ ) {

		double sum = 0.0;

		for ( int32_t k = 0; k < size / 2; k++ )
			sum += spectrum [ k ] * stock::cos ( 2.0 * stock::pi / size * ( i + 0.5 + size / 4.0 ) * ( k + 0.5 ) );

		worst = stock::max ( worst, stock::abs ( sum - out [ i ] ) );

	}

	report.expect ( worst < 1.0e-3, stock::text ( stock::writer ( ).add ( "the fast inverse MDCT matches the specification's sum: worst difference " ).fixed ( worst, 6 ).get ( ) ).get ( ) );
	report.expect ( !sound::transform_prepare ( plan, 100 ) && !sound::transform_prepare ( plan, 4 ), "and only powers of two from 8 are accepted" );

}

void tests::vorbis_tests ( suite& into ) {

	into.add ( "vorbis_decodes_tones_close_to_the_source", vorbis_decodes_tones_close_to_the_source );
	into.add ( "vorbis_checks_pages_and_survives_damage", vorbis_checks_pages_and_survives_damage );
	into.add ( "vorbis_reads_floats_codewords_and_the_inverse_transform", vorbis_reads_floats_codewords_and_the_inverse_transform );

}