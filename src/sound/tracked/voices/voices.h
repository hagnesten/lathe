#pragma once

#include "stock/essentials/integers/integers.h"
#include "sound/tracked/module/module.h"

#define TRACKED_VOICES 128
#define TRACKED_BLOCK 64
#define TRACKED_WINDOW 4160
#define TRACKED_STEP_MOST 64.0
#define TRACKED_FALL 128
#define TRACKED_CUTOFF_OPEN 127

namespace sound {

	struct tracked_ramp {

		int32_t tick = 0;
		bool ended = false;

	};

	struct tracked_voice {

		const tracked_sample* sample = nullptr;
		const tracked_instrument* player = nullptr;
		int32_t channel = 0;
		int32_t note = 0;
		int64_t order = 0;
		bool behind = false;
		bool held = true;
		bool fading = false;
		bool falls = false;
		tracked_after after = tracked_after::CUT;
		double at = 0.0;
		double turn = 0.0;
		double step = 0.0;
		double fade = 1.0;
		double loud = 0.0;
		double place = 128.0;
		int32_t beside = 0;
		tracked_ramp volume_ramp;
		tracked_ramp place_ramp;
		tracked_ramp pitch_ramp;
		bool shaped = true;
		int32_t shake_at = 0;
		double shake_deep = 0.0;
		int32_t cutoff = TRACKED_CUTOFF_OPEN;
		int32_t resonance = 0;
		bool filtered = false;
		float pass [ 3 ] = { };
		float past [ 2 ] = { };
		float gains [ 2 ] = { };
		float goals [ 2 ] = { };
		bool fresh = true;

	};

	const tracked_loop* tracked_voice_loop ( const tracked_voice& voice );

	int32_t tracked_voice_spot ( const tracked_voice& voice, int64_t place );

	void tracked_voice_lift ( tracked_voice& voice );

	void tracked_voice_filter ( tracked_voice& voice, double cutoff, int32_t rate );

	float tracked_envelope_at ( const tracked_envelope& envelope, int32_t tick );

	void tracked_envelope_step ( const tracked_envelope& envelope, tracked_ramp& ramp, bool held, bool early );

	void tracked_voice_run ( tracked_voice& voice, float* left, float* right, int32_t frames );

	void tracked_voice_skip ( tracked_voice& voice, int32_t frames );

	void tracked_voice_go ( tracked_voice& voice, int32_t frames );

}