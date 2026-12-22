#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "play/music/music.h"
#include "sound/mixing/mixer/mixer.h"
#include "sound/sources/score/score.h"

#define CONDUCTOR_NONE -1
#define CONDUCTOR_LEAD_SECONDS 0.03
#define CONDUCTOR_AHEAD_SECONDS 2.0
#define CONDUCTOR_CUT_SECONDS 0.005

namespace play {

	struct conductor_reel {

		stock::text layer;
		sound::voice_id voice;

	};

	struct conductor_run {

		int32_t part = CONDUCTOR_NONE;
		int64_t from = 0;
		double frames = 0.0;
		bool looping = true;
		stock::list < conductor_reel > reels;

	};

	struct conductor_level {

		stock::text layer;
		float decibels = 0.0f;

	};

	struct conductor {

		stock::text path;
		sound::score made;
		music_state reels;
		conductor_run now;
		conductor_run next;
		stock::list < conductor_level > levels;
		int32_t bus = MIXER_MASTER;

	};

	struct conductor_place {

		const char* part = nullptr;
		sound::score_place at;
		int64_t next_beat = 0;
		int64_t next_bar = 0;

	};

	bool conductor_load ( conductor& state, const stock::text& path, stock::text& why );

	bool conductor_part ( conductor& state, sound::mixer& mixer, const stock::text& root, const stock::text& name, const char* at, stock::text& why );

	bool conductor_begin ( conductor& state, sound::mixer& mixer, const stock::text& root, int32_t part, int64_t from, float fade, conductor_run& out, stock::text& why );

	void conductor_leave ( conductor& state, sound::mixer& mixer, int64_t at, float fade );

	void conductor_cancel ( conductor& state, sound::mixer& mixer );

	void conductor_end ( conductor& state, sound::mixer& mixer, float seconds );

	void conductor_layer ( conductor& state, sound::mixer& mixer, const stock::text& name, float decibels, float seconds, sound::score_align align );

	float conductor_level_of ( const conductor& state, int32_t part, const sound::score_layer& layer );

	int64_t conductor_when ( const conductor& state, const sound::mixer& mixer, sound::score_align align );

	bool conductor_align ( const char* named, sound::score_align& out );

	sound::score_place conductor_find ( const conductor& state, const sound::mixer& mixer, int64_t frame );

	conductor_place conductor_look ( const conductor& state, const sound::mixer& mixer );

	void conductor_follow ( conductor& state, sound::mixer& mixer, const stock::text& root, stock::text& why );

	void conductor_stop ( conductor& state );

}