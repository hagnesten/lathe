#pragma once

#include "stock/essentials/integers/integers.h"
#include "sound/sources/clip/clip.h"
#include "sound/mixing/resampler/resampler.h"

#define VOICE_CHANNELS_MOST 8
#define VOICE_MATRIX_ROOM 64
#define VOICE_STEP_MOST 8
#define VOICE_PITCH_LEAST 0.001f

namespace sound {

	struct ramp {

		float now = 0.0f;
		float from = 0.0f;
		float target = 0.0f;
		float share = 0.0f;
		int32_t total = 0;
		int32_t done = 0;

		void set ( float value );

		void go ( float wanted, int32_t frames );

		bool moving ( ) const;

		int32_t left ( ) const;

		float value_at ( int32_t ahead ) const;

		void apply ( float* into, int32_t frames );

		void skip ( int32_t frames );

	};

	struct voice_settings {

		float volume = 1.0f;
		float pan = 0.0f;
		float pitch = 1.0f;
		bool looping = false;
		int32_t priority = 0;
		int32_t bus = 0;
		int64_t start_at = -1;
		int64_t offset = 0;
		int32_t fade_in = 0;
		resample_quality quality = resample_quality::SINC;

	};

	struct voice {

		const clip* source = nullptr;
		uint32_t generation = 0;
		bool active = false;
		bool started = false;
		bool fresh = true;
		bool looping = false;
		bool paused = false;
		bool pausing = false;
		bool stopping = false;
		bool custom_matrix = false;
		bool real = false;
		int32_t priority = 0;
		int32_t bus = 0;
		int32_t in_channels = 0;
		resample_quality quality = resample_quality::SINC;
		int64_t start_at = 0;
		uint64_t cursor = 0;
		uint64_t step = RESAMPLER_UNIT;
		float pitch = 1.0f;
		float pan = 0.0f;
		ramp volume;
		ramp fader;
		ramp presence;
		float matrix_now [ VOICE_MATRIX_ROOM ] = { };
		float matrix_wanted [ VOICE_MATRIX_ROOM ] = { };

		int64_t whole ( ) const;

		int64_t loop_start ( ) const;

		int64_t loop_end ( ) const;

		void gather ( int32_t channel, int64_t first, int32_t count, float* into ) const;

		void advance ( int32_t frames );

		void wrap ( );

		float loudness ( ) const;

	};

}