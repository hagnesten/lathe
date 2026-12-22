#include "tests/effects_tests/effects_tests.h"
#include "sound/analysis/loudness/loudness.h"
#include "tests/spectrum_tests/spectrum_tests.h"
#include "tests/sound_tools/sound_tools.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/trigonometry/trigonometry.h"
#include "stock/math/exponential/exponential.h"
#include "stock/memory/allocator/allocator.h"
#include "stock/strings/writer/writer.h"

double tests::effects_decibels ( double gain ) {

	return 20.0 * stock::log10 ( gain );

}

double tests::effects_sine_gain ( sound::biquad& filter, double frequency ) {

	sound_take signal ( 1, 9600 );
	float* plane = signal.planes [ 0 ];

	for ( int32_t i = 0; i < 9600; i++ )
		plane [ i ] = static_cast < float > ( 0.5 * stock::sin ( stock::tau * frequency * i / EFFECTS_TESTS_RATE ) );

	double before = 0.0;

	for ( int32_t i = 4800; i < 9600; i++ )
		before += static_cast < double > ( plane [ i ] ) * plane [ i ];

	filter.reset ( );

	for ( int32_t at = 0; at < 9600; at += 256 ) {

		float* part [ 1 ] = { plane + at };

		filter.process ( part, 1, stock::min ( 256, 9600 - at ) );

	}

	double after = 0.0;

	for ( int32_t i = 4800; i < 9600; i++ )
		after += static_cast < double > ( plane [ i ] ) * plane [ i ];

	return stock::sqrt ( after / before );

}

void tests::effects_filters_match_their_designed_response ( check& report ) {

	sound::biquad filter;
	const double sweep [ 6 ] = { 100.0, 500.0, 1000.0, 2000.0, 5000.0, 12000.0 };
	const sound::biquad_shape shapes [ 6 ] = { sound::biquad_shape::LOW_PASS, sound::biquad_shape::HIGH_PASS, sound::biquad_shape::BAND_PASS, sound::biquad_shape::PEAK, sound::biquad_shape::LOW_SHELF, sound::biquad_shape::HIGH_SHELF };
	const char* names [ 6 ] = { "low pass", "high pass", "band pass", "peak", "low shelf", "high shelf" };
	double worst = 0.0;

	for ( int32_t s = 0; s < 6; s++ ) {

		filter.design ( shapes [ s ], 1000.0, 0.7071067811865476, 6.0, EFFECTS_TESTS_RATE );

		for ( double hertz : sweep ) {

			double heard = effects_decibels ( effects_sine_gain ( filter, hertz ) );
			double wanted = effects_decibels ( filter.response ( hertz, EFFECTS_TESTS_RATE ) );
			double off = stock::abs ( heard - wanted );

			if ( off > worst )
				worst = off;

			if ( off > 0.02 ) {

				stock::writer said;

				said.add ( names [ s ] ).add ( " at " ).real ( hertz ).add ( " Hz measures " ).fixed ( heard, 3 ).add ( " dB against " ).fixed ( wanted, 3 ).add ( " dB designed" );
				report.expect ( false, said.get ( ) );

			}

		}

	}

	report.expect ( worst <= 0.02, "a sine sweep through each filter measures what its design says, within 0.02 dB" );

	filter.design ( sound::biquad_shape::LOW_PASS, 1000.0, 0.7071067811865476, 0.0, EFFECTS_TESTS_RATE );
	report.close ( effects_decibels ( filter.response ( 1000.0, EFFECTS_TESTS_RATE ) ), -3.0103, 0.001, "a low pass is 3 dB down at its frequency with a q of 0.707" );
	report.close ( effects_decibels ( filter.response ( 20.0, EFFECTS_TESTS_RATE ) ), 0.0, 0.001, "and passes the lows untouched" );
	report.expect ( effects_decibels ( filter.response ( 10000.0, EFFECTS_TESTS_RATE ) ) < -38.0, "and falls 12 dB an octave above it" );
	filter.design ( sound::biquad_shape::HIGH_PASS, 1000.0, 0.7071067811865476, 0.0, EFFECTS_TESTS_RATE );
	report.close ( effects_decibels ( filter.response ( 1000.0, EFFECTS_TESTS_RATE ) ), -3.0103, 0.001, "a high pass is 3 dB down at its frequency" );
	report.close ( effects_decibels ( filter.response ( 20000.0, EFFECTS_TESTS_RATE ) ), 0.0, 0.01, "and passes the highs" );
	filter.design ( sound::biquad_shape::BAND_PASS, 1000.0, 2.0, 0.0, EFFECTS_TESTS_RATE );
	report.close ( effects_decibels ( filter.response ( 1000.0, EFFECTS_TESTS_RATE ) ), 0.0, 0.001, "a band pass is at unity at its center" );
	filter.design ( sound::biquad_shape::PEAK, 2000.0, 1.0, -9.0, EFFECTS_TESTS_RATE );
	report.close ( effects_decibels ( filter.response ( 2000.0, EFFECTS_TESTS_RATE ) ), -9.0, 0.001, "a peak cuts by its gain at its center" );
	report.close ( effects_decibels ( filter.response ( 50.0, EFFECTS_TESTS_RATE ) ), 0.0, 0.01, "and leaves frequencies far from it alone" );
	filter.design ( sound::biquad_shape::LOW_SHELF, 300.0, 0.7071067811865476, 6.0, EFFECTS_TESTS_RATE );
	report.close ( effects_decibels ( filter.response ( 20.0, EFFECTS_TESTS_RATE ) ), 6.0, 0.05, "a low shelf lifts the lows by its gain" );
	report.close ( effects_decibels ( filter.response ( 300.0, EFFECTS_TESTS_RATE ) ), 3.0, 0.001, "is half its gain at its frequency" );
	report.close ( effects_decibels ( filter.response ( 15000.0, EFFECTS_TESTS_RATE ) ), 0.0, 0.05, "and leaves the highs" );
	filter.design ( sound::biquad_shape::HIGH_SHELF, 3000.0, 0.7071067811865476, -6.0, EFFECTS_TESTS_RATE );
	report.close ( effects_decibels ( filter.response ( 20000.0, EFFECTS_TESTS_RATE ) ), -6.0, 0.1, "a high shelf cuts the highs by its gain" );
	report.close ( effects_decibels ( filter.response ( 3000.0, EFFECTS_TESTS_RATE ) ), -3.0, 0.001, "is half its gain at its frequency" );

	sound_take impulse ( 1, 48000 );
	double sum = 0.0;

	filter.design ( sound::biquad_shape::LOW_PASS, 500.0, 0.7071067811865476, 0.0, EFFECTS_TESTS_RATE );
	filter.reset ( );
	impulse.planes [ 0 ] [ 0 ] = 1.0f;
	filter.process ( impulse.planes, 1, 48000 );

	for ( int32_t i = 0; i < 48000; i++ )
		sum += impulse.planes [ 0 ] [ i ];

	report.close ( sum, 1.0, 1e-5, "a low pass's impulse response adds up to its gain for a steady level, one" );

	sound_take ringing ( 1, 48000 );

	filter.design ( sound::biquad_shape::HIGH_PASS, 500.0, 0.7071067811865476, 0.0, EFFECTS_TESTS_RATE );
	filter.reset ( );
	ringing.planes [ 0 ] [ 0 ] = 1.0f;
	filter.process ( ringing.planes, 1, 48000 );
	sum = 0.0;

	for ( int32_t i = 0; i < 48000; i++ )
		sum += ringing.planes [ 0 ] [ i ];

	report.close ( sum, 0.0, 1e-5, "and a high pass's adds up to zero" );

}

void tests::effects_compressor_follows_its_curve_and_times ( check& report ) {

	sound::compressor squeeze;

	squeeze.shape ( -20.0, 4.0, 0.0, 0.0, 0.010, 0.100, EFFECTS_TESTS_RATE );
	report.close ( squeeze.curve ( -6.0 ), -10.5, 1e-9, "above its threshold a 4:1 compressor takes three quarters of what is over" );
	report.close ( squeeze.curve ( -30.0 ), 0.0, 0.0, "and below it, nothing" );
	squeeze.shape ( -20.0, 4.0, 6.0, 0.0, 0.010, 0.100, EFFECTS_TESTS_RATE );
	report.close ( squeeze.curve ( -20.0 ), -0.5625, 1e-9, "in a 6 dB knee the threshold itself is turned down 0.56 dB" );
	report.close ( squeeze.curve ( -23.0 ), 0.0, 1e-12, "the knee starts half its width below the threshold" );
	report.close ( squeeze.curve ( -17.0 ), -2.25, 1e-9, "and joins the straight line half its width above" );

	sound_take level ( 1, 48000 );
	double final_change = squeeze.curve ( effects_decibels ( 0.5 ) );

	for ( int32_t i = 0; i < 48000; i++ )
		level.planes [ 0 ] [ i ] = 0.5f;

	squeeze.reset ( );
	squeeze.process ( level.planes, nullptr, 1, 48000 );
	report.close ( effects_decibels ( level.planes [ 0 ] [ 479 ] / 0.5 ), final_change * ( 1.0 - stock::exp ( -1.0 ) ), 0.01, "after its attack time it has taken 63 percent of the change" );
	report.close ( effects_decibels ( level.planes [ 0 ] [ 47999 ] / 0.5 ), final_change, 0.001, "and settles on its curve" );
	report.close ( squeeze.deepest, final_change, 0.001, "the deepest cut is kept for meters" );

	sound_take quiet ( 1, 4800 );

	for ( int32_t i = 0; i < 4800; i++ )
		quiet.planes [ 0 ] [ i ] = 0.001f;

	squeeze.process ( quiet.planes, nullptr, 1, 4800 );
	report.close ( effects_decibels ( quiet.planes [ 0 ] [ 4799 ] / 0.001 ), final_change * stock::exp ( -1.0 ), 0.01, "after its release time a third of the cut is left" );

	sound_take ducked ( 2, 4800 );
	sound_take key ( 2, 4800 );

	squeeze.shape ( -30.0, 10.0, 0.0, 3.0, 0.001, 0.050, EFFECTS_TESTS_RATE );
	squeeze.reset ( );

	for ( int32_t i = 0; i < 4800; i++ ) {

		ducked.planes [ 0 ] [ i ] = 0.25f;
		ducked.planes [ 1 ] [ i ] = -0.25f;
		key.planes [ 1 ] [ i ] = 0.5f;

	}

	squeeze.process ( ducked.planes, key.planes, 2, 4800 );

	double cut = squeeze.curve ( effects_decibels ( 0.5 ) ) + 3.0;

	report.close ( effects_decibels ( ducked.planes [ 0 ] [ 4799 ] / 0.25 ), cut, 0.001, "a key signal on either channel turns both channels down, by its own level" );
	report.close ( ducked.planes [ 1 ] [ 4799 ], -ducked.planes [ 0 ] [ 4799 ], 0.0, "linked, by the same amount" );

}

void tests::effects_reverb_decays_at_its_size ( check& report ) {

	sound::reverb room;
	int32_t frames = EFFECTS_TESTS_RATE * 4;
	sound_take dry ( 1, frames );
	sound_take damped ( 1, frames );

	if ( !report.expect ( room.make ( EFFECTS_TESTS_RATE ), "a reverb is made" ) )
		return;

	room.shape ( 0.5, 0.0, 1.0, 0.0 );
	dry.planes [ 0 ] [ 0 ] = 1.0f;
	room.process ( dry.planes, 1, frames );

	stock::list < double > tail;

	tail.resize ( frames + 1 );
	tail [ frames ] = 0.0;

	for ( int32_t i = frames - 1; i >= 0; i-- )
		tail [ i ] = tail [ i + 1 ] + static_cast < double > ( dry.planes [ 0 ] [ i ] ) * dry.planes [ 0 ] [ i ];

	int32_t five = -1;
	int32_t twenty_five = -1;

	for ( int32_t i = 0; i < frames; i++ ) {

		double down = 10.0 * stock::log10 ( tail [ i ] / tail [ 0 ] );

		if ( five < 0 && down <= -5.0 )
			five = i;

		if ( twenty_five < 0 && down <= -25.0 )
			twenty_five = i;

	}

	double measured = twenty_five > five && five >= 0 ? 3.0 * static_cast < double > ( twenty_five - five ) / EFFECTS_TESTS_RATE : 0.0;
	double wanted = sound::reverb_decay ( 0.5 );
	stock::writer said;

	said.add ( "the impulse response dies away 60 dB in the time its size gives: " ).fixed ( measured, 3 ).add ( " s measured, " ).fixed ( wanted, 3 ).add ( " s wanted" );
	report.expect ( stock::abs ( measured - wanted ) < wanted * 0.08, said.get ( ) );

	room.reset ( );
	room.shape ( 0.5, 1.0, 1.0, 0.0 );
	damped.planes [ 0 ] [ 0 ] = 1.0f;
	room.process ( damped.planes, 1, frames );

	double bright [ 2 ] = { };
	double whole [ 2 ] = { };
	const sound_take* takes [ 2 ] = { &dry, &damped };

	for ( int32_t t = 0; t < 2; t++ ) {

		const float* h = takes [ t ]->planes [ 0 ];

		for ( int32_t i = 14400; i < 28800; i++ ) {

			double step = static_cast < double > ( h [ i ] ) - h [ i - 1 ];

			bright [ t ] += step * step;
			whole [ t ] += static_cast < double > ( h [ i ] ) * h [ i ];

		}

	}

	report.expect ( whole [ 1 ] > 0.0 && bright [ 1 ] / whole [ 1 ] < 0.25 * bright [ 0 ] / whole [ 0 ], "damping takes the highs out of the tail faster than the lows" );

	sound_take through ( 2, 4800 );
	sound_take same ( 2, 4800 );

	for ( int32_t i = 0; i < 4800; i++ ) {

		through.planes [ 0 ] [ i ] = static_cast < float > ( stock::sin ( i * 0.05 ) );
		through.planes [ 1 ] [ i ] = static_cast < float > ( stock::cos ( i * 0.07 ) );
		same.planes [ 0 ] [ i ] = through.planes [ 0 ] [ i ];
		same.planes [ 1 ] [ i ] = through.planes [ 1 ] [ i ];

	}

	room.reset ( );
	room.shape ( 1.0, 0.0, 0.0, 0.0 );
	room.process ( through.planes, 2, 4800 );

	bool kept = true;

	for ( int32_t c = 0; c < 2; c++ )
		for ( int32_t i = 0; i < 4800; i++ )
			kept = kept && through.planes [ c ] [ i ] == same.planes [ c ] [ i ];

	report.expect ( kept, "with no mix the sound passes through untouched" );

	sound_take loud ( 2, EFFECTS_TESTS_RATE * 10 );
	uint64_t seed = 12345;

	for ( int32_t i = 0; i < loud.frames; i++ ) {

		seed = seed * 6364136223846793005ull + 1442695040888963407ull;
		loud.planes [ 0 ] [ i ] = static_cast < float > ( static_cast < int64_t > ( seed >> 40 ) - 8388608 ) / 8388608.0f;
		loud.planes [ 1 ] [ i ] = loud.planes [ 0 ] [ i ];

	}

	room.reset ( );
	room.shape ( 1.0, 0.0, 1.0, 0.25 );
	room.process ( loud.planes, 2, loud.frames );

	float peak = loud.peak ( 0, loud.frames );

	report.expect ( peak < 40.0f && !stock::is_nan ( peak ), "the largest room fed ten seconds of full-scale noise stays bounded" );

}

void tests::effects_delay_repeats_at_its_time ( check& report ) {

	sound::delay echo;
	sound_take signal ( 2, 600 );

	if ( !report.expect ( echo.make ( 2, EFFECTS_TESTS_RATE ), "a delay is made" ) )
		return;

	echo.shape ( 100.0 / EFFECTS_TESTS_RATE, 0.5, 0.5 );
	echo.reset ( );
	signal.planes [ 0 ] [ 0 ] = 1.0f;
	signal.planes [ 1 ] [ 10 ] = 1.0f;
	echo.process ( signal.planes, 600 );
	report.close ( signal.planes [ 0 ] [ 0 ], 0.5, 1e-6, "the dry share passes at once" );
	report.close ( signal.planes [ 0 ] [ 100 ], 0.5, 1e-6, "the first repeat comes its time later" );
	report.close ( signal.planes [ 0 ] [ 200 ], 0.25, 1e-6, "and each one after is fed back at half" );
	report.close ( signal.planes [ 0 ] [ 300 ], 0.125, 1e-6, "and half again" );
	report.close ( signal.planes [ 0 ] [ 150 ] + signal.planes [ 0 ] [ 99 ] + signal.planes [ 0 ] [ 101 ], 0.0, 0.0, "with silence between" );
	report.close ( signal.planes [ 1 ] [ 110 ], 0.5, 1e-6, "each channel keeps its own line" );

	sound_take glide ( 1, 1024 );

	echo.make ( 1, EFFECTS_TESTS_RATE );
	echo.shape ( 100.0 / EFFECTS_TESTS_RATE, 0.0, 1.0 );
	echo.reset ( );

	for ( int32_t i = 0; i < 1024; i++ )
		glide.planes [ 0 ] [ i ] = static_cast < float > ( i );

	echo.process ( glide.planes, 512 );
	echo.shape ( 200.0 / EFFECTS_TESTS_RATE, 0.0, 1.0 );

	float* later [ 1 ] = { glide.planes [ 0 ] + 512 };

	echo.process ( later, 512 );

	bool smooth = true;

	for ( int32_t i = 513; i < 1024; i++ )
		smooth = smooth && glide.planes [ 0 ] [ i ] - glide.planes [ 0 ] [ i - 1 ] > 0.79f && glide.planes [ 0 ] [ i ] - glide.planes [ 0 ] [ i - 1 ] < 0.81f;

	report.expect ( smooth && glide.planes [ 0 ] [ 1023 ] == 823.0f, "a new time fades in over a block, without a jump" );

}

void tests::effects_chorus_swings_its_delay ( check& report ) {

	sound::chorus crowd;
	sound_take signal ( 2, 24000 );
	double turn = stock::tau * 1000.0 / EFFECTS_TESTS_RATE;
	double worst = 0.0;

	if ( !report.expect ( crowd.make ( 2, EFFECTS_TESTS_RATE ), "a chorus is made" ) )
		return;

	crowd.shape ( 2.0, 0.002, 0.01, 0.0, 1.0 );

	for ( int32_t i = 0; i < 24000; i++ )
		signal.planes [ 0 ] [ i ] = signal.planes [ 1 ] [ i ] = static_cast < float > ( 0.5 * stock::sin ( turn * i ) );

	for ( int32_t at = 0; at < 24000; at += 480 ) {

		float* part [ 2 ] = { signal.planes [ 0 ] + at, signal.planes [ 1 ] + at };

		crowd.process ( part, 480 );

	}

	for ( int32_t i = 1000; i < 24000; i++ ) {

		double swing = stock::tau * 2.0 * i / EFFECTS_TESTS_RATE;
		double left = 0.5 * stock::sin ( turn * ( i - 483.0 - 96.0 * stock::sin ( swing ) ) );
		double right = 0.5 * stock::sin ( turn * ( i - 483.0 - 96.0 * stock::cos ( swing ) ) );

		worst = stock::max ( worst, stock::max ( stock::abs ( left - static_cast < double > ( signal.planes [ 0 ] [ i ] ) ), stock::abs ( right - static_cast < double > ( signal.planes [ 1 ] [ i ] ) ) ) );

	}

	report.close ( worst, 0.0, 5e-4, "a tone comes back 10 ms late, 2 ms either way twice a second, the right side a quarter turn ahead" );

}

void tests::effects_distortion_bends_by_its_curve ( check& report ) {

	sound::distortion grit;
	sound_take level ( 1, 4800 );
	float* plane = level.planes [ 0 ];

	for ( int32_t i = 0; i < 4800; i++ )
		plane [ i ] = 0.5f;

	grit.shape ( 12.0, 20000.0, 0.0, 1.0, EFFECTS_TESTS_RATE );
	grit.process ( level.planes, 1, 4800 );
	report.close ( plane [ 4799 ], 0.893569, 1e-5, "0.5 driven by 12 dB is 1.99054, and bends to 0.89357" );

	sound_take tone ( 1, 9600 );
	sound_take plain ( 1, 9600 );
	double drive = 31.622776601683793;
	stock::writer said;

	for ( int32_t i = 0; i < 9600; i++ ) {

		double in = 0.5 * stock::sin ( stock::tau * 5000.0 * i / EFFECTS_TESTS_RATE );

		tone.planes [ 0 ] [ i ] = static_cast < float > ( in );
		plain.planes [ 0 ] [ i ] = static_cast < float > ( in * drive / stock::sqrt ( 1.0 + in * in * drive * drive ) );

	}

	grit.reset ( );
	grit.shape ( 30.0, 20000.0, 0.0, 1.0, EFFECTS_TESTS_RATE );
	grit.process ( tone.planes, 1, 9600 );

	double low = effects_decibels ( spectrum_tone_level ( tone.planes [ 0 ] + 4800, 4800, 3000.0 ) / spectrum_tone_level ( plain.planes [ 0 ] + 4800, 4800, 3000.0 ) );
	double high = effects_decibels ( spectrum_tone_level ( tone.planes [ 0 ] + 4800, 4800, 13000.0 ) / spectrum_tone_level ( plain.planes [ 0 ] + 4800, 4800, 13000.0 ) );

	said.add ( "the false tones a bent 5000 Hz folds down to are " ).fixed ( -low, 1 ).add ( " dB quieter at 3000 Hz and " ).fixed ( -high, 1 ).add ( " dB at 13000 Hz than the bare curve gives" );
	report.expect ( low < -18.0 && high < -6.0, said.get ( ) );

}

void tests::effects_pitch_runs_on_a_bus ( check& report ) {

	sound::effect_unit unit;
	sound_take tone ( 2, 24000 );

	if ( !report.expect ( sound::unit_make ( unit, sound::effect_kind::PITCH, 2, EFFECTS_TESTS_RATE ), "a pitch effect is made" ) )
		return;

	sound::unit_set ( unit, 0, 12.0f, 0 );

	for ( int32_t i = 0; i < 24000; i++ )
		tone.planes [ 0 ] [ i ] = tone.planes [ 1 ] [ i ] = static_cast < float > ( 0.5 * stock::sin ( stock::tau * 500.0 * i / EFFECTS_TESTS_RATE ) );

	for ( int32_t at = 0; at < 24000; at += 480 ) {

		float* part [ 2 ] = { tone.planes [ 0 ] + at, tone.planes [ 1 ] + at };

		sound::unit_run ( unit, part, nullptr, 480 );

	}

	double up = effects_decibels ( spectrum_tone_level ( tone.planes [ 1 ] + 14400, 9600, 1000.0 ) / 0.5 );
	double left = effects_decibels ( spectrum_tone_level ( tone.planes [ 1 ] + 14400, 9600, 500.0 ) / 0.5 );
	stock::writer said;

	said.add ( "12 semitones turn 500 Hz into 1000 Hz at " ).fixed ( up, 2 ).add ( " dB, with " ).fixed ( left, 1 ).add ( " dB left where it was" );
	report.expect ( stock::abs ( up ) < 0.6 && left < -50.0, said.get ( ) );

}

double tests::effects_room_decay ( double frequency, const float* decays ) {

	sound::effect_unit unit;
	float left [ 480 ];
	float right [ 480 ];
	float* planes [ 2 ] = { left, right };
	double early = 0.0;
	double late = 0.0;

	if ( !sound::unit_make ( unit, sound::effect_kind::ROOM, 2, EFFECTS_TESTS_RATE ) )
		return 0.0;

	for ( int32_t b = 0; b < 3; b++ )
		sound::unit_set ( unit, b, decays [ b ], 0 );

	for ( int32_t block = 0; block < 200; block++ ) {

		for ( int32_t i = 0; i < 480; i++ ) {

			double at = static_cast < double > ( block * 480 + i ) / EFFECTS_TESTS_RATE;
			double shape = at < 0.4 ? 0.5 - 0.5 * stock::cos ( 2.0 * stock::pi * at / 0.4 ) : 0.0;

			left [ i ] = static_cast < float > ( shape * stock::sin ( 2.0 * stock::pi * frequency * at ) );
			right [ i ] = left [ i ];

		}

		sound::unit_run ( unit, planes, nullptr, 480 );

		for ( int32_t i = 0; i < 480; i++ ) {

			double power = static_cast < double > ( left [ i ] * left [ i ] + right [ i ] * right [ i ] );

			early += block >= 50 && block < 80 ? power : 0.0;
			late += block >= 100 && block < 130 ? power : 0.0;

		}

	}

	return 60.0 * 0.5 / ( 10.0 * stock::log10 ( early / late ) );

}

void tests::effects_room_rings_by_band ( check& report ) {

	const float decays [ 3 ] = { 2.4f, 1.2f, 0.6f };

	report.close ( effects_room_decay ( 250.0, decays ), 2.4, 0.12, "the room effect rings for its low time at 250 Hz" );
	report.close ( effects_room_decay ( 1500.0, decays ), 1.2, 0.06, "for its middle time at 1500 Hz" );
	report.close ( effects_room_decay ( 8000.0, decays ), 0.6, 0.03, "and for its high time at 8 kHz" );

	sound::effect_unit unit;
	float left [ 480 ];
	float right [ 480 ];
	float* planes [ 2 ] = { left, right };
	uint32_t noise = 1;
	double before = 0.0;
	double after = 0.0;

	if ( !report.expect ( sound::unit_make ( unit, sound::effect_kind::ROOM, 2, EFFECTS_TESTS_RATE ), "a room is made" ) )
		return;

	for ( int32_t b = 0; b < 3; b++ )
		sound::unit_set ( unit, b, 1.0f, 0 );

	for ( int32_t block = 0; block < 600; block++ ) {

		for ( int32_t i = 0; i < 480; i++ ) {

			noise = noise * 1664525u + 1013904223u;
			left [ i ] = static_cast < float > ( static_cast < int32_t > ( noise ) ) * 1e-10f;
			right [ i ] = left [ i ];
			before += block >= 300 ? static_cast < double > ( left [ i ] ) * static_cast < double > ( left [ i ] ) : 0.0;

		}

		sound::unit_run ( unit, planes, nullptr, 480 );

		for ( int32_t i = 0; i < 480 && block >= 300; i++ )
			after += static_cast < double > ( left [ i ] ) * static_cast < double > ( left [ i ] );

	}

	report.close ( 10.0 * stock::log10 ( after / before ), -6.0, 1.0, "steady noise comes out as far below itself as the level says, 6 dB" );

}

void tests::effects_units_glide_and_give_fixed_samples ( check& report ) {

	sound::effect_unit unit;
	sound_take quiet ( 2, 256 );

	report.expect ( !sound::unit_make ( unit, sound::effect_kind::NONE, 2, EFFECTS_TESTS_RATE ), "an effect of no kind is refused" );
	report.expect ( sound::unit_make ( unit, sound::effect_kind::LOW_PASS, 2, EFFECTS_TESTS_RATE ) && unit.values [ 0 ] == 1000.0f, "an effect starts at its usual settings" );
	sound::unit_set ( unit, 0, 3000.0f, 512 );
	sound::unit_run ( unit, quiet.planes, nullptr, 256 );
	report.close ( unit.values [ 0 ], 2000.0, 1e-3, "a setting glides: halfway through its time it is halfway there" );
	sound::unit_run ( unit, quiet.planes, nullptr, 256 );
	report.expect ( unit.values [ 0 ] == 3000.0f && unit.left [ 0 ] == 0, "and lands exactly" );
	sound::unit_set ( unit, 0, 90000.0f, 0 );
	report.expect ( unit.values [ 0 ] == 22000.0f, "a setting past its range is held to it" );

	sound::effect_kind chain [ 5 ] = { sound::effect_kind::HIGH_PASS, sound::effect_kind::PEAK, sound::effect_kind::COMPRESSOR, sound::effect_kind::REVERB, sound::effect_kind::DELAY };
	sound::effect_unit units [ 5 ];
	sound_take noise ( 2, 8192 );
	uint64_t seed = 99;
	uint64_t hash = 14695981039346656037ull;

	for ( int32_t i = 0; i < noise.frames; i++ ) {

		seed = seed * 6364136223846793005ull + 1442695040888963407ull;
		noise.planes [ 0 ] [ i ] = static_cast < float > ( static_cast < int64_t > ( seed >> 40 ) - 8388608 ) / 16777216.0f;
		noise.planes [ 1 ] [ i ] = noise.planes [ 0 ] [ ( i * 7 ) % noise.frames ];

	}

	for ( int32_t u = 0; u < 5; u++ )
		sound::unit_make ( units [ u ], chain [ u ], 2, EFFECTS_TESTS_RATE );

	sound::unit_set ( units [ 1 ], 2, 9.0f, 0 );
	sound::unit_set ( units [ 2 ], 0, -30.0f, 0 );
	sound::unit_set ( units [ 4 ], 0, 20.0f, 0 );

	for ( int32_t at = 0; at < noise.frames; at += 256 ) {

		if ( at == 4096 ) {

			sound::unit_set ( units [ 0 ], 0, 800.0f, 1024 );
			sound::unit_set ( units [ 3 ], 0, 0.8f, 1024 );
			sound::unit_set ( units [ 4 ], 0, 35.0f, 1024 );

		}

		float* part [ 2 ] = { noise.planes [ 0 ] + at, noise.planes [ 1 ] + at };

		for ( int32_t u = 0; u < 5; u++ )
			sound::unit_run ( units [ u ], part, nullptr, 256 );

	}

	for ( int32_t c = 0; c < 2; c++ ) {

		for ( int32_t i = 0; i < noise.frames; i++ ) {

			hash ^= stock::float_bits ( noise.planes [ c ] [ i ] );
			hash *= 1099511628211ull;

		}

	}

	stock::writer said;

	said.add ( "a fixed input through every effect gives the same samples everywhere: hash " ).hex ( hash, 16 );
	report.expect ( hash == 0x7c73351545d8744cull, said.get ( ) );

}

void tests::effects_run_on_every_speaker ( check& report ) {

	sound_take taken ( 12, 480 );

	for ( int32_t k = 1; k < CATALOG_KINDS; k++ ) {

		sound::effect_unit unit;
		sound::effect_kind kind = static_cast < sound::effect_kind > ( k );
		float most [ 12 ] = { };
		bool fine = sound::unit_make ( unit, kind, 12, EFFECTS_TESTS_RATE );

		for ( int32_t block = 0; fine && block < 20; block++ ) {

			for ( int32_t c = 0; c < 12; c++ )
				for ( int32_t i = 0; i < 480; i++ )
					taken.planes [ c ] [ i ] = c == 11 ? 0.5f * static_cast < float > ( stock::sin ( stock::tau * 500.0 * ( block * 480 + i ) / EFFECTS_TESTS_RATE ) ) : 0.0f;

			sound::unit_run ( unit, taken.planes, taken.planes, 480 );

			for ( int32_t c = 0; c < 12; c++ )
				for ( int32_t i = 0; i < 480; i++ )
					most [ c ] = stock::is_finite ( taken.planes [ c ] [ i ] ) ? stock::max ( most [ c ], stock::abs ( taken.planes [ c ] [ i ] ) ) : 1000.0f;

		}

		report.expect ( fine && most [ 11 ] > 0.0f && most [ 11 ] < 4.0f && most [ 0 ] < 4.0f, stock::writer ( ).add ( sound::catalog_effects [ k ].name ).add ( " runs on the twelfth of twelve channels: " ).real ( most [ 11 ] ).take ( ).get ( ) );

	}

	report.expect ( sound::loudness_weight ( 3, 12 ) == 0.0 && sound::loudness_weight ( 4, 6 ) == 1.41 && sound::loudness_weight ( 4, 8 ) == 1.0 && sound::loudness_weight ( 6, 8 ) == 1.41 && sound::loudness_weight ( 8, 12 ) == 1.0, "loudness counts speakers at the sides 1.5 dB more and leaves out the low one" );

}

void tests::effects_tests ( suite& into ) {

	into.add ( "effects_filters_match_their_designed_response", effects_filters_match_their_designed_response );
	into.add ( "effects_compressor_follows_its_curve_and_times", effects_compressor_follows_its_curve_and_times );
	into.add ( "effects_reverb_decays_at_its_size", effects_reverb_decays_at_its_size );
	into.add ( "effects_delay_repeats_at_its_time", effects_delay_repeats_at_its_time );
	into.add ( "effects_chorus_swings_its_delay", effects_chorus_swings_its_delay );
	into.add ( "effects_distortion_bends_by_its_curve", effects_distortion_bends_by_its_curve );
	into.add ( "effects_pitch_runs_on_a_bus", effects_pitch_runs_on_a_bus );
	into.add ( "effects_run_on_every_speaker", effects_run_on_every_speaker );
	into.add ( "effects_room_rings_by_band", effects_room_rings_by_band );
	into.add ( "effects_units_glide_and_give_fixed_samples", effects_units_glide_and_give_fixed_samples );

}