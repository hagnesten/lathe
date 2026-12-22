#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/math/quaternions/quaternions.h"
#include "stock/math/vectors/vectors.h"

#define FIELDS_CHANNELS_MOST 16
#define FIELDS_POINTS 24
#define FIELDS_TURNS 8
#define FIELDS_PLAIN_MOST 8
#define FIELDS_HEADS 4
#define FIELDS_RING 64
#define FIELDS_ONE 0.86624682f
#define FIELDS_TWO 0.42251865f
#define FIELDS_THREE 0.26663540f

namespace sound {

	struct field_head {

		stock::list < float > lines;
		float turn_now [ FIELDS_CHANNELS_MOST * FIELDS_CHANNELS_MOST ] = { };
		float turn_wanted [ FIELDS_CHANNELS_MOST * FIELDS_CHANNELS_MOST ] = { };
		float level = 0.0f;
		float level_wanted = 0.0f;
		int32_t voice = -1;

	};

	struct field_pool {

		field_head heads [ FIELDS_HEADS ];
		stock::list < float > ears [ 3 ];
		stock::list < float > seats [ 3 ];
		stock::list < float > middle;
		stock::list < float > side;
		int32_t taps = 0;
		int32_t block = 0;
		int32_t speakers = 0;

		void make ( int32_t speaker_count, int32_t block_frames, int32_t sample_rate );

		void clear ( );

		int32_t find ( int32_t voice ) const;

		void start ( int32_t voice, bool heard, int32_t channels, const stock::quaternion& facing );

		void place ( int32_t voice, bool heard, int32_t channels, const stock::quaternion& facing );

		void leave ( int32_t voice );

		void lay ( int32_t channels, const stock::quaternion& facing, float* gains ) const;

		bool heard ( int32_t voice ) const;

		void run ( int32_t voice, const float* const* from, int32_t channels, float level, float* left, float* right, int32_t frames );

	};

	int32_t fields_order ( int32_t channels );

	int32_t fields_degree ( int32_t channel );

	stock::vector3 fields_point ( int32_t index );

	void fields_spread ( const stock::vector3& toward, float* out );

	float fields_weight ( int32_t order, int32_t degree );

	void fields_seat ( int32_t channels, int32_t speakers, stock::list < float >& out );

	void fields_turn ( int32_t channels, const stock::quaternion& facing, float* turn );

	void fields_ears ( int32_t channels, int32_t taps, int32_t sample_rate, stock::list < float >& out );

	void fields_level ( float* gains, int32_t channels, int32_t each, float asked );

}