#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/math/quaternions/quaternions.h"
#include "stock/math/vectors/vectors.h"
#include "sound/sources/clip/clip.h"
#include "sound/sources/stream/stream.h"
#include "sound/mixing/resampler/resampler.h"
#include "sound/effects/bands/bands.h"

#define VOICE_CHANNELS_MOST 16
#define VOICE_MATRIX_ROOM 192
#define VOICE_STEP_MOST 8
#define VOICE_PITCH_LEAST 0.001f
#define VOICE_CURSOR_MOST 1073741824ll

namespace sound {

	struct ramp {

		float now = 0.0f;
		float from = 0.0f;
		float target = 0.0f;
		float share = 0.0f;
		int32_t total = 0;
		int32_t done = 0;
		bool even_power = false;

		void set ( float value );

		void go ( float wanted, int32_t frames, bool keep_power = false );

		float value_after ( int32_t frames ) const;

		bool moving ( ) const;

		int32_t left ( ) const;

		float value_at ( int32_t ahead ) const;

		void apply ( float* into, int32_t frames );

		void skip ( int32_t frames );

	};

	struct voice_settings {

		float volume = 1.0f;
		float pan = 0.0f;
		bool placed = false;
		stock::vector3 toward;
		bool field = false;
		stock::quaternion facing;
		float pitch = 1.0f;
		float speed = 1.0f;
		bool looping = false;
		int32_t priority = 0;
		int32_t bus = 0;
		int64_t start_at = -1;
		int64_t offset = 0;
		int32_t fade_in = 0;
		bool crossfade = false;
		resample_quality quality = resample_quality::SINC;
		band_levels tone;
		int32_t echo_bus = -1;
		float echo = 0.0f;

	};

	struct voice {

		const clip* source = nullptr;
		stream_source* stream = nullptr;
		int32_t epoch = 0;
		int32_t sample_rate = 0;
		uint32_t generation = 0;
		bool active = false;
		bool started = false;
		bool fresh = true;
		bool looping = false;
		bool paused = false;
		bool pausing = false;
		bool stopping = false;
		bool custom_matrix = false;
		bool mixed = false;
		int32_t priority = 0;
		uint32_t born = 0;
		int32_t bus = 0;
		int32_t in_channels = 0;
		resample_quality quality = resample_quality::SINC;
		int64_t start_at = 0;
		int64_t passed = 0;
		uint64_t cursor = 0;
		uint64_t step = RESAMPLER_UNIT;
		float pitch = 1.0f;
		float speed = 1.0f;
		int32_t stretch = -1;
		int32_t lag = 0;
		float pan = 0.0f;
		bool placed = false;
		stock::vector3 toward;
		bool field = false;
		stock::quaternion facing;
		ramp volume;
		ramp fader;
		ramp presence;
		bands tone;
		int32_t echo_bus = -1;
		ramp echo;
		float matrix_now [ VOICE_MATRIX_ROOM ] = { };
		float matrix_wanted [ VOICE_MATRIX_ROOM ] = { };

		int64_t whole ( ) const;

		int64_t ahead ( int32_t frames ) const;

		int64_t heard ( ) const;

		int64_t loop_start ( ) const;

		int64_t loop_end ( ) const;

		void gather ( int32_t channel, int64_t first, int32_t count, float* into ) const;

		void advance ( int32_t frames );

		void skip_ramps ( int32_t frames );

		bool waits ( int32_t frames );

		bool ended ( ) const;

		int64_t position ( ) const;

		void wrap ( );

		float loudness ( ) const;

	};

}