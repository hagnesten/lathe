#pragma once

#include "stock/essentials/integers/integers.h"
#include "sound/effects/bands/bands.h"

#define REVERB_LINES 8
#define REVERB_SPAN_LEAST 0.25
#define REVERB_DECAY_LEAST 0.25
#define REVERB_DECAY_MOST 6.0
#define REVERB_PREDELAY_MOST 0.25
#define REVERB_DAMPING_MOST 0.85
#define REVERB_LINE_USUAL 0.0517
#define REVERB_ROUNDS 6
#define REVERB_KEPT_MOST 0.9999f
#define REVERB_SPREAD 0.35355339059327376220

namespace sound {

	struct reverb {

		float* memory = nullptr;
		float* lines [ REVERB_LINES ] = { };
		int32_t rooms [ REVERB_LINES ] = { };
		int32_t lengths [ REVERB_LINES ] = { };
		int32_t at [ REVERB_LINES ] = { };
		float gains [ REVERB_LINES ] = { };
		float lows [ REVERB_LINES ] = { };
		bool by_band = false;
		float kept [ REVERB_LINES ] [ BANDS_COUNT ] = { };
		float belows [ REVERB_LINES ] = { };
		float low_share = 0.0f;
		float high_share = 0.0f;
		float* early = nullptr;
		int32_t early_room = 0;
		int32_t early_length = 0;
		int32_t early_at = 0;
		float damp = 0.0f;
		float wet = 1.0f;
		int32_t lengths_before [ REVERB_LINES ] = { };
		int32_t early_before = 0;
		float wet_before = 1.0f;
		bool fresh = true;
		double decay = 1.0;
		int32_t sample_rate = 0;

		reverb ( ) = default;

		~reverb ( );

		reverb ( const reverb& ) = delete;

		reverb& operator = ( const reverb& ) = delete;

		bool make ( int32_t rate );

		void clear ( );

		void reset ( );

		void shape ( double size, double damping, double mix, double predelay_seconds );

		void shape_bands ( const double* decays, double crossing_seconds, double level );

		void lay_lines ( double span );

		void process ( float* const* planes, int32_t channels, int32_t frames );

	};

	double reverb_base ( int32_t line );

	int32_t reverb_prime_near ( int32_t wanted );

	double reverb_decay ( double size );

	void reverb_mix_lines ( float* values );

}