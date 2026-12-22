#include "tests/analysis_tests/analysis_tests.h"
#include "tests/hearing_tests/hearing_tests.h"
#include "play/hearing/hearing.h"
#include "os/files/files/files.h"
#include "os/files/folders/folders.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/exponential/exponential.h"
#include "stock/math/trigonometry/trigonometry.h"
#include "stock/numbers/random/random.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

void tests::analysis_tone ( sound::loudness& meter, double hertz, float amplitude, int32_t channels, double seconds ) {

	const int32_t chunk = ANALYSIS_TESTS_RATE / 50;
	stock::list < float > memory;
	float* planes [ BIQUAD_CHANNELS_MOST ] = { };

	memory.resize ( chunk * BIQUAD_CHANNELS_MOST );

	for ( int32_t c = 0; c < BIQUAD_CHANNELS_MOST; c++ )
		planes [ c ] = memory.data ( ) + c * chunk;

	for ( int32_t k = 0; k < static_cast < int32_t > ( seconds * 50.0 ); k++ ) {

		for ( int32_t c = 0; c < BIQUAD_CHANNELS_MOST; c++ )
			for ( int32_t i = 0; i < chunk; i++ )
				planes [ c ] [ i ] = c < channels ? amplitude * static_cast < float > ( stock::sin ( stock::tau * hertz * ( k * chunk + i ) / ANALYSIS_TESTS_RATE ) ) : 0.0f;

		sound::loudness_take ( meter, planes, chunk );

	}

}

void tests::analysis_loudness_reads_known_tones ( check& report ) {

	sound::loudness meter;

	sound::loudness_start ( meter, 2, ANALYSIS_TESTS_RATE );
	report.expect ( sound::loudness_whole ( meter ) == LOUDNESS_SILENT, "nothing heard is silent" );
	analysis_tone ( meter, 997.0, 1.0f, 1, 5.0 );
	report.close ( sound::loudness_whole ( meter ), -3.01, 0.02, "the standard's own check: a full 997 Hz tone in one channel is -3.01 LUFS" );
	report.close ( sound::loudness_over ( meter, LOUDNESS_PARTS_NOW ), -3.01, 0.02, "over 0.4 seconds" );
	report.close ( sound::loudness_over ( meter, LOUDNESS_PARTS ), -3.01, 0.02, "and over 3" );
	sound::loudness_start ( meter, 2, ANALYSIS_TESTS_RATE );
	analysis_tone ( meter, 1000.0, 0.0707946f, 2, 20.0 );
	report.close ( sound::loudness_whole ( meter ), -23.0, 0.05, "a 1000 Hz tone at -23 dB in both channels is -23 LUFS" );
	report.close ( meter.head.response ( 10000.0, ANALYSIS_TESTS_RATE ) * meter.rumble.response ( 10000.0, ANALYSIS_TESTS_RATE ), 1.585, 0.01, "10 kHz weighs 4 dB more" );
	report.expect ( meter.rumble.response ( 20.0, ANALYSIS_TESTS_RATE ) < 0.25, "and 20 Hz much less" );

}

void tests::analysis_loudness_leaves_out_the_quiet_parts ( check& report ) {

	sound::loudness meter;

	sound::loudness_start ( meter, 2, ANALYSIS_TESTS_RATE );
	analysis_tone ( meter, 1000.0, static_cast < float > ( stock::pow ( 10.0, -36.0 / 20.0 ) ), 2, 10.0 );
	analysis_tone ( meter, 1000.0, static_cast < float > ( stock::pow ( 10.0, -23.0 / 20.0 ) ), 2, 60.0 );
	analysis_tone ( meter, 1000.0, static_cast < float > ( stock::pow ( 10.0, -36.0 / 20.0 ) ), 2, 10.0 );
	report.close ( sound::loudness_whole ( meter ), -23.0, 0.1, "ten quiet seconds before and after a minute at -23 do not count" );
	report.close ( sound::loudness_over ( meter, LOUDNESS_PARTS ), -36.0, 0.05, "while the last three seconds are read as they are" );

}

void tests::analysis_bands_hold_the_level_of_a_tone ( check& report ) {

	sound::onsets ear;
	stock::list < float > samples;
	int32_t most = 0;

	samples.resize ( ANALYSIS_TESTS_RATE );

	for ( int32_t i = 0; i < samples.count ( ); i++ )
		samples [ i ] = 0.5f * static_cast < float > ( stock::sin ( stock::tau * 1000.0 * i / ANALYSIS_TESTS_RATE ) );

	report.expect ( sound::onsets_start ( ear, ANALYSIS_TESTS_RATE ), "the bands are laid out" );
	sound::onsets_take ( ear, samples.data ( ), samples.count ( ) );

	for ( int32_t b = 0; b < ONSETS_BANDS; b++ )
		if ( ear.bands [ b ] > ear.bands [ most ] )
			most = b;

	double low = static_cast < double > ( ear.edges [ most ] ) * ANALYSIS_TESTS_RATE / ear.plan.size;
	double high = static_cast < double > ( ear.edges [ most + 1 ] ) * ANALYSIS_TESTS_RATE / ear.plan.size;

	report.expect ( low <= 1000.0 && high > 1000.0, "a 1000 Hz tone is loudest in the band that holds 1000 Hz" );
	report.close ( ear.bands [ most ], 0.35355, 0.02, "at the tone's root mean square, 0.354 for a half" );
	report.expect ( ear.bands [ 0 ] < 0.0005f && ear.bands [ ONSETS_BANDS - 1 ] < 0.0005f, "and nothing shows at either end" );

}

void tests::analysis_strikes_are_found_where_they_fall ( check& report ) {

	sound::onsets ear;
	stock::list < float > samples;
	stock::random_state chance = stock::random_seeded ( 11 );
	const int32_t every = 18000;
	int32_t found = 0;
	double worst = 0.0;

	samples.resize ( every * 12 );

	for ( int32_t i = 0; i < samples.count ( ); i++ ) {

		int32_t since = i % every;
		float drum = i >= every ? static_cast < float > ( stock::exp ( -static_cast < double > ( since ) / 2400.0 ) ) : 0.0f;

		samples [ i ] = 0.5f * drum * stock::random_between ( chance, -1.0f, 1.0f ) + 0.05f * static_cast < float > ( stock::sin ( stock::tau * 220.0 * i / ANALYSIS_TESTS_RATE ) );

	}

	sound::onsets_start ( ear, ANALYSIS_TESTS_RATE );

	for ( int32_t at = 0; at < samples.count ( ); at += 480 ) {

		int32_t before = ear.strikes;

		sound::onsets_take ( ear, samples.data ( ) + at, 480 );

		if ( ear.strikes == before || ear.struck < every / 2 )
			continue;

		int64_t near = ( ear.struck + every / 2 ) / every * every;

		found++;
		worst = stock::max ( worst, stock::abs ( static_cast < double > ( ear.struck - near ) ) / ANALYSIS_TESTS_RATE );

	}

	report.same ( found, 11, "eleven drum hits over a held note are eleven strikes" );

	stock::writer said;

	said.add ( "each within 11 ms of where it was hit, the farthest " ).fixed ( worst * 1000.0, 1 ).add ( " ms" );
	report.expect ( worst < 0.011, said.get ( ) );

}

void tests::analysis_listens_to_a_bus ( check& report ) {

	stock::text root;

	if ( !report.expect ( os::folder_temp_make ( "lathe-listen", root ) == os::file_error::NONE, "a temporary folder is made" ) )
		return;

	stock::text file = stock::path_join ( root, "game.mixer" );

	hearing_tone_file ( stock::path_join ( root, "hum.wav" ) );
	hearing_write ( file, "lathe mixer 1\nbus world gain -6.0206\nbus music\n" );

	play::hearing_state state;
	float left = 0.0f;
	float right = 0.0f;

	state.root = root;
	state.mixer_file = file;
	play::hearing_start ( state, false );
	report.expect ( !play::hearing_listen ( state, "drums" ).heard, "a bus the mixer does not have is not heard" );
	report.expect ( play::hearing_listen ( state, "world" ).heard && play::hearing_listen ( state, "music" ).heard && play::hearing_listen ( state, nullptr ).heard, "game code listens to two buses and to the master" );
	hearing_energy ( state, left, right );
	play::hearing_play ( state, "hum.wav", "world", 1.0f, 1.0f );

	for ( int32_t i = 0; i < 8; i++ )
		hearing_energy ( state, left, right );

	lathe::bus_facts world = play::hearing_listen ( state, "world" );
	lathe::bus_facts music = play::hearing_listen ( state, "music" );

	report.close ( world.level, 0.125, 0.002, "a half high tone at 3 dB less a side, on a bus at a half, has a root mean square of an eighth" );
	report.close ( world.peak, 0.17678, 0.002, "and a peak of 0.177" );
	report.close ( world.loudness, -15.74, 0.15, "which on two sides is -0.69 + 10 log 0.03125, -15.7 LUFS" );
	report.expect ( music.level == 0.0f && music.loudness == -100.0f && music.strikes == 0, "while the other bus is silent" );
	report.expect ( world.strikes == 1 && stock::abs ( static_cast < double > ( world.struck - HEARING_TESTS_FRAMES ) ) < 600.0, "the tone's start is one strike, on the sound clock" );
	report.expect ( play::hearing_listen ( state, "world" ).peak == 0.0f, "a peak is told once" );
	play::hearing_stop ( state );
	os::folder_remove_tree ( root );

}

void tests::analysis_tests ( suite& into ) {

	into.add ( "analysis_loudness_reads_known_tones", analysis_loudness_reads_known_tones );
	into.add ( "analysis_loudness_leaves_out_the_quiet_parts", analysis_loudness_leaves_out_the_quiet_parts );
	into.add ( "analysis_bands_hold_the_level_of_a_tone", analysis_bands_hold_the_level_of_a_tone );
	into.add ( "analysis_strikes_are_found_where_they_fall", analysis_strikes_are_found_where_they_fall );
	into.add ( "analysis_listens_to_a_bus", analysis_listens_to_a_bus );

}