#include "sound/effects/reverb/reverb.h"
#include "stock/memory/allocator/allocator.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/exponential/exponential.h"

sound::reverb::~reverb ( ) {

	clear ( );

}

bool sound::reverb::make ( int32_t rate ) {

	clear ( );

	if ( rate < 8000 )
		return false;

	int64_t total = 0;

	sample_rate = rate;

	for ( int32_t l = 0; l < REVERB_LINES; l++ ) {

		rooms [ l ] = static_cast < int32_t > ( reverb_base ( l ) * static_cast < double > ( rate ) ) + 4;
		total += rooms [ l ];

	}

	early_room = static_cast < int32_t > ( REVERB_PREDELAY_MOST * static_cast < double > ( rate ) ) + 2;
	total += early_room;
	memory = static_cast < float* > ( stock::allocate_zeroed ( total * static_cast < int64_t > ( sizeof ( float ) ), stock::memory_tag::SOUND ) );

	if ( !memory )
		return false;

	float* next = memory;

	for ( int32_t l = 0; l < REVERB_LINES; l++ ) {

		lines [ l ] = next;
		next += rooms [ l ];

	}

	early = next;
	reset ( );
	shape ( 0.5, 0.5, 1.0, 0.0 );

	return true;

}

void sound::reverb::clear ( ) {

	stock::release ( memory );
	memory = nullptr;
	early = nullptr;
	early_room = 0;

	for ( int32_t l = 0; l < REVERB_LINES; l++ ) {

		lines [ l ] = nullptr;
		rooms [ l ] = 0;

	}

}

void sound::reverb::reset ( ) {

	int64_t total = early_room;

	for ( int32_t l = 0; l < REVERB_LINES; l++ ) {

		total += rooms [ l ];
		at [ l ] = 0;
		lows [ l ] = 0.0f;
		belows [ l ] = 0.0f;

	}

	if ( memory )
		stock::bytes_zero ( memory, total * static_cast < int64_t > ( sizeof ( float ) ) );

	early_at = 0;
	fresh = true;

}

void sound::reverb::shape ( double size, double damping, double mix, double predelay_seconds ) {

	if ( !memory )
		return;

	double span = REVERB_SPAN_LEAST + ( 1.0 - REVERB_SPAN_LEAST ) * stock::clamp ( size, 0.0, 1.0 );
	double rate = static_cast < double > ( sample_rate );

	decay = reverb_decay ( size );
	by_band = false;
	lay_lines ( span );

	for ( int32_t l = 0; l < REVERB_LINES; l++ )
		gains [ l ] = static_cast < float > ( stock::exp ( -6.90775527898213705205 * static_cast < double > ( lengths [ l ] ) / ( decay * rate ) ) );

	damp = static_cast < float > ( stock::clamp ( damping, 0.0, 1.0 ) * REVERB_DAMPING_MOST );
	wet = static_cast < float > ( stock::clamp ( mix, 0.0, 1.0 ) );

	int32_t delayed = static_cast < int32_t > ( stock::clamp ( predelay_seconds, 0.0, REVERB_PREDELAY_MOST ) * rate );

	early_length = delayed > early_room - 1 ? early_room - 1 : delayed;

}

void sound::reverb::lay_lines ( double span ) {

	for ( int32_t l = 0; l < REVERB_LINES; l++ ) {

		int32_t wanted = reverb_prime_near ( static_cast < int32_t > ( reverb_base ( l ) * span * static_cast < double > ( sample_rate ) ) );

		lengths [ l ] = wanted < 2 ? 2 : ( wanted > rooms [ l ] - 1 ? rooms [ l ] - 1 : wanted );

	}

}

void sound::reverb::shape_bands ( const double* decays, double crossing_seconds, double level ) {

	if ( !memory )
		return;

	double rate = static_cast < double > ( sample_rate );
	double lost = 0.0;
	band_answer answers [ BANDS_COUNT ];

	by_band = true;
	decay = decays [ 1 ];
	early_length = 0;
	lay_lines ( stock::clamp ( crossing_seconds / REVERB_LINE_USUAL, REVERB_SPAN_LEAST, 1.0 ) );

	for ( int32_t b = 0; b < BANDS_COUNT; b++ )
		answers [ b ] = bands_answer ( bands_middle ( b ), sample_rate );

	for ( int32_t l = 0; l < REVERB_LINES; l++ ) {

		double wanted [ BANDS_COUNT ] = { };

		for ( int32_t b = 0; b < BANDS_COUNT; b++ ) {

			wanted [ b ] = stock::exp ( -6.90775527898213705205 * static_cast < double > ( lengths [ l ] ) / ( decays [ b ] * rate ) );
			kept [ l ] [ b ] = static_cast < float > ( wanted [ b ] );

		}

		for ( int32_t round = 0; round < REVERB_ROUNDS * BANDS_COUNT; round++ ) {

			int32_t b = round % BANDS_COUNT;

			kept [ l ] [ b ] = stock::min ( kept [ l ] [ b ] * static_cast < float > ( wanted [ b ] / answers [ b ].gain ( kept [ l ] ) ), REVERB_KEPT_MOST );

		}

		lost += ( 1.0 - wanted [ 1 ] * wanted [ 1 ] ) / REVERB_LINES;

	}

	low_share = static_cast < float > ( bands_share ( BANDS_LOW_EDGE, sample_rate ) );
	high_share = static_cast < float > ( bands_share ( BANDS_HIGH_EDGE, sample_rate ) );
	wet = static_cast < float > ( level * 2.0 * stock::sqrt ( lost ) );

}

void sound::reverb::process ( float* const* planes, int32_t channels, int32_t frames ) {

	if ( fresh ) {

		for ( int32_t l = 0; l < REVERB_LINES; l++ )
			lengths_before [ l ] = lengths [ l ];

		early_before = early_length;
		wet_before = wet;
		fresh = false;

	}

	bool moving = early_before != early_length;

	for ( int32_t l = 0; l < REVERB_LINES; l++ )
		moving = moving || lengths_before [ l ] != lengths [ l ];

	float share = 1.0f / static_cast < float > ( channels );
	float step = 1.0f / static_cast < float > ( frames );
	float values [ REVERB_LINES ];
	float taps [ REVERB_LINES ];

	for ( int32_t i = 0; i < frames; i++ ) {

		float in = 0.0f;
		float along = static_cast < float > ( i + 1 ) * step;
		float wet_now = wet_before == wet ? wet : wet_before + ( wet - wet_before ) * along;
		float dry = by_band ? 0.0f : 1.0f - wet_now;

		for ( int32_t c = 0; c < channels; c++ )
			in += planes [ c ] [ i ];

		in *= share;
		early [ early_at ] = in;

		int32_t recent = early_at - early_length;

		in = early [ recent < 0 ? recent + early_room : recent ];

		if ( moving ) {

			int32_t old = early_at - early_before;
			float was = early [ old < 0 ? old + early_room : old ];

			in = was + ( in - was ) * along;

		}

		early_at = early_at + 1 < early_room ? early_at + 1 : 0;

		for ( int32_t l = 0; l < REVERB_LINES; l++ ) {

			int32_t read = at [ l ] - lengths [ l ];
			float out = lines [ l ] [ read < 0 ? read + rooms [ l ] : read ];

			if ( moving ) {

				int32_t old = at [ l ] - lengths_before [ l ];
				float was = lines [ l ] [ old < 0 ? old + rooms [ l ] : old ];

				out = was + ( out - was ) * along;

			}

			taps [ l ] = out;

			if ( by_band ) {

				lows [ l ] += ( out - lows [ l ] ) * low_share;
				belows [ l ] += ( out - belows [ l ] ) * high_share;
				values [ l ] = lows [ l ] * kept [ l ] [ 0 ] + ( belows [ l ] - lows [ l ] ) * kept [ l ] [ 1 ] + ( out - belows [ l ] ) * kept [ l ] [ 2 ];

				continue;

			}

			lows [ l ] = out + damp * ( lows [ l ] - out );
			values [ l ] = lows [ l ] * gains [ l ];

		}

		reverb_mix_lines ( values );

		for ( int32_t l = 0; l < REVERB_LINES; l++ ) {

			lines [ l ] [ at [ l ] ] = values [ l ] + ( by_band && l < 2 ? -in : in );
			at [ l ] = at [ l ] + 1 < rooms [ l ] ? at [ l ] + 1 : 0;

		}

		float left = ( taps [ 0 ] + taps [ 2 ] + taps [ 4 ] + taps [ 6 ] ) * 0.25f;
		float right = ( taps [ 1 ] + taps [ 3 ] + taps [ 5 ] + taps [ 7 ] ) * 0.25f;

		if ( channels == 1 ) {

			planes [ 0 ] [ i ] = planes [ 0 ] [ i ] * dry + ( left + right ) * 0.5f * wet_now;

			continue;

		}

		for ( int32_t c = 0; c < channels; c++ )
			planes [ c ] [ i ] = planes [ c ] [ i ] * dry + ( c % 2 == 0 ? left : right ) * wet_now;

	}

	for ( int32_t l = 0; l < REVERB_LINES; l++ )
		lengths_before [ l ] = lengths [ l ];

	early_before = early_length;
	wet_before = wet;

	for ( int32_t l = 0; l < REVERB_LINES; l++ ) {

		lows [ l ] = stock::abs ( lows [ l ] ) < 1e-30f ? 0.0f : lows [ l ];
		belows [ l ] = stock::abs ( belows [ l ] ) < 1e-30f ? 0.0f : belows [ l ];

	}

}

double sound::reverb_base ( int32_t line ) {

	const double bases [ REVERB_LINES ] = { 0.0297, 0.0371, 0.0411, 0.0437, 0.0533, 0.0599, 0.0671, 0.0773 };

	return bases [ line ];

}

int32_t sound::reverb_prime_near ( int32_t wanted ) {

	for ( int32_t at = wanted; at > 2; at-- ) {

		bool prime = at % 2 != 0;

		for ( int32_t d = 3; prime && d * d <= at; d += 2 )
			prime = at % d != 0;

		if ( prime )
			return at;

	}

	return 2;

}

double sound::reverb_decay ( double size ) {

	double kept = stock::clamp ( size, 0.0, 1.0 );

	return REVERB_DECAY_LEAST + ( REVERB_DECAY_MOST - REVERB_DECAY_LEAST ) * kept * kept;

}

void sound::reverb_mix_lines ( float* values ) {

	for ( int32_t span = 1; span < REVERB_LINES; span *= 2 ) {

		for ( int32_t i = 0; i < REVERB_LINES; i += span * 2 ) {

			for ( int32_t j = i; j < i + span; j++ ) {

				float a = values [ j ];
				float b = values [ j + span ];

				values [ j ] = a + b;
				values [ j + span ] = a - b;

			}

		}

	}

	for ( int32_t l = 0; l < REVERB_LINES; l++ )
		values [ l ] *= static_cast < float > ( REVERB_SPREAD );

}