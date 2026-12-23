#include "tests/encoding_tests/encoding_tests.h"
#include "tests/stream_tests/stream_tests.h"
#include "content/cooking/sounds/sounds.h"
#include "content/settings/known/known.h"
#include "os/files/folders/folders.h"
#include "sound/formats/ogg/ogg.h"
#include "sound/formats/packing/packing.h"
#include "sound/formats/wav/wav.h"
#include "sound/sources/stream/stream.h"
#include "stock/strings/paths/paths.h"
#include "sound/formats/reading/reading.h"
#include "sound/formats/vorbis/encoding/encoding.h"
#include "sound/formats/vorbis/transform/transform.h"
#include "stock/math/exponential/exponential.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/trigonometry/trigonometry.h"
#include "stock/numbers/random/random.h"
#include "stock/strings/writer/writer.h"

void tests::encoding_tones ( sound::clip& out, int32_t channels, int32_t frames, double loudness ) {

	out.make ( channels, ENCODING_TESTS_RATE, frames );

	for ( int32_t c = 0; c < channels; c++ )
		for ( int32_t i = 0; i < frames; i++ )
			out.plane ( c ) [ i ] = static_cast < float > ( loudness * stock::sin ( stock::tau * ( 400.0 * ( c + 1 ) ) * i / ENCODING_TESTS_RATE ) );

}

double tests::encoding_tone_level ( const sound::clip& from, int32_t channel, double hertz ) {

	double across = 0.0;
	double along = 0.0;

	for ( int32_t i = 0; i < from.frames; i++ ) {

		double angle = stock::tau * hertz * i / ENCODING_TESTS_RATE;

		across += static_cast < double > ( from.plane ( channel ) [ i ] ) * stock::sin ( angle );
		along += static_cast < double > ( from.plane ( channel ) [ i ] ) * stock::cos ( angle );

	}

	return 2.0 * stock::sqrt ( across * across + along * along ) / from.frames;

}

double tests::encoding_noise_ratio ( const sound::clip& from, const sound::clip& made ) {

	double signal = 0.0;
	double noise = 0.0;

	for ( int32_t c = 0; c < from.channels; c++ ) {

		for ( int32_t i = 0; i < from.frames; i++ ) {

			double wanted = from.plane ( c ) [ i ];
			double off = made.plane ( c ) [ i ] - wanted;

			signal += wanted * wanted;
			noise += off * off;

		}

	}

	return 10.0 * stock::log10 ( signal / stock::max ( noise, 1.0e-30 ) );

}

void tests::encoding_transform_goes_there_and_back ( check& report ) {

	const int32_t half = 128;
	sound::vorbis_transform plan;
	stock::list < float > slope;
	stock::random_state dice = stock::random_seeded ( 11 );
	float source [ half * 5 ];
	float made [ half * 5 ] = { };
	float worst = 0.0f;

	sound::transform_prepare ( plan, half * 2 );
	sound::transform_slope ( half, slope );

	for ( float& one : source )
		one = stock::random_between ( dice, -1.0f, 1.0f );

	for ( int32_t b = 0; b < 4; b++ ) {

		float block [ half * 2 ];
		float spectrum [ half ];

		for ( int32_t i = 0; i < half * 2; i++ )
			block [ i ] = source [ b * half + i ];

		sound::transform_window ( block, half * 2, slope.data ( ), half, slope.data ( ), half );
		sound::transform_forward ( plan, block, spectrum );
		sound::transform_inverse ( plan, spectrum, block );
		sound::transform_window ( block, half * 2, slope.data ( ), half, slope.data ( ), half );

		for ( int32_t i = 0; i < half * 2; i++ )
			made [ b * half + i ] += block [ i ];

	}

	for ( int32_t i = half; i < half * 4; i++ )
		worst = stock::max ( worst, stock::abs ( made [ i ] - source [ i ] ) );

	report.expect ( worst < 2.0e-6f, stock::writer ( ).add ( "overlapping blocks turned to frequencies and back add up to what went in: off by " ).fixed ( static_cast < double > ( worst ), 8 ).take ( ).get ( ) );

}

void tests::encoding_pages_hold_packets_of_any_size ( check& report ) {

	const int32_t sizes [ 9 ] = { 0, 1, 254, 255, 256, 510, 65025, 65026, 200000 };
	stock::list < stock::list < uint8_t > > packets;
	stock::list < uint8_t > file;
	stock::random_state dice = stock::random_seeded ( 5 );
	sound::ogg_writer pages;
	sound::ogg_stream read;
	stock::text why;
	int32_t wrong = 0;

	for ( int32_t i = 0; i < 9; i++ ) {

		stock::list < uint8_t > packet;

		packet.resize ( sizes [ i ] );

		for ( uint8_t& one : packet )
			one = static_cast < uint8_t > ( stock::random_next ( dice ) );

		sound::ogg_put ( pages, packet, i * 100, i == 0, i == 8, file );
		packets.push ( stock::move ( packet ) );

	}

	if ( !report.expect ( sound::ogg_read ( file.data ( ), file.count ( ), read, why ), why.get ( ) ) )
		return;

	report.expect ( read.bad_pages == 0 && read.ended && read.last_granule == 800, "every page has a right checksum and the last one says so" );

	if ( !report.same ( read.packets.count ( ), 9, "every packet comes back" ) )
		return;

	for ( int32_t i = 0; i < 9; i++ ) {

		wrong += read.packets [ i ].size != sizes [ i ] ? 1 : 0;

		for ( int32_t b = 0; b < stock::min ( read.packets [ i ].size, sizes [ i ] ); b++ )
			wrong += read.bytes [ static_cast < int32_t > ( read.packets [ i ].from ) + b ] != packets [ i ] [ b ] ? 1 : 0;

	}

	report.same ( wrong, 0, "byte for byte, one that ends a page exactly and ones longer than a page included" );

}

void tests::encoding_tones_come_back_close ( check& report ) {

	for ( int32_t channels = 1; channels <= 8; channels++ ) {

		sound::clip from;
		sound::clip made;
		stock::list < uint8_t > file;
		stock::text why;

		encoding_tones ( from, channels, 24000, 0.25 );

		if ( !report.expect ( sound::encoding_ogg ( from, 5, file ) && sound::reading_clip ( file.data ( ), file.count ( ), made, why ), why.get ( ) ) )
			return;

		if ( !report.expect ( made.channels == channels && made.frames == 24000 && made.sample_rate == ENCODING_TESTS_RATE, "channels, length and rate are kept" ) )
			return;

		double ratio = encoding_noise_ratio ( from, made );

		report.expect ( ratio > 24.0, stock::writer ( ).number ( channels ).add ( " channels of tones: the noise is " ).fixed ( ratio, 1 ).add ( " dB below them" ).take ( ).get ( ) );

	}

}

void tests::encoding_quality_trades_size_for_noise ( check& report ) {

	const int32_t qualities [ 4 ] = { 2, 5, 7, 9 };
	sound::clip from;
	stock::random_state dice = stock::random_seeded ( 3 );
	double before = 0.0;
	int32_t size = 0;

	from.make ( 2, ENCODING_TESTS_RATE, ENCODING_TESTS_RATE * 2 );

	for ( int32_t c = 0; c < 2; c++ ) {

		float low = 0.0f;

		for ( int32_t i = 0; i < from.frames; i++ ) {

			double beat = stock::exp ( -( i % 12000 ) / 4000.0 );
			double chord = stock::sin ( stock::tau * 220.0 * i / ENCODING_TESTS_RATE ) + stock::sin ( stock::tau * 277.0 * i / ENCODING_TESTS_RATE ) + stock::sin ( stock::tau * 330.0 * i / ENCODING_TESTS_RATE );

			low += ( stock::random_between ( dice, -1.0f, 1.0f ) - low ) * 0.2f;
			from.plane ( c ) [ i ] = static_cast < float > ( 0.1 * chord + 0.2 * beat * static_cast < double > ( low ) );

		}

	}

	for ( int32_t quality : qualities ) {

		sound::clip made;
		stock::list < uint8_t > file;
		stock::text why;

		if ( !report.expect ( sound::encoding_ogg ( from, quality, file ) && sound::reading_clip ( file.data ( ), file.count ( ), made, why ) && made.frames == from.frames, why.get ( ) ) )
			return;

		double ratio = encoding_noise_ratio ( from, made );
		double smaller = from.frames * 4.0 / file.count ( );

		report.expect ( ratio > before && file.count ( ) > size, stock::writer ( ).add ( "quality " ).number ( quality ).add ( " costs more and is cleaner than the one below: " ).fixed ( file.count ( ) * 8.0 / 2000.0, 0 ).add ( " kbit/s, " ).fixed ( ratio, 1 ).add ( " dB" ).take ( ).get ( ) );
		report.expect ( smaller > 3.0, stock::writer ( ).add ( "and is at least three times smaller than 16-bit samples: " ).fixed ( smaller, 1 ).take ( ).get ( ) );
		before = ratio;
		size = file.count ( );

	}

}

void tests::encoding_keeps_every_length_and_silence ( check& report ) {

	const int32_t lengths [ 8 ] = { 1, 2, 63, 64, 1023, 1024, 1025, 5000 };

	for ( int32_t frames : lengths ) {

		sound::clip from;
		sound::clip made;
		stock::list < uint8_t > file;
		stock::text why;

		encoding_tones ( from, 2, frames, 0.5 );
		report.expect ( sound::encoding_ogg ( from, 5, file ) && sound::reading_clip ( file.data ( ), file.count ( ), made, why ) && made.frames == frames, stock::writer ( ).number ( frames ).add ( " frames in, " ).number ( made.frames ).add ( " out " ).add ( why ).take ( ).get ( ) );

	}

	sound::clip quiet;
	sound::clip made;
	stock::list < uint8_t > file;
	stock::text why;
	int32_t loud = 0;

	quiet.make ( 1, ENCODING_TESTS_RATE, ENCODING_TESTS_RATE );

	if ( !report.expect ( sound::encoding_ogg ( quiet, 5, file ) && sound::reading_clip ( file.data ( ), file.count ( ), made, why ) && made.frames == ENCODING_TESTS_RATE, why.get ( ) ) )
		return;

	for ( int32_t i = 0; i < made.frames; i++ )
		loud += made.plane ( 0 ) [ i ] != 0.0f ? 1 : 0;

	report.same ( loud, 0, "silence stays silent" );
	report.expect ( file.count ( ) < 2000, "and a second of it takes under 2,000 bytes" );
	report.expect ( !sound::encoding_ogg ( sound::clip ( ), 5, file ), "nothing is refused" );

}

void tests::encoding_speakers_stay_where_they_were ( check& report ) {

	for ( int32_t channels = 3; channels <= 8; channels++ ) {

		sound::clip from;
		sound::clip made;
		stock::list < uint8_t > file;
		sound::ogg_stream pages;
		sound::vorbis_setup heads;
		stock::text why;
		int32_t strayed = 0;

		encoding_tones ( from, channels, 24000, 0.2 );
		sound::encoding_ogg ( from, 6, file );

		if ( !report.expect ( sound::reading_clip ( file.data ( ), file.count ( ), made, why ) && made.channels == channels, why.get ( ) ) )
			return;

		for ( int32_t c = 0; c < channels; c++ )
			for ( int32_t t = 0; t < channels; t++ )
				strayed += stock::abs ( encoding_tone_level ( made, c, 400.0 * ( t + 1 ) ) - ( c == t ? 0.2 : 0.0 ) ) > 0.01 ? 1 : 0;

		report.same ( strayed, 0, stock::writer ( ).add ( "each of " ).number ( channels ).add ( " speakers keeps its own tone" ).take ( ).get ( ) );

	}

	report.expect ( sound::setup_channel ( 6, 1 ) == 2 && sound::setup_channel ( 6, 2 ) == 1 && sound::setup_channel ( 6, 5 ) == 3, "in a 5.1 file the second channel is the center, the third the right and the last the low one, as the Vorbis standard lists them" );

}

void tests::encoding_an_attack_has_no_noise_before_it ( check& report ) {

	sound::clip from;
	sound::clip made;
	stock::list < uint8_t > file;
	stock::random_state dice = stock::random_seeded ( 9 );
	stock::text why;
	double before = 0.0;
	double after = 0.0;

	from.make ( 1, ENCODING_TESTS_RATE, 24000 );

	for ( int32_t i = 12000; i < 24000; i++ )
		from.plane ( 0 ) [ i ] = stock::random_between ( dice, -0.7f, 0.7f ) * static_cast < float > ( stock::exp ( -( i - 12000 ) / 2000.0 ) );

	if ( !report.expect ( sound::encoding_ogg ( from, 5, file ) && sound::reading_clip ( file.data ( ), file.count ( ), made, why ), why.get ( ) ) )
		return;

	for ( int32_t i = 11000; i < 11800; i++ )
		before += static_cast < double > ( made.plane ( 0 ) [ i ] * made.plane ( 0 ) [ i ] ) / 800.0;

	for ( int32_t i = 12000; i < 12800; i++ )
		after += static_cast < double > ( made.plane ( 0 ) [ i ] * made.plane ( 0 ) [ i ] ) / 800.0;

	double under = 10.0 * stock::log10 ( stock::max ( before, 1.0e-20 ) / after );

	report.expect ( under < -60.0, stock::writer ( ).add ( "4 to 20 ms before a strike it is at least 60 dB quieter: " ).fixed ( under, 1 ).add ( " dB" ).take ( ).get ( ) );

}

void tests::encoding_adpcm_takes_a_quarter ( check& report ) {

	const int32_t lengths [ 5 ] = { 1, 1016, 1017, 1018, 48000 };

	for ( int32_t channels = 1; channels <= 6; channels++ ) {

		for ( int32_t frames : lengths ) {

			sound::clip from;
			sound::clip made;
			stock::list < uint8_t > file;
			stock::text why;

			encoding_tones ( from, channels, frames, 0.5 );

			if ( !report.expect ( sound::packing_wav ( from, file ) && sound::reading_clip ( file.data ( ), file.count ( ), made, why ) && made.frames == frames && made.channels == channels, why.get ( ) ) )
				return;

			if ( frames != 48000 )
				continue;

			double ratio = encoding_noise_ratio ( from, made );
			double smaller = frames * channels * 2.0 / file.count ( );

			report.same ( file.count ( ), PACKING_HEAD + 48 * PACKING_BLOCK * channels, "48 blocks of 1,017 frames hold a second" );
			report.expect ( ratio > 30.0, stock::writer ( ).number ( channels ).add ( " channels: " ).fixed ( ratio, 1 ).add ( " dB of tone over noise at " ).fixed ( smaller, 2 ).add ( " times smaller" ).take ( ).get ( ) );

		}

	}

	sound::packed_ima state { 0, 16 };

	report.expect ( sound::packing_nibble ( state, 50 ) == 5 && state.value == 46 && state.step == 20, "from step 34 the reachable values are 4, 12, 21, 29, 38, 46, 55 and 63, so 50 becomes 46, the sixth, and the step moves up by four" );

}

void tests::encoding_loops_stay_on_their_samples ( check& report ) {

	stock::text root;

	if ( !report.expect ( os::folder_temp_make ( "lathe-encoding", root ) == os::file_error::NONE, "a temporary folder is made" ) )
		return;

	const char* keeps [ 2 ] = { "packed", "vorbis" };
	stock::text path = stock::path_join ( root, "looped.kept" );
	sound::clip from;

	encoding_tones ( from, 2, 30000, 0.3 );
	from.set_loop ( 1234, 25678 );

	for ( const char* keep : keeps ) {

		stock::list < uint8_t > file;
		sound::clip whole;
		sound::stream_source source;
		stock::text why;

		if ( !report.expect ( content::sounds_keep ( from, stock::text ( keep ), stock::text ( "middle" ), file ) && sound::reading_clip ( file.data ( ), file.count ( ), whole, why ), why.get ( ) ) )
			continue;

		report.expect ( whole.loop_start == 1234 && whole.loop_end == 25678, stock::writer ( ).add ( keep ).add ( " keeps the loop, read whole" ).take ( ).get ( ) );
		os::file_replace ( path, file.data ( ), file.count ( ) );
		report.expect ( sound::stream_open ( source, path, true, 0, why ) && source.loop_start == 1234 && source.loop_end == 25678, stock::writer ( ).add ( keep ).add ( " streams with it: " ).add ( why ).take ( ).get ( ) );
		bool round = stream_drain ( source, whole, 0, 100000, true, why );

		report.expect ( round, stock::writer ( ).add ( keep ).add ( " goes round on the same samples: " ).add ( why ).take ( ).get ( ) );
		sound::stream_close ( source );

	}

	os::folder_remove_tree ( root );

}

void tests::encoding_settings_choose_how_a_sound_is_kept ( check& report ) {

	const char* keeps [ 5 ] [ 2 ] = { { "exact", "middle" }, { "packed", "middle" }, { "vorbis", "highest" }, { "vorbis", "middle" }, { "vorbis", "low" } };
	stock::random_state dice = stock::random_seeded ( 17 );
	stock::list < uint8_t > file;
	sound::clip from;
	int32_t before = 0x7fffffff;

	encoding_tones ( from, 2, 48000, 0.2 );

	for ( int32_t i = 0; i < from.frames * from.channels; i++ )
		from.samples [ i ] += stock::random_between ( dice, -0.1f, 0.1f );

	sound::wav_write ( from, sound::wav_kind::PCM_16, file );

	for ( const auto& keep : keeps ) {

		stock::list < content::settled_setting > settled;
		stock::list < uint8_t > out;
		sound::clip made;
		stock::text why;

		settled.resize ( 2 );
		settled [ 0 ].rule = content::known_find ( content::asset_kind::SOUND, "keep" );
		settled [ 0 ].value = stock::text ( keep [ 0 ] );
		settled [ 1 ].rule = content::known_find ( content::asset_kind::SOUND, "quality" );
		settled [ 1 ].value = stock::text ( keep [ 1 ] );

		if ( !report.expect ( settled [ 0 ].rule && settled [ 1 ].rule && content::sounds_cook ( file.data ( ), file.count ( ), settled, content::sound_cut ( ), out, why ), "it is made" ) )
			return;

		report.expect ( out.count ( ) < before && sound::reading_clip ( out.data ( ), out.count ( ), made, why ) && made.frames == 48000 && made.channels == 2, stock::writer ( ).add ( keep [ 0 ] ).add ( " at " ).add ( keep [ 1 ] ).add ( " takes less than the one before and reads back: " ).number ( out.count ( ) ).add ( " bytes " ).add ( why ).take ( ).get ( ) );
		before = out.count ( );

	}

}

void tests::encoding_tests ( suite& into ) {

	into.add ( "encoding_transform_goes_there_and_back", encoding_transform_goes_there_and_back );
	into.add ( "encoding_pages_hold_packets_of_any_size", encoding_pages_hold_packets_of_any_size );
	into.add ( "encoding_tones_come_back_close", encoding_tones_come_back_close );
	into.add ( "encoding_quality_trades_size_for_noise", encoding_quality_trades_size_for_noise );
	into.add ( "encoding_keeps_every_length_and_silence", encoding_keeps_every_length_and_silence );
	into.add ( "encoding_speakers_stay_where_they_were", encoding_speakers_stay_where_they_were );
	into.add ( "encoding_an_attack_has_no_noise_before_it", encoding_an_attack_has_no_noise_before_it );
	into.add ( "encoding_adpcm_takes_a_quarter", encoding_adpcm_takes_a_quarter );
	into.add ( "encoding_loops_stay_on_their_samples", encoding_loops_stay_on_their_samples );
	into.add ( "encoding_settings_choose_how_a_sound_is_kept", encoding_settings_choose_how_a_sound_is_kept );

}