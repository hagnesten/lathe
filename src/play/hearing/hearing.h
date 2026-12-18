#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "sound/mixing/mixer/mixer.h"
#include "sound/sources/clip/clip.h"
#include "os/devices/sound_device/sound_device.h"
#include "world/world/world.h"
#include "world/schedule/schedule.h"

#define HEARING_SYSTEM "lathe_hear"
#define HEARING_RATE 48000
#define HEARING_PERIOD 480
#define HEARING_CLIPS_MOST 256
#define HEARING_FADE_FROM 0.8f
#define HEARING_CUES "sounds"
#define HEARING_GLIDE 256

namespace play {

	struct hearing_clip {

		stock::text path;
		sound::clip* clip = nullptr;
		bool failed = false;

	};

	struct hearing_voice {

		uint64_t key = 0;
		stock::text path;
		sound::voice_id voice;
		bool seen = false;
		bool started = false;
		bool done = false;
		float gain = 0.0f;
		float pan = 0.0f;

	};

	struct hearing_state {

		sound::mixer mixer;
		os::sound_stream* stream = nullptr;
		stock::text root;
		stock::list < hearing_clip > clips;
		stock::list < hearing_voice > voices;
		double listener [ 3 ] = { 0.0, 0.0, 0.0 };
		float right [ 3 ] = { 1.0f, 0.0f, 0.0f };
		int32_t cues = 0;
		stock::text problem;

		hearing_state ( ) = default;

		hearing_state ( const hearing_state& ) = delete;

		hearing_state& operator = ( const hearing_state& ) = delete;

		~hearing_state ( );

	};

	bool hearing_start ( hearing_state& state, bool aloud );

	bool hearing_aloud ( hearing_state& state );

	void hearing_stop ( hearing_state& state );

	void hearing_fill ( void* given, float* frames, int32_t frame_count, int32_t channels );

	const sound::clip* hearing_clip_of ( hearing_state& state, const stock::text& path );

	bool hearing_cue ( hearing_state& state, const char* cue, float volume, float pitch );

	void hearing_output_cue ( void* listener, const char* cue, float volume, float pitch );

	void hearing_add ( world::schedule& plan, hearing_state* state );

	void hearing_run ( world::system_context& context );

	void hearing_listen ( world::world& in, hearing_state& state );

	void hearing_update ( hearing_state& state, world::world& in );

	void hearing_shape ( const double* listener, const float* right, const double* source, float near, float far, float& gain, float& pan );

}