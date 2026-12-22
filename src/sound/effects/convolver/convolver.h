#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "sound/effects/line/line.h"
#include "sound/sources/clip/clip.h"
#include "sound/spectrum/fourier/fourier.h"

#define CONVOLVER_PART 512
#define CONVOLVER_BINS ( CONVOLVER_PART + 1 )
#define CONVOLVER_SECONDS_MOST 20
#define CONVOLVER_BEFORE_SECONDS_MOST 0.25
#define CONVOLVER_CHANNELS_MOST 12

namespace sound {

	struct convolver {

		fourier plan;
		delay_line before;
		int32_t channels = 0;
		int32_t sample_rate = 0;
		int32_t response_channels = 0;
		int32_t parts = 0;
		int32_t filled = 0;
		int32_t newest = 0;
		int32_t known = 0;
		stock::list < float > head;
		stock::list < float > response_real;
		stock::list < float > response_imaginary;
		stock::list < float > heard_real;
		stock::list < float > heard_imaginary;
		stock::list < float > recent;
		stock::list < float > tail;
		stock::list < float > sum_real;
		stock::list < float > sum_imaginary;
		stock::list < float > block;
		double wait = 0.0;
		float wet = 1.0f;
		float dry = 0.0f;
		float wet_before = 1.0f;
		float dry_before = 0.0f;
		bool fresh = true;

		bool make ( const clip& response, int32_t channel_count, int32_t rate );

		void reset ( );

		void shape ( double mix, double level, double seconds );

		void process ( float* const* planes, int32_t frames );

		void turn ( );

		void take_response ( const stock::list < float >& samples, int32_t length );

	};

	bool convolver_fit ( const clip& response, int32_t rate, stock::list < float >& samples, int32_t& length );

}