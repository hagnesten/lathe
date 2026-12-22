#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/math/vectors/vectors.h"

#define HEADS_RADIUS 0.0875
#define HEADS_SOUND_SPEED 343.2
#define HEADS_SHADOW_LEAST 0.1
#define HEADS_SHADOW_ANGLE 150.0
#define HEADS_ECHOES 5
#define HEADS_ECHO_RATE 44100.0
#define HEADS_SECONDS 0.0012
#define HEADS_MARGIN 8
#define HEADS_CENTER 0.70710678f

namespace sound {

	struct head_ear {

		float delay = 0.0f;
		float direct = 1.0f;
		float before = 0.0f;
		float back = 0.0f;

	};

	struct head_shape {

		head_ear ears [ 2 ];
		float echoes [ HEADS_ECHOES ] = { };

	};

	struct head {

		head_shape now;
		head_shape wanted;
		float level = 0.0f;
		float level_wanted = 0.0f;
		int32_t at = 0;
		float into [ 2 ] = { };
		float out [ 2 ] = { };

	};

	struct head_pool {

		head* all = nullptr;
		float* tapes = nullptr;
		int32_t count = 0;
		int32_t room = 0;
		int32_t sample_rate = 0;

		head_pool ( ) = default;

		~head_pool ( );

		head_pool ( const head_pool& ) = delete;

		head_pool& operator = ( const head_pool& ) = delete;

		void make ( int32_t wanted, int32_t rate );

		void clear ( );

		void start ( int32_t slot, bool heard, const stock::vector3& toward );

		void place ( int32_t slot, bool heard, const stock::vector3& toward );

		bool heard ( int32_t slot ) const;

		void run ( int32_t slot, const float* const* from, int32_t channels, float level, float* left, float* right, int32_t frames );

	};

	head_shape heads_shape ( const stock::vector3& toward, int32_t sample_rate );

	void heads_ear ( head_ear& out, double angle, int32_t sample_rate );

	float heads_read ( const float* tape, int32_t mask, int32_t at, float behind );

}