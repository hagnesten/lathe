#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/numbers/random/random.h"
#include "stock/strings/text/text.h"
#include "sound/blocks/block/block.h"
#include "sound/sources/clip/clip.h"
#include "sound/tones/tone/tone.h"

#define WEAVE_WAVE_FRAMES 2048
#define WEAVE_WAVE_GUARD 3
#define WEAVE_WAVE_LEVELS 7
#define WEAVE_WAVE_BLEND 4.0f
#define WEAVE_GRAINS 32
#define WEAVE_FADE_SECONDS 0.002f
#define WEAVE_FILTER_FRAMES 16
#define WEAVE_CUT_SHARE 0.45f
#define WEAVE_NONE -1
#define WEAVE_KNOB -2

namespace sound {

	struct weave_input {

		int32_t source = WEAVE_NONE;
		float times = 1.0f;
		float plus = 0.0f;
		float least = 0.0f;
		float most = 1.0f;

	};

	struct weave_grain {

		double at = 0.0;
		double step = 1.0;
		int32_t age = 0;
		int32_t size = 0;

	};

	struct weave_step {

		tone_kind kind = tone_kind::SINE;
		int32_t count = 0;
		weave_input inputs [ TONE_INPUTS_MOST ];
		double held [ 3 ] = { };
		int32_t table = 0;
		int32_t table_frames = 0;
		int32_t grains = 0;
		float ratio = 1.0f;

	};

	struct weave_state {

		int32_t steps = 0;
		int32_t steps_at = 0;
		int32_t lanes_at = 0;
		int32_t outs [ 2 ] = { };
		int32_t knobs = 0;
		int32_t frames = 0;
		float rate = 48000.0f;
		const float* shared = nullptr;
		stock::random_state chance;
		float values [ BLOCK_KNOBS_MOST ] = { };
		float before [ BLOCK_KNOBS_MOST ] = { };

	};

	struct weave_part {

		weave_state* state = nullptr;
		weave_step* step = nullptr;
		const float* inputs [ TONE_INPUTS_MOST ] = { };
		float* out = nullptr;
		int64_t frame = 0;
		int32_t frames = 0;

	};

	bool weave_make ( const tone& from, const stock::list < const clip* >& files, int32_t rate, block_kind& out, stock::text& why );

	void weave_wave ( const tone_wave& from, stock::list < float >& out );

	void weave_run ( void* self, lathe::sound_span& span );

	void weave_chunk ( weave_state& state, int64_t frame, int32_t frames );

	void weave_gather ( const weave_state& state, const weave_input& from, const float* knob, int32_t frames, float* out );

	void weave_step_run ( weave_part& part );

	void weave_sweep ( weave_part& part );

	void weave_filter ( weave_part& part );

	void weave_shape ( weave_part& part );

	void weave_grains_run ( weave_part& part );

	double weave_turn ( double& phase, float pitch, float rate );

	float weave_table ( const float* table, double phase, float pitch, float rate );

	float weave_read ( const float* table, float at );

	float weave_corner ( float phase, float step );

	float weave_bow ( float phase, float step );

}