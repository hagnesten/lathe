#include "sound/mixing/resampler/resampler.h"
#include "sound/mixing/levels/levels.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/trigonometry/trigonometry.h"
#include "stock/containers/list/list.h"
#include "stock/memory/bytes/bytes.h"

constinit sound::resampler_bank sound::resampler_shared;

double sound::resampler_bessel ( double value ) {

	double half = value * 0.5;
	double term = 1.0;
	double sum = 1.0;

	for ( int32_t k = 1; k < 64; k++ ) {

		term *= ( half / k ) * ( half / k );
		sum += term;

		if ( term < sum * 1e-17 )
			break;

	}

	return sum;

}

double sound::resampler_tap ( double distance, double cutoff ) {

	double span = static_cast < double > ( RESAMPLER_AFTER );
	double place = distance / span;

	if ( place <= -1.0 || place >= 1.0 )
		return 0.0;

	double window = resampler_bessel ( RESAMPLER_KAISER_BETA * stock::sqrt ( 1.0 - place * place ) ) / resampler_bessel ( RESAMPLER_KAISER_BETA );
	double angle = stock::pi * cutoff * distance;
	double sinc = stock::abs ( angle ) < 1e-12 ? 1.0 : stock::sin ( angle ) / angle;

	return cutoff * sinc * window;

}

void sound::resampler_prepare ( ) {

	if ( resampler_shared.ready.load ( ) != 0 )
		return;

	stock::spin_hold hold ( resampler_shared.building );

	if ( resampler_shared.ready.load ( ) != 0 )
		return;

	const double stretch [ RESAMPLER_LEVELS ] = { 1.0, 1.125, 1.25, 1.5, 2.0, 2.5, 3.0, 4.0 };
	double taps [ RESAMPLER_TAPS ];

	for ( int32_t level = 0; level < RESAMPLER_LEVELS; level++ ) {

		double cutoff = RESAMPLER_CUTOFF / stretch [ level ];
		float* kernel = resampler_shared.kernels [ level ];
		float* slope = resampler_shared.slopes [ level ];

		resampler_shared.steps [ level ] = static_cast < uint64_t > ( stretch [ level ] * static_cast < double > ( RESAMPLER_UNIT ) );

		for ( int32_t phase = 0; phase <= RESAMPLER_PHASES; phase++ ) {

			double part = static_cast < double > ( phase ) / RESAMPLER_PHASES;
			double sum = 0.0;

			for ( int32_t j = 0; j < RESAMPLER_TAPS; j++ ) {

				taps [ j ] = resampler_tap ( static_cast < double > ( j - RESAMPLER_BEFORE ) - part, cutoff );
				sum += taps [ j ];

			}

			for ( int32_t j = 0; j < RESAMPLER_TAPS; j++ )
				kernel [ phase * RESAMPLER_TAPS + j ] = static_cast < float > ( taps [ j ] / sum );

		}

		for ( int32_t phase = 0; phase < RESAMPLER_PHASES; phase++ )
			for ( int32_t j = 0; j < RESAMPLER_TAPS; j++ )
				slope [ phase * RESAMPLER_TAPS + j ] = kernel [ ( phase + 1 ) * RESAMPLER_TAPS + j ] - kernel [ phase * RESAMPLER_TAPS + j ];

	}

	resampler_shared.ready.store ( 1 );

}

int32_t sound::resampler_level ( uint64_t step ) {

	for ( int32_t level = 0; level < RESAMPLER_LEVELS; level++ )
		if ( step <= resampler_shared.steps [ level ] )
			return level;

	return RESAMPLER_LEVELS - 1;

}

int32_t sound::resampler_before ( resample_quality quality ) {

	return quality == resample_quality::SINC ? RESAMPLER_BEFORE : RESAMPLER_CUBIC_BEFORE;

}

int32_t sound::resampler_after ( resample_quality quality ) {

	return quality == resample_quality::SINC ? RESAMPLER_AFTER : RESAMPLER_CUBIC_AFTER;

}

uint64_t sound::resampler_step ( int32_t from_rate, int32_t to_rate, double pitch ) {

	if ( from_rate <= 0 || to_rate <= 0 || !( pitch > 0.0 ) )
		return RESAMPLER_UNIT;

	double step = static_cast < double > ( from_rate ) / static_cast < double > ( to_rate ) * pitch;

	return stock::to_uint64 ( stock::round ( step * static_cast < double > ( RESAMPLER_UNIT ) ) );

}

void sound::resample_sinc ( const float* const* inputs, float* const* outputs, int32_t channels, int32_t frames, uint64_t position, uint64_t step ) {

	int32_t level = resampler_level ( step );
	const float* kernels = resampler_shared.kernels [ level ];
	const float* slopes = resampler_shared.slopes [ level ];
	float kernel [ RESAMPLER_TAPS ];

	for ( int32_t i = 0; i < frames; i++ ) {

		int64_t whole = static_cast < int64_t > ( position >> 32 );
		uint32_t part = static_cast < uint32_t > ( position );
		int32_t phase = static_cast < int32_t > ( part >> ( 32 - RESAMPLER_PHASE_BITS ) );
		float between = static_cast < float > ( part & ( ( 1u << ( 32 - RESAMPLER_PHASE_BITS ) ) - 1u ) ) * ( 1.0f / static_cast < float > ( 1u << ( 32 - RESAMPLER_PHASE_BITS ) ) );
		const float* row = kernels + phase * RESAMPLER_TAPS;
		const float* rise = slopes + phase * RESAMPLER_TAPS;

		for ( int32_t j = 0; j < RESAMPLER_TAPS; j++ )
			kernel [ j ] = row [ j ] + between * rise [ j ];

		for ( int32_t c = 0; c < channels; c++ ) {

			const float* from = inputs [ c ] + whole - RESAMPLER_BEFORE;
			float a = 0.0f;
			float b = 0.0f;
			float d = 0.0f;
			float e = 0.0f;

			for ( int32_t j = 0; j < RESAMPLER_TAPS; j += 4 ) {

				a += from [ j ] * kernel [ j ];
				b += from [ j + 1 ] * kernel [ j + 1 ];
				d += from [ j + 2 ] * kernel [ j + 2 ];
				e += from [ j + 3 ] * kernel [ j + 3 ];

			}

			outputs [ c ] [ i ] = ( a + b ) + ( d + e );

		}

		position += step;

	}

}

void sound::resample_cubic ( const float* const* inputs, float* const* outputs, int32_t channels, int32_t frames, uint64_t position, uint64_t step ) {

	for ( int32_t i = 0; i < frames; i++ ) {

		int64_t whole = static_cast < int64_t > ( position >> 32 );
		float t = static_cast < float > ( static_cast < uint32_t > ( position ) >> 8 ) * ( 1.0f / 16777216.0f );

		for ( int32_t c = 0; c < channels; c++ ) {

			const float* from = inputs [ c ] + whole;
			float before = from [ -1 ];
			float now = from [ 0 ];
			float next = from [ 1 ];
			float after = from [ 2 ];

			outputs [ c ] [ i ] = now + 0.5f * t * ( next - before + t * ( 2.0f * before - 5.0f * now + 4.0f * next - after + t * ( 3.0f * ( now - next ) + after - before ) ) );

		}

		position += step;

	}

}

void sound::resample ( resample_quality quality, const float* const* inputs, float* const* outputs, int32_t channels, int32_t frames, uint64_t position, uint64_t step ) {

	if ( quality == resample_quality::SINC )
		resample_sinc ( inputs, outputs, channels, frames, position, step );
	else
		resample_cubic ( inputs, outputs, channels, frames, position, step );

}

bool sound::resample_clip ( const clip& from, int32_t rate, clip& to ) {

	int64_t before = from.sample_rate;
	int64_t frames = ( static_cast < int64_t > ( from.frames ) * rate + before - 1 ) / before;
	uint64_t step = resampler_step ( from.sample_rate, rate, 1.0 );
	stock::list < float > room;

	if ( frames > RESAMPLER_FRAMES_MOST || !to.make ( from.channels, rate, static_cast < int32_t > ( frames ) ) )
		return false;

	resampler_prepare ( );
	room.resize ( RESAMPLER_BEFORE + from.frames + RESAMPLER_TAPS );

	for ( int32_t c = 0; c < from.channels; c++ ) {

		const float* input = room.data ( ) + RESAMPLER_BEFORE;
		float* output = to.plane ( c );

		stock::bytes_copy ( room.data ( ) + RESAMPLER_BEFORE, from.plane ( c ), static_cast < int64_t > ( from.frames ) * 4 );
		resample_sinc ( &input, &output, 1, to.frames, 0, step );

	}

	to.set_loop ( static_cast < int32_t > ( from.loop_start * static_cast < int64_t > ( rate ) / before ), static_cast < int32_t > ( from.loop_end * static_cast < int64_t > ( rate ) / before ) );

	return true;

}