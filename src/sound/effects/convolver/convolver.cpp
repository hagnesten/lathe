#include "sound/effects/convolver/convolver.h"
#include "sound/mixing/resampler/resampler.h"
#include "stock/essentials/basics/basics.h"
#include "stock/math/scalar/scalar.h"

bool sound::convolver::make ( const clip& response, int32_t channel_count, int32_t rate ) {

	stock::list < float > samples;
	int32_t length = 0;

	if ( channel_count < 1 || channel_count > CONVOLVER_CHANNELS_MOST || !convolver_fit ( response, rate, samples, length ) )
		return false;

	channels = channel_count;
	sample_rate = rate;
	response_channels = stock::min ( response.channels, channel_count );
	parts = ( length + CONVOLVER_PART - 1 ) / CONVOLVER_PART;

	if ( !fourier_prepare ( plan, CONVOLVER_PART * 2 ) || !before.make ( channels, static_cast < int32_t > ( CONVOLVER_BEFORE_SECONDS_MOST * rate ) + 4 ) )
		return false;

	head.resize ( response_channels * CONVOLVER_PART );
	response_real.resize ( response_channels * parts * CONVOLVER_BINS );
	response_imaginary.resize ( response_channels * parts * CONVOLVER_BINS );
	heard_real.resize ( channels * parts * CONVOLVER_BINS );
	heard_imaginary.resize ( channels * parts * CONVOLVER_BINS );
	recent.resize ( channels * CONVOLVER_PART * 2 );
	tail.resize ( channels * CONVOLVER_PART );
	sum_real.resize ( CONVOLVER_BINS );
	sum_imaginary.resize ( CONVOLVER_BINS );
	block.resize ( CONVOLVER_PART * 2 );
	take_response ( samples, length );
	reset ( );

	return true;

}

void sound::convolver::take_response ( const stock::list < float >& samples, int32_t length ) {

	for ( int32_t c = 0; c < response_channels; c++ ) {

		const float* from = samples.data ( ) + c * length;

		for ( int32_t i = 0; i < CONVOLVER_PART; i++ )
			head [ c * CONVOLVER_PART + i ] = i < length ? from [ i ] : 0.0f;

		for ( int32_t p = 0; p < parts; p++ ) {

			int32_t place = ( c * parts + p ) * CONVOLVER_BINS;

			for ( int32_t i = 0; i < CONVOLVER_PART * 2; i++ )
				block [ i ] = i < CONVOLVER_PART && p * CONVOLVER_PART + i < length ? from [ p * CONVOLVER_PART + i ] : 0.0f;

			fourier_forward ( plan, block.data ( ), response_real.data ( ) + place, response_imaginary.data ( ) + place );

		}

	}

}

void sound::convolver::reset ( ) {

	for ( float& each : recent )
		each = 0.0f;

	for ( float& each : tail )
		each = 0.0f;

	before.reset ( );
	filled = 0;
	known = 0;
	fresh = true;

}

void sound::convolver::shape ( double mix, double level, double seconds ) {

	wet = static_cast < float > ( stock::clamp ( mix, 0.0, 1.0 ) * level );
	dry = static_cast < float > ( 1.0 - stock::clamp ( mix, 0.0, 1.0 ) );
	wait = stock::clamp ( seconds, 0.0, CONVOLVER_BEFORE_SECONDS_MOST ) * sample_rate;

}

void sound::convolver::process ( float* const* planes, int32_t frames ) {

	if ( channels == 0 )
		return;

	if ( fresh ) {

		wet_before = wet;
		dry_before = dry;
		fresh = false;

	}

	float share = 1.0f / static_cast < float > ( frames );

	for ( int32_t at = 0; at < frames; ) {

		int32_t count = stock::min ( frames - at, CONVOLVER_PART - filled );

		for ( int32_t i = 0; i < count; i++ ) {

			for ( int32_t c = 0; c < channels; c++ ) {

				before.write ( c, planes [ c ] [ at + i ] );
				recent [ c * CONVOLVER_PART * 2 + CONVOLVER_PART + filled + i ] = before.tap ( c, wait );

			}

			before.step ( );

		}

		for ( int32_t c = 0; c < channels; c++ ) {

			const float* taps = head.data ( ) + stock::min ( c, response_channels - 1 ) * CONVOLVER_PART;
			const float* in = recent.data ( ) + c * CONVOLVER_PART * 2 + CONVOLVER_PART + filled;
			float* out = tail.data ( ) + c * CONVOLVER_PART + filled;

			for ( int32_t k = 0; k < CONVOLVER_PART; k++ )
				for ( int32_t i = 0; i < count; i++ )
					out [ i ] += taps [ k ] * in [ i - k ];

			for ( int32_t i = 0; i < count; i++ ) {

				float along = static_cast < float > ( at + i + 1 ) * share;
				float& value = planes [ c ] [ at + i ];

				value = value * ( dry_before + ( dry - dry_before ) * along ) + out [ i ] * ( wet_before + ( wet - wet_before ) * along );

			}

		}

		at += count;
		filled += count;

		if ( filled == CONVOLVER_PART )
			turn ( );

	}

	wet_before = wet;
	dry_before = dry;

}

void sound::convolver::turn ( ) {

	newest = ( newest + 1 ) % parts;
	known = stock::min ( known + 1, parts );
	filled = 0;

	for ( int32_t c = 0; c < channels; c++ ) {

		float* in = recent.data ( ) + c * CONVOLVER_PART * 2;
		float* out = tail.data ( ) + c * CONVOLVER_PART;
		int32_t place = ( c * parts + newest ) * CONVOLVER_BINS;
		int32_t response = stock::min ( c, response_channels - 1 ) * parts;

		fourier_forward ( plan, in, heard_real.data ( ) + place, heard_imaginary.data ( ) + place );

		for ( int32_t i = 0; i < CONVOLVER_BINS; i++ ) {

			sum_real [ i ] = 0.0f;
			sum_imaginary [ i ] = 0.0f;

		}

		for ( int32_t p = 1; p < parts && p <= known; p++ ) {

			int32_t from = ( c * parts + ( newest - p + 1 + parts ) % parts ) * CONVOLVER_BINS;
			const float* a_real = heard_real.data ( ) + from;
			const float* a_imaginary = heard_imaginary.data ( ) + from;
			const float* b_real = response_real.data ( ) + ( response + p ) * CONVOLVER_BINS;
			const float* b_imaginary = response_imaginary.data ( ) + ( response + p ) * CONVOLVER_BINS;
			float* to_real = sum_real.data ( );
			float* to_imaginary = sum_imaginary.data ( );

			for ( int32_t i = 0; i < CONVOLVER_BINS; i++ ) {

				to_real [ i ] += a_real [ i ] * b_real [ i ] - a_imaginary [ i ] * b_imaginary [ i ];
				to_imaginary [ i ] += a_real [ i ] * b_imaginary [ i ] + a_imaginary [ i ] * b_real [ i ];

			}

		}

		fourier_back ( plan, sum_real.data ( ), sum_imaginary.data ( ), block.data ( ) );

		for ( int32_t i = 0; i < CONVOLVER_PART; i++ ) {

			out [ i ] = block [ CONVOLVER_PART + i ];
			in [ i ] = in [ CONVOLVER_PART + i ];

		}

	}

}

bool sound::convolver_fit ( const clip& response, int32_t rate, stock::list < float >& samples, int32_t& length ) {

	if ( response.frames < 1 || response.channels < 1 || response.sample_rate < 1 || rate < 8000 )
		return false;

	int32_t used = stock::min ( response.channels, CONVOLVER_CHANNELS_MOST );
	int32_t taken = static_cast < int32_t > ( stock::min ( static_cast < int64_t > ( response.frames ), static_cast < int64_t > ( response.sample_rate ) * CONVOLVER_SECONDS_MOST ) );
	uint64_t step = resampler_step ( response.sample_rate, rate, 1.0 );
	stock::list < float > padded;
	double most = 0.0;

	resampler_prepare ( );
	length = static_cast < int32_t > ( static_cast < int64_t > ( taken ) * rate / response.sample_rate );

	if ( length < 1 )
		return false;

	samples.resize ( used * length );
	padded.resize ( taken + RESAMPLER_TAPS * 2 );

	for ( float& each : padded )
		each = 0.0f;

	for ( int32_t c = 0; c < used; c++ ) {

		float* out = samples.data ( ) + c * length;
		const float* in = padded.data ( );
		double energy = 0.0;

		for ( int32_t i = 0; i < taken; i++ )
			padded [ RESAMPLER_BEFORE + i ] = response.plane ( c ) [ i ];

		if ( step == RESAMPLER_UNIT )
			stock::bytes_copy ( out, in + RESAMPLER_BEFORE, length * static_cast < int64_t > ( sizeof ( float ) ) );
		else
			resample_sinc ( &in, &out, 1, length, static_cast < uint64_t > ( RESAMPLER_BEFORE ) << 32, step );

		for ( int32_t i = 0; i < length; i++ )
			energy += static_cast < double > ( out [ i ] ) * out [ i ];

		most = stock::max ( most, energy );

	}

	if ( !( most > 0.0 ) )
		return false;

	float scale = static_cast < float > ( 1.0 / stock::sqrt ( most ) );

	for ( float& each : samples )
		each *= scale;

	return true;

}