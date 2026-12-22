#include "tests/spectrum_tests/spectrum_tests.h"
#include "tests/effects_tests/effects_tests.h"
#include "tests/sound_tools/sound_tools.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/trigonometry/trigonometry.h"
#include "stock/math/inverse_trigonometry/inverse_trigonometry.h"
#include "stock/strings/writer/writer.h"

double tests::spectrum_tone_level ( const float* plane, int32_t frames, double hertz ) {

	double real = 0.0;
	double imaginary = 0.0;
	double weight = 0.0;

	for ( int32_t i = 0; i < frames; i++ ) {

		double window = 0.5 - 0.5 * stock::cos ( stock::tau * i / frames );
		double angle = stock::tau * hertz * i / SPECTRUM_TESTS_RATE;

		real += window * static_cast < double > ( plane [ i ] ) * stock::cos ( angle );
		imaginary += window * static_cast < double > ( plane [ i ] ) * stock::sin ( angle );
		weight += window;

	}

	return 2.0 * stock::sqrt ( real * real + imaginary * imaginary ) / weight;

}

double tests::spectrum_tone_hertz ( const float* plane, int32_t frames, double near ) {

	double turns [ 2 ] = { };
	int32_t half = frames / 2;

	for ( int32_t part = 0; part < 2; part++ ) {

		double real = 0.0;
		double imaginary = 0.0;

		for ( int32_t i = 0; i < half; i++ ) {

			double window = 0.5 - 0.5 * stock::cos ( stock::tau * i / half );
			double angle = stock::tau * near * ( part * half + i ) / SPECTRUM_TESTS_RATE;

			real += window * static_cast < double > ( plane [ part * half + i ] ) * stock::cos ( angle );
			imaginary -= window * static_cast < double > ( plane [ part * half + i ] ) * stock::sin ( angle );

		}

		turns [ part ] = stock::atan2 ( imaginary, real );

	}

	return near + stock::remainder ( turns [ 1 ] - turns [ 0 ], stock::tau ) / stock::tau * SPECTRUM_TESTS_RATE / half;

}

void tests::spectrum_matches_the_sum_it_stands_for ( check& report ) {

	sound::fourier plan;
	const int32_t sizes [ 3 ] = { 8, 32, 256 };

	report.expect ( !sound::fourier_prepare ( plan, 48 ) && !sound::fourier_prepare ( plan, 4 ), "only powers of two from 8 up are taken" );

	for ( int32_t size : sizes ) {

		float block [ 256 ] = { };
		float real [ 129 ] = { };
		float imaginary [ 129 ] = { };
		double worst = 0.0;
		uint32_t seed = 7;

		sound::fourier_prepare ( plan, size );

		for ( int32_t i = 0; i < size; i++ ) {

			seed = seed * 1664525u + 1013904223u;
			block [ i ] = static_cast < float > ( static_cast < int32_t > ( seed >> 8 ) - 8388608 ) / 8388608.0f;

		}

		sound::fourier_forward ( plan, block, real, imaginary );

		for ( int32_t k = 0; k <= size / 2; k++ ) {

			double sum_real = 0.0;
			double sum_imaginary = 0.0;

			for ( int32_t i = 0; i < size; i++ ) {

				double angle = stock::tau * k * i / size;

				sum_real += static_cast < double > ( block [ i ] ) * stock::cos ( angle );
				sum_imaginary -= static_cast < double > ( block [ i ] ) * stock::sin ( angle );

			}

			worst = stock::max ( worst, stock::max ( stock::abs ( sum_real - static_cast < double > ( real [ k ] ) ), stock::abs ( sum_imaginary - static_cast < double > ( imaginary [ k ] ) ) ) );

		}

		report.close ( worst, 0.0, 2e-5, stock::writer ( ).number ( size ).add ( " samples: every bin is the sum it stands for" ).take ( ).get ( ) );

	}

}

void tests::spectrum_goes_there_and_back ( check& report ) {

	sound::fourier plan;
	sound_take signal ( 3, 8192 );
	sound_take spectrum ( 2, 4097 );
	double worst = 0.0;
	uint32_t seed = 3;

	sound::fourier_prepare ( plan, 8192 );

	for ( int32_t i = 0; i < 8192; i++ ) {

		seed = seed * 1664525u + 1013904223u;
		signal.planes [ 0 ] [ i ] = static_cast < float > ( static_cast < int32_t > ( seed >> 8 ) - 8388608 ) / 8388608.0f;

	}

	sound::fourier_forward ( plan, signal.planes [ 0 ], spectrum.planes [ 0 ], spectrum.planes [ 1 ] );
	sound::fourier_back ( plan, spectrum.planes [ 0 ], spectrum.planes [ 1 ], signal.planes [ 1 ] );

	for ( int32_t i = 0; i < 8192; i++ )
		worst = stock::max ( worst, stock::abs ( static_cast < double > ( signal.planes [ 1 ] [ i ] - signal.planes [ 0 ] [ i ] ) ) );

	report.close ( worst, 0.0, 2e-6, "8192 samples come back as they went" );

}

void tests::spectrum_shifter_moves_pitch_alone ( check& report ) {

	const double steps [ 5 ] = { 12.0, 7.0, 3.0, -5.0, -12.0 };
	const double ratios [ 5 ] = { 2.0, 1.4983070768766815, 1.189207115002721, 0.7491535384383408, 0.5 };

	for ( int32_t s = 0; s < 5; s++ ) {

		sound::shifter unit;
		sound_take signal ( 1, 48000 );
		float* plane = signal.planes [ 0 ];

		if ( !report.expect ( unit.make ( 1, SPECTRUM_TESTS_RATE ), "a pitch shifter is made" ) )
			return;

		for ( int32_t i = 0; i < 48000; i++ )
			plane [ i ] = static_cast < float > ( 0.4 * stock::sin ( stock::tau * 440.0 * i / SPECTRUM_TESTS_RATE ) + 0.2 * stock::sin ( stock::tau * 1330.0 * i / SPECTRUM_TESTS_RATE ) );

		unit.shape ( steps [ s ] );

		for ( int32_t at = 0; at < 48000; at += 375 ) {

			float* part [ 1 ] = { plane + at };

			unit.process ( part, 375 );

		}

		double low = 440.0 * ratios [ s ];
		double high = 1330.0 * ratios [ s ];
		double heard = spectrum_tone_hertz ( plane + 24000, 9600, low );
		double level_low = effects_decibels ( spectrum_tone_level ( plane + 24000, 9600, low ) / 0.4 );
		double level_high = effects_decibels ( spectrum_tone_level ( plane + 24000, 9600, high ) / 0.2 );
		stock::writer said;

		said.add ( "by " ).fixed ( steps [ s ], 0 ).add ( " semitones 440 Hz becomes " ).fixed ( heard, 3 ).add ( " Hz, " ).fixed ( level_low, 2 ).add ( " and " ).fixed ( level_high, 2 ).add ( " dB from the tones that went in" );
		report.expect ( stock::abs ( heard - low ) < low * 0.0003 && stock::abs ( level_low ) < 0.6 && stock::abs ( level_high ) < 0.6, said.get ( ) );

	}

}

void tests::spectrum_shifter_keeps_sides_and_passes_untouched ( check& report ) {

	sound::shifter unit;
	sound_take signal ( 2, 24000 );
	sound_take kept ( 2, 24000 );
	double worst = 0.0;

	unit.make ( 2, SPECTRUM_TESTS_RATE );

	for ( int32_t i = 0; i < 24000; i++ ) {

		signal.planes [ 0 ] [ i ] = static_cast < float > ( 0.5 * stock::sin ( stock::tau * 620.0 * i / SPECTRUM_TESTS_RATE ) );
		signal.planes [ 1 ] [ i ] = -0.5f * signal.planes [ 0 ] [ i ];
		kept.planes [ 0 ] [ i ] = signal.planes [ 0 ] [ i ];

	}

	unit.shape ( 0.0 );
	unit.process ( signal.planes, 12000 );

	for ( int32_t i = unit.latency ( ) * 2; i < 12000; i++ )
		worst = stock::max ( worst, stock::abs ( static_cast < double > ( signal.planes [ 0 ] [ i ] - kept.planes [ 0 ] [ i - unit.latency ( ) ] ) ) );

	report.close ( worst, 0.0, 1e-4, "at 0 semitones a sound comes out as it went in, one block later" );
	unit.shape ( 4.0 );

	float* later [ 2 ] = { signal.planes [ 0 ] + 12000, signal.planes [ 1 ] + 12000 };

	unit.process ( later, 12000 );
	worst = 0.0;

	for ( int32_t i = 0; i < 12000; i++ )
		worst = stock::max ( worst, stock::abs ( static_cast < double > ( later [ 1 ] [ i ] + 0.5f * later [ 0 ] [ i ] ) ) );

	report.close ( worst, 0.0, 1e-4, "and shifted, two sides that were opposite stay exactly opposite" );

}

void tests::spectrum_tests ( suite& into ) {

	into.add ( "spectrum_matches_the_sum_it_stands_for", spectrum_matches_the_sum_it_stands_for );
	into.add ( "spectrum_goes_there_and_back", spectrum_goes_there_and_back );
	into.add ( "spectrum_shifter_moves_pitch_alone", spectrum_shifter_moves_pitch_alone );
	into.add ( "spectrum_shifter_keeps_sides_and_passes_untouched", spectrum_shifter_keeps_sides_and_passes_untouched );

}