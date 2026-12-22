#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "sound/sources/clip/clip.h"
#include "sound/songs/bank/bank.h"
#include "sound/songs/notes/notes.h"
#include "sound/songs/synth/synth.h"

#define SONG_FEED_TAIL_SECONDS 10
#define SONG_FEED_CLIP_SECONDS 600

namespace sound {

	struct song_feed {

		note_song song;
		instrument_bank bank;
		song_synth synth;
		int64_t frame = 0;
		int64_t last = 0;
		int32_t next = 0;

		song_feed ( ) = default;

		song_feed ( const song_feed& ) = delete;

		song_feed& operator = ( const song_feed& ) = delete;

	};

	bool song_feed_open ( song_feed& feed, const stock::list < uint8_t >& song, stock::list < uint8_t >& bank, int32_t rate, stock::text& why );

	int64_t song_feed_frame ( const song_feed& feed, double second );

	void song_feed_seek ( song_feed& feed, int64_t frame, bool around );

	int32_t song_feed_read ( song_feed& feed, float* const* planes, int32_t count );

	bool song_feed_clip ( song_feed& feed, clip& out );

}