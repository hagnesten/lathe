#include "sound/analysis/loudness/loudness.h"
#include "sound/outputs/speakers/speakers.h"
#include "stock/essentials/basics/basics.h"
#include "stock/math/exponential/exponential.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/trigonometry/trigonometry.h"

void sound::loudness_start ( loudness& meter, int32_t channels, int32_t sample_rate ) {

	const double gain = stock::pow ( 10.0, 3.999843853973347 / 20.0 );
	const double middle = stock::pow ( gain, 0.4996667741545416 );
	double k = stock::tan ( stock::pi * 1681.974450955533 / sample_rate );
	double q = 0.7071752369554196;
	double under = 1.0 + k / q + k * k;

	meter = loudness ( );
	meter.channels = stock::clamp ( channels, 1, BIQUAD_CHANNELS_MOST );
	meter.part_frames = stock::max ( sample_rate / LOUDNESS_PARTS_SECOND, 1 );
	meter.head.b0 = ( gain + middle * k / q + k * k ) / under;
	meter.head.b1 = 2.0 * ( k * k - gain ) / under;
	meter.head.b2 = ( gain - middle * k / q + k * k ) / under;
	meter.head.a1 = 2.0 * ( k * k - 1.0 ) / under;
	meter.head.a2 = ( 1.0 - k / q + k * k ) / under;
	k = stock::tan ( stock::pi * 38.13547087602444 / sample_rate );
	q = 0.5003270373238773;
	under = 1.0 + k / q + k * k;
	meter.rumble.b1 = -2.0;
	meter.rumble.b2 = 1.0;
	meter.rumble.a1 = 2.0 * ( k * k - 1.0 ) / under;
	meter.rumble.a2 = ( 1.0 - k / q + k * k ) / under;

}

void sound::loudness_take ( loudness& meter, float* const* planes, int32_t frames ) {

	meter.head.process ( planes, meter.channels, frames );
	meter.rumble.process ( planes, meter.channels, frames );

	for ( int32_t at = 0; at < frames; ) {

		int32_t count = stock::min ( frames - at, meter.part_frames - meter.filled );

		for ( int32_t c = 0; c < meter.channels; c++ ) {

			double power = 0.0;

			for ( int32_t i = 0; i < count; i++ )
				power += static_cast < double > ( planes [ c ] [ at + i ] ) * planes [ c ] [ at + i ];

			meter.sum += power * loudness_weight ( c, meter.channels );

		}

		at += count;
		meter.filled += count;

		if ( meter.filled == meter.part_frames )
			loudness_part ( meter );

	}

}

void sound::loudness_part ( loudness& meter ) {

	for ( int32_t i = LOUDNESS_PARTS - 1; i > 0; i-- )
		meter.powers [ i ] = meter.powers [ i - 1 ];

	meter.powers [ 0 ] = meter.sum / meter.part_frames;
	meter.parts = stock::min ( meter.parts + 1, LOUDNESS_PARTS );
	meter.sum = 0.0;
	meter.filled = 0;

	if ( meter.parts < LOUDNESS_PARTS_NOW )
		return;

	double power = 0.0;

	for ( int32_t i = 0; i < LOUDNESS_PARTS_NOW; i++ )
		power += meter.powers [ i ] / LOUDNESS_PARTS_NOW;

	double units = loudness_of ( power );

	if ( units < LOUDNESS_GATE )
		return;

	int32_t bin = stock::clamp ( static_cast < int32_t > ( ( units - LOUDNESS_GATE ) / LOUDNESS_BIN ), 0, LOUDNESS_BINS - 1 );

	meter.counts [ bin ]++;
	meter.totals [ bin ] += power;

}

float sound::loudness_over ( const loudness& meter, int32_t parts ) {

	int32_t count = stock::min ( parts, meter.parts );
	double power = 0.0;

	for ( int32_t i = 0; i < count; i++ )
		power += meter.powers [ i ] / count;

	return stock::max ( static_cast < float > ( loudness_of ( power ) ), LOUDNESS_SILENT );

}

float sound::loudness_whole ( const loudness& meter ) {

	double open = loudness_gated ( meter, LOUDNESS_GATE );

	if ( !( open > 0.0 ) )
		return LOUDNESS_SILENT;

	return static_cast < float > ( loudness_of ( loudness_gated ( meter, loudness_of ( open ) + LOUDNESS_BELOW ) ) );

}

double sound::loudness_gated ( const loudness& meter, double least ) {

	double power = 0.0;
	int64_t count = 0;

	for ( int32_t i = 0; i < LOUDNESS_BINS; i++ ) {

		if ( LOUDNESS_GATE + ( i + 1 ) * LOUDNESS_BIN <= least )
			continue;

		power += meter.totals [ i ];
		count += meter.counts [ i ];

	}

	return count > 0 ? power / static_cast < double > ( count ) : 0.0;

}

double sound::loudness_of ( double power ) {

	return power > 1e-12 ? LOUDNESS_OFFSET + 10.0 * stock::log10 ( power ) : static_cast < double > ( LOUDNESS_SILENT );

}

double sound::loudness_weight ( int32_t channel, int32_t channels ) {

	const speaker_layout* layout = speakers_with ( channels );

	if ( !layout )
		return 1.0;

	const speaker& one = layout->of [ channel ];
	float angle = stock::abs ( one.angle );

	if ( one.ring == speaker_ring::NONE )
		return 0.0;

	return one.ring == speaker_ring::EAR && angle >= 60.0f && angle <= 120.0f ? LOUDNESS_SIDE : 1.0;

}