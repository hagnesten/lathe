#include "tests/convolver_tests/convolver_tests.h"
#include "tests/hearing_tests/hearing_tests.h"
#include "tests/sound_tools/sound_tools.h"
#include "play/hearing/hearing.h"
#include "sound/formats/wav/wav.h"
#include "os/files/files/files.h"
#include "os/files/folders/folders.h"
#include "stock/math/exponential/exponential.h"
#include "stock/math/scalar/scalar.h"
#include "stock/numbers/random/random.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

void tests::convolver_sums_every_echo ( check& report ) {

	const int32_t length = 1700;
	const int32_t frames = 5000;
	sound::convolver place;
	sound::clip response;
	sound_take signal ( 2, frames );
	stock::list < float > before;
	stock::random_state chance = stock::random_seeded ( 4 );
	double energy [ 2 ] = { };
	double worst = 0.0;

	response.make ( 2, CONVOLVER_TESTS_RATE, length );
	before.resize ( frames * 2 );

	for ( int32_t c = 0; c < 2; c++ ) {

		for ( int32_t i = 0; i < length; i++ ) {

			response.plane ( c ) [ i ] = stock::random_between ( chance, -1.0f, 1.0f ) * static_cast < float > ( stock::exp ( -i / 500.0 ) );
			energy [ c ] += static_cast < double > ( response.plane ( c ) [ i ] ) * response.plane ( c ) [ i ];

		}

		for ( int32_t i = 0; i < frames; i++ ) {

			signal.planes [ c ] [ i ] = stock::random_between ( chance, -0.5f, 0.5f );
			before [ c * frames + i ] = signal.planes [ c ] [ i ];

		}

	}

	if ( !report.expect ( place.make ( response, 2, CONVOLVER_TESTS_RATE ), "a recording is taken" ) )
		return;

	place.shape ( 1.0, 1.0, 0.0 );

	for ( int32_t at = 0; at < frames; ) {

		int32_t count = stock::min ( 1 + at % 701, frames - at );
		float* parts [ 2 ] = { signal.planes [ 0 ] + at, signal.planes [ 1 ] + at };

		place.process ( parts, count );
		at += count;

	}

	double scale = 1.0 / stock::sqrt ( stock::max ( energy [ 0 ], energy [ 1 ] ) );

	for ( int32_t c = 0; c < 2; c++ ) {

		for ( int32_t i = 0; i < frames; i++ ) {

			double wanted = 0.0;

			for ( int32_t k = 0; k < length && k <= i; k++ )
				wanted += static_cast < double > ( response.plane ( c ) [ k ] ) * before [ c * frames + i - k ];

			worst = stock::max ( worst, stock::abs ( wanted * scale - signal.planes [ c ] [ i ] ) );

		}

	}

	stock::writer said;

	said.add ( "blocks of every size give the sum over all 1700 taps with no delay, off by at most " ).fixed ( worst * 1e6, 2 ).add ( " millionths" );
	report.expect ( worst < 5e-6, said.get ( ) );

}

void tests::convolver_fits_the_recording_to_the_mixer ( check& report ) {

	const int32_t frames = 6000;
	sound::convolver place;
	sound::clip response;
	sound_take signal ( 2, frames );
	int32_t loudest = 0;
	double energy = 0.0;

	response.make ( 1, CONVOLVER_TESTS_RATE / 2, 2000 );
	report.expect ( !place.make ( response, 2, CONVOLVER_TESTS_RATE ), "a silent recording is refused" );
	response.plane ( 0 ) [ 1000 ] = 0.01f;

	if ( !report.expect ( place.make ( response, 2, CONVOLVER_TESTS_RATE ), "one channel at half the rate is taken" ) )
		return;

	signal.planes [ 1 ] [ 0 ] = 1.0f;
	place.shape ( 1.0, 0.5, 0.01 );
	place.process ( signal.planes, frames );

	for ( int32_t i = 0; i < frames; i++ ) {

		if ( stock::abs ( signal.planes [ 1 ] [ i ] ) > stock::abs ( signal.planes [ 1 ] [ loudest ] ) )
			loudest = i;

		energy += static_cast < double > ( signal.planes [ 1 ] [ i ] ) * signal.planes [ 1 ] [ i ];

	}

	report.same ( loudest, 2480, "a click 1000 frames into it is 2000 frames in at twice the rate, and 480 later with 10 ms before the echo" );
	report.close ( energy, 0.25, 1e-4, "however quiet the recording, the echo has the energy of what goes in, here at half the level" );
	report.expect ( signal.planes [ 0 ] [ 2480 ] == 0.0f, "one channel in the recording serves both sides, each on its own" );
	place.reset ( );
	place.shape ( 0.0, 1.0, 0.0 );
	signal.planes [ 0 ] [ 5 ] = 0.7f;
	place.process ( signal.planes, frames );
	report.expect ( signal.planes [ 0 ] [ 5 ] == 0.7f, "with no mix the sound passes as it was" );

}

void tests::convolver_plays_through_a_file_from_the_mixer ( check& report ) {

	stock::text root;

	if ( !report.expect ( os::folder_temp_make ( "lathe-convolver", root ) == os::file_error::NONE, "a temporary folder is made" ) )
		return;

	stock::text file = stock::path_join ( root, "game.mixer" );
	sound::clip hall;
	sound::clip click;
	stock::list < uint8_t > bytes;
	stock::list < float > frames;
	play::hearing_state state;

	hall.make ( 1, HEARING_RATE, 3001 );
	hall.plane ( 0 ) [ 1000 ] = 0.4f;
	hall.plane ( 0 ) [ 3000 ] = 0.3f;
	click.make ( 1, HEARING_RATE, 1000 );
	click.plane ( 0 ) [ 500 ] = 0.5f;
	sound::wav_write ( hall, sound::wav_kind::FLOAT_32, bytes );
	os::file_replace ( stock::path_join ( root, "hall.wav" ), bytes.data ( ), bytes.count ( ) );
	bytes.clear ( );
	sound::wav_write ( click, sound::wav_kind::FLOAT_32, bytes );
	os::file_replace ( stock::path_join ( root, "click.wav" ), bytes.data ( ), bytes.count ( ) );
	hearing_write ( file, "lathe mixer 1\nbus hall\neffect hall convolution file \"hall.wav\"\n" );
	state.root = root;
	state.mixer_file = file;
	play::hearing_start ( state, false );
	report.expect ( state.mixer_problem.empty ( ) && sound::desk_text ( state.desk ).find ( "effect hall convolution file \"hall.wav\"\n" ) > 0, "the mixer file names the recording, and it is written back" );
	play::hearing_play ( state, "click.wav", "hall", 1.0f, 1.0f );
	frames.resize ( HEARING_TESTS_FRAMES * 2 );

	int32_t start = 500 + state.mixer.latency ( );

	state.mixer.mix ( frames.data ( ), HEARING_TESTS_FRAMES );
	report.close ( frames [ ( start + 1000 ) * 2 ], 0.5 * 0.70710678 * 0.8, 1e-5, "a click comes back 1000 frames later at four fifths" );
	report.close ( frames [ ( start + 3000 ) * 2 ], 0.5 * 0.70710678 * 0.6, 1e-5, "and 3000 frames later at three fifths, as recorded" );
	report.close ( frames [ start * 2 ] + frames [ ( start + 2000 ) * 2 ], 0.0, 1e-6, "with nothing else" );

	sound::effect_unit* before = state.rig.buses [ 1 ].effects [ 0 ].unit;

	state.desk.buses [ 1 ].effects [ 0 ].values [ 1 ] = -6.0f;
	play::hearing_mixer_apply ( state, 0 );
	report.expect ( state.rig.buses [ 1 ].effects [ 0 ].unit == before, "a new level keeps the echo ringing" );
	state.desk.buses [ 1 ].effects [ 0 ].file = stock::text ( "none.wav" );
	play::hearing_mixer_apply ( state, 0 );
	report.expect ( state.rig.buses [ 1 ].effects [ 0 ].unit != before && state.problem.find ( "none.wav" ) > 0, "another file starts over, and one that is missing is named" );
	play::hearing_play ( state, "click.wav", "hall", 1.0f, 1.0f );
	state.mixer.mix ( frames.data ( ), HEARING_TESTS_FRAMES );
	report.close ( frames [ start * 2 ], 0.5 * 0.70710678, 1e-5, "without a recording the sound passes as it is" );
	play::hearing_stop ( state );
	os::folder_remove_tree ( root );

}

void tests::convolver_tests ( suite& into ) {

	into.add ( "convolver_sums_every_echo", convolver_sums_every_echo );
	into.add ( "convolver_fits_the_recording_to_the_mixer", convolver_fits_the_recording_to_the_mixer );
	into.add ( "convolver_plays_through_a_file_from_the_mixer", convolver_plays_through_a_file_from_the_mixer );

}