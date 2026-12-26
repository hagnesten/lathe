#pragma once

#include "stock/essentials/integers/integers.h"
#include "sound/formats/opus/ranging/ranging.h"
#include "sound/formats/opus/shaping/shaping.h"
#include "sound/formats/opus/upsampling/upsampling.h"

#define OPUS_SPEECH_MOST 320
#define OPUS_SPEECH_PARTS 4
#define OPUS_SPEECH_REACH 5
#define OPUS_SPEECH_BLOCKS 20
#define OPUS_SPEECH_FRAMES 3
#define OPUS_SPEECH_VOICED 2
#define OPUS_SPEECH_FADE 58982
#define OPUS_SPEECH_WIDER 63570
#define OPUS_SPEECH_ECHO 14746
#define OPUS_SPEECH_ECHO_FADE 62259

namespace sound {

	enum class opus_follow : uint8_t {

		ALONE,
		STEADY,
		LINKED

	};

	struct opus_picks {

		int32_t kind = 0;
		int32_t rough = 0;
		int8_t gains [ OPUS_SPEECH_PARTS ] = { };
		int8_t shape [ OPUS_ORDER_MOST + 1 ] = { };
		int32_t between = 0;
		int32_t lag = 0;
		int32_t bend = 0;
		int32_t habit = 0;
		int32_t echoes [ OPUS_SPEECH_PARTS ] = { };
		int32_t scale = 0;
		int32_t seed = 0;

	};

	struct opus_plan {

		int32_t gains [ OPUS_SPEECH_PARTS ] = { };
		int32_t lags [ OPUS_SPEECH_PARTS ] = { };
		int16_t echoes [ OPUS_SPEECH_PARTS ] [ OPUS_SPEECH_REACH ] = { };
		int16_t filters [ 2 ] [ OPUS_ORDER_MOST ] = { };
		int32_t scale = 0;

	};

	struct opus_voice {

		int32_t rate = 0;
		int32_t parts = 0;
		int32_t frames = 0;
		int32_t frame = 0;
		bool heard [ OPUS_SPEECH_FRAMES ] = { };
		bool spare [ OPUS_SPEECH_FRAMES ] = { };
		opus_picks picks;
		bool fresh = true;
		int32_t level = 0;
		int32_t gain = 65536;
		int32_t lines [ OPUS_ORDER_MOST ] = { };
		int16_t filter [ OPUS_ORDER_MOST ] = { };
		int32_t kind = 0;
		int32_t lag = 0;
		int32_t last_kind = 0;
		int32_t last_lag = 0;
		int32_t noise = 0;
		bool lost = false;
		int32_t echo = 0;
		float power = 0.0f;
		int16_t past [ OPUS_SPEECH_MOST * 3 / 2 ] = { };
		int32_t tail [ OPUS_ORDER_MOST ] = { };
		opus_raise raise;

	};

	struct opus_speech {

		opus_voice voices [ 2 ];
		int32_t channels = 0;
		bool middle = false;
		bool folding = false;
		int32_t leans [ 2 ] = { };
		int16_t mids [ 2 ] = { };
		int16_t sides [ 2 ] = { };

	};

	void opus_voice_rate ( opus_voice& of, int32_t rate );

	void opus_voice_forget ( opus_voice& of );

	void opus_voice_picks ( opus_voice& of, opus_range& from, bool heard, opus_follow follow );

	void opus_voice_split ( opus_range& from, int32_t sum, int32_t count, int32_t* out );

	void opus_voice_pulses ( const opus_voice& of, opus_range& from, int32_t* pulses );

	void opus_voice_plan ( opus_voice& of, opus_follow follow, opus_plan& plan );

	void opus_voice_sound ( opus_voice& of, opus_plan& plan, const int32_t* pulses, int16_t* out );

	void opus_voice_guess ( opus_voice& of, int16_t* out );

	void opus_voice_meet ( opus_voice& of, bool lost, int16_t* out );

	void opus_voice_keep ( opus_voice& of, const int16_t* out );

	void opus_speech_leans ( opus_range& from, int32_t* leans );

	void opus_speech_sides ( opus_speech& of, const int32_t* leans, int32_t count, int16_t* mid, int16_t* side );

	void opus_speech_starts ( opus_speech& of, opus_range& from );

	int32_t opus_speech_frame ( opus_speech& of, opus_range* from, int32_t outs, float* const* out );

	void opus_speech_read ( opus_speech& of, opus_range* from, int32_t rate, int32_t frames, int32_t parts, int32_t channels, float* const* out, int32_t outs );

}