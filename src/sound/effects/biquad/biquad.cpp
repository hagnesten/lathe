#include "sound/effects/biquad/biquad.h"
#include "sound/mixing/levels/levels.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/trigonometry/trigonometry.h"
#include "stock/math/exponential/exponential.h"

void sound::biquad::design ( biquad_shape shape, double frequency, double q, double decibels, int32_t sample_rate ) {

	double rate = static_cast < double > ( sample_rate );
	double hertz = stock::clamp ( frequency, BIQUAD_LOWEST, rate * 0.49 );
	double angle = stock::tau * hertz / rate;
	double cosine = stock::cos ( angle );
	double sine = stock::sin ( angle );
	double alpha = sine / ( 2.0 * stock::max ( q, BIQUAD_Q_LEAST ) );
	double gain = stock::exp ( decibels * 0.5 * LEVELS_NEPERS_IN_DECIBEL );
	double root = stock::sqrt ( gain );
	double n0 = 1.0;
	double n1 = 0.0;
	double n2 = 0.0;
	double d0 = 1.0 + alpha;
	double d1 = -2.0 * cosine;
	double d2 = 1.0 - alpha;

	switch ( shape ) {

		case biquad_shape::LOW_PASS:

			n0 = ( 1.0 - cosine ) * 0.5;
			n1 = 1.0 - cosine;
			n2 = n0;

			break;

		case biquad_shape::HIGH_PASS:

			n0 = ( 1.0 + cosine ) * 0.5;
			n1 = -( 1.0 + cosine );
			n2 = n0;

			break;

		case biquad_shape::BAND_PASS:

			n0 = alpha;
			n1 = 0.0;
			n2 = -alpha;

			break;

		case biquad_shape::PEAK:

			n0 = 1.0 + alpha * gain;
			n1 = -2.0 * cosine;
			n2 = 1.0 - alpha * gain;
			d0 = 1.0 + alpha / gain;
			d2 = 1.0 - alpha / gain;

			break;

		case biquad_shape::LOW_SHELF:

			n0 = gain * ( ( gain + 1.0 ) - ( gain - 1.0 ) * cosine + 2.0 * root * alpha );
			n1 = 2.0 * gain * ( ( gain - 1.0 ) - ( gain + 1.0 ) * cosine );
			n2 = gain * ( ( gain + 1.0 ) - ( gain - 1.0 ) * cosine - 2.0 * root * alpha );
			d0 = ( gain + 1.0 ) + ( gain - 1.0 ) * cosine + 2.0 * root * alpha;
			d1 = -2.0 * ( ( gain - 1.0 ) + ( gain + 1.0 ) * cosine );
			d2 = ( gain + 1.0 ) + ( gain - 1.0 ) * cosine - 2.0 * root * alpha;

			break;

		case biquad_shape::HIGH_SHELF:

			n0 = gain * ( ( gain + 1.0 ) + ( gain - 1.0 ) * cosine + 2.0 * root * alpha );
			n1 = -2.0 * gain * ( ( gain - 1.0 ) + ( gain + 1.0 ) * cosine );
			n2 = gain * ( ( gain + 1.0 ) + ( gain - 1.0 ) * cosine - 2.0 * root * alpha );
			d0 = ( gain + 1.0 ) - ( gain - 1.0 ) * cosine + 2.0 * root * alpha;
			d1 = 2.0 * ( ( gain - 1.0 ) - ( gain + 1.0 ) * cosine );
			d2 = ( gain + 1.0 ) - ( gain - 1.0 ) * cosine - 2.0 * root * alpha;

			break;

	}

	b0 = n0 / d0;
	b1 = n1 / d0;
	b2 = n2 / d0;
	a1 = d1 / d0;
	a2 = d2 / d0;

}

void sound::biquad::reset ( ) {

	for ( int32_t c = 0; c < BIQUAD_CHANNELS_MOST; c++ ) {

		first [ c ] = 0.0;
		second [ c ] = 0.0;

	}

	fresh = true;

}

void sound::biquad::process ( float* const* planes, int32_t channels, int32_t frames ) {

	const double wanted [ BIQUAD_FACTORS ] = { b0, b1, b2, a1, a2 };
	double steps [ BIQUAD_FACTORS ] = { };
	bool gliding = false;

	for ( int32_t f = 0; f < BIQUAD_FACTORS; f++ ) {

		if ( !fresh && running [ f ] != wanted [ f ] ) {

			steps [ f ] = ( wanted [ f ] - running [ f ] ) / static_cast < double > ( frames );
			gliding = true;

		}

	}

	for ( int32_t c = 0; c < channels && c < BIQUAD_CHANNELS_MOST; c++ ) {

		float* plane = planes [ c ];
		double one = first [ c ];
		double two = second [ c ];

		if ( gliding ) {

			for ( int32_t i = 0; i < frames; i++ ) {

				double share = static_cast < double > ( i + 1 );
				double in = static_cast < double > ( plane [ i ] );
				double out = ( running [ 0 ] + steps [ 0 ] * share ) * in + one;

				one = ( running [ 1 ] + steps [ 1 ] * share ) * in - ( running [ 3 ] + steps [ 3 ] * share ) * out + two;
				two = ( running [ 2 ] + steps [ 2 ] * share ) * in - ( running [ 4 ] + steps [ 4 ] * share ) * out;
				plane [ i ] = static_cast < float > ( out );

			}

		} else {

			for ( int32_t i = 0; i < frames; i++ ) {

				double in = static_cast < double > ( plane [ i ] );
				double out = b0 * in + one;

				one = b1 * in - a1 * out + two;
				two = b2 * in - a2 * out;
				plane [ i ] = static_cast < float > ( out );

			}

		}

		first [ c ] = stock::abs ( one ) < 1e-30 ? 0.0 : one;
		second [ c ] = stock::abs ( two ) < 1e-30 ? 0.0 : two;

	}

	for ( int32_t f = 0; f < BIQUAD_FACTORS; f++ )
		running [ f ] = wanted [ f ];

	fresh = false;

}

double sound::biquad::response ( double frequency, int32_t sample_rate ) const {

	double angle = stock::tau * frequency / static_cast < double > ( sample_rate );
	double c1 = stock::cos ( angle );
	double s1 = stock::sin ( angle );
	double c2 = stock::cos ( 2.0 * angle );
	double s2 = stock::sin ( 2.0 * angle );
	double top_real = b0 + b1 * c1 + b2 * c2;
	double top_imaginary = -( b1 * s1 + b2 * s2 );
	double bottom_real = 1.0 + a1 * c1 + a2 * c2;
	double bottom_imaginary = -( a1 * s1 + a2 * s2 );

	return stock::sqrt ( ( top_real * top_real + top_imaginary * top_imaginary ) / ( bottom_real * bottom_real + bottom_imaginary * bottom_imaginary ) );

}