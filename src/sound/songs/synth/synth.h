#pragma once

#include "stock/essentials/integers/integers.h"
#include "sound/effects/biquad/biquad.h"
#include "sound/songs/bank/bank.h"
#include "sound/songs/notes/notes.h"

#define SYNTH_VOICES 128
#define SYNTH_BLOCK 64
#define SYNTH_STEP_MOST 64.0
#define SYNTH_WINDOW 4160
#define SYNTH_LEVEL 0.5f
#define SYNTH_FALL_MOST 100.0
#define SYNTH_CHOKE 0.005
#define SYNTH_CUT_OPEN 13500
#define SYNTH_NOTE_HERTZ 8.17579891564370733367

namespace sound {

	enum class synth_stage : int32_t {

		DELAY,
		ATTACK,
		HOLD,
		DECAY,
		SUSTAIN,
		RELEASE,
		DONE

	};

	struct synth_shape {

		double delay = 0.0;
		double attack = 0.0;
		double hold = 0.0;
		double decay = 0.0;
		double sustain = 0.0;
		double release = 0.0;

	};

	struct synth_ramp {

		synth_shape shape;
		synth_stage stage = synth_stage::DELAY;
		double elapsed = 0.0;
		double fall = 0.0;

	};

	struct synth_wave {

		double wait = 0.0;
		double pitch = 1.0;
		double phase = 0.0;

	};

	struct synth_channel {

		int32_t bank = 0;
		int32_t program = 0;
		int32_t volume = 100;
		int32_t expression = 127;
		int32_t pan = 64;
		int32_t wheel = 0;
		int32_t pressure = 0;
		int32_t bend = 8192;
		int32_t bend_cents = 200;
		int32_t tuned = 0;
		int32_t setting = 0x3fff;
		bool held = false;

	};

	struct synth_voice {

		const bank_region* region = nullptr;
		int32_t channel = 0;
		int32_t key = 0;
		int32_t force = 0;
		int64_t order = 0;
		bool down = false;
		bool turned = false;
		bool filtered = false;
		double at = 0.0;
		synth_ramp level;
		synth_ramp sweep;
		synth_wave shake;
		synth_wave waver;
		float gains [ 2 ] = { };
		biquad filter;

	};

	struct song_synth {

		const instrument_bank* bank = nullptr;
		int32_t rate = 48000;
		int64_t started = 0;
		synth_channel channels [ NOTES_CHANNELS ];
		synth_voice voices [ SYNTH_VOICES ];

	};

	void synth_start ( song_synth& synth, const instrument_bank& bank, int32_t rate );

	void synth_take ( song_synth& synth, const note_event& one );

	void synth_control ( song_synth& synth, int32_t channel, int32_t which, int32_t value );

	void synth_press ( song_synth& synth, int32_t channel, int32_t key, int32_t force );

	void synth_lift ( song_synth& synth, int32_t channel, int32_t key );

	void synth_release ( synth_voice& voice );

	void synth_rest ( song_synth& synth );

	bool synth_sounds ( const song_synth& synth );

	synth_voice& synth_free ( song_synth& synth );

	double synth_seconds ( int32_t cents );

	int32_t synth_value ( const synth_voice& voice, bank_value which );

	void synth_begin ( synth_voice& voice );

	double synth_ramp_run ( synth_ramp& ramp, double seconds, bool decibels );

	double synth_wave_run ( synth_wave& wave, double seconds );

	void synth_run ( song_synth& synth, float* left, float* right, int32_t frames );

	void synth_voice_run ( song_synth& synth, synth_voice& voice, float* left, float* right, int32_t frames );

	bool synth_fetch ( const song_synth& synth, synth_voice& voice, double step, float* out, int32_t frames );

}