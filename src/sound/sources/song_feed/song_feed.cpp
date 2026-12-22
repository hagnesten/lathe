#include "sound/sources/song_feed/song_feed.h"
#include "stock/essentials/basics/basics.h"
#include "stock/math/scalar/scalar.h"
#include "stock/memory/bytes/bytes.h"

bool sound::song_feed_open ( song_feed& feed, const stock::list < uint8_t >& song, stock::list < uint8_t >& bank, int32_t rate, stock::text& why ) {

	if ( !notes_read ( song.data ( ), song.count ( ), feed.song, why ) || !bank_read ( bank, feed.bank, why ) )
		return false;

	synth_start ( feed.synth, feed.bank, rate );
	feed.last = song_feed_frame ( feed, feed.song.seconds );
	song_feed_seek ( feed, 0, false );

	return true;

}

int64_t sound::song_feed_frame ( const song_feed& feed, double second ) {

	return stock::round_to_int64 ( second * feed.synth.rate );

}

void sound::song_feed_seek ( song_feed& feed, int64_t frame, bool around ) {

	int32_t playing [ NOTES_CHANNELS ] [ 128 ] = { };

	if ( around )
		synth_rest ( feed.synth );
	else
		synth_start ( feed.synth, feed.bank, feed.synth.rate );

	feed.frame = frame;
	feed.next = 0;

	while ( feed.next < feed.song.events.count ( ) && song_feed_frame ( feed, feed.song.events [ feed.next ].second ) < frame ) {

		const note_event& one = feed.song.events [ feed.next++ ];

		if ( one.act == note_act::ON )
			playing [ one.channel ] [ one.which ] = one.value;
		else if ( one.act == note_act::OFF )
			playing [ one.channel ] [ one.which ] = 0;
		else
			synth_take ( feed.synth, one );

	}

	for ( int32_t c = 0; c < NOTES_CHANNELS; c++ )
		for ( int32_t k = 0; k < 128; k++ )
			if ( playing [ c ] [ k ] > 0 && c != NOTES_DRUMS )
				synth_press ( feed.synth, c, k, playing [ c ] [ k ] );

}

int32_t sound::song_feed_read ( song_feed& feed, float* const* planes, int32_t count ) {

	const stock::list < note_event >& events = feed.song.events;
	int32_t done = 0;

	for ( int32_t c = 0; c < 2; c++ )
		stock::bytes_zero ( planes [ c ], count * static_cast < int64_t > ( sizeof ( float ) ) );

	while ( done < count ) {

		while ( feed.next < events.count ( ) && song_feed_frame ( feed, events [ feed.next ].second ) <= feed.frame )
			synth_take ( feed.synth, events [ feed.next++ ] );

		if ( feed.frame >= feed.last && ( !synth_sounds ( feed.synth ) || feed.frame >= feed.last + static_cast < int64_t > ( SONG_FEED_TAIL_SECONDS ) * feed.synth.rate ) )
			break;

		int64_t until = feed.next < events.count ( ) ? song_feed_frame ( feed, events [ feed.next ].second ) : feed.frame < feed.last ? feed.last : feed.frame + SYNTH_BLOCK;
		int32_t part = static_cast < int32_t > ( stock::min ( until - feed.frame, static_cast < int64_t > ( stock::min ( count - done, SYNTH_BLOCK ) ) ) );

		if ( feed.frame == feed.last )
			synth_rest ( feed.synth );

		synth_run ( feed.synth, planes [ 0 ] + done, planes [ 1 ] + done, part );
		feed.frame += part;
		done += part;

	}

	return done;

}

bool sound::song_feed_clip ( song_feed& feed, clip& out ) {

	int32_t rate = feed.synth.rate;
	int32_t most = static_cast < int32_t > ( stock::min ( feed.last + static_cast < int64_t > ( SONG_FEED_TAIL_SECONDS ) * rate, static_cast < int64_t > ( SONG_FEED_CLIP_SECONDS ) * rate ) );
	clip whole;

	if ( !whole.make ( 2, rate, most ) )
		return false;

	float* planes [ 2 ] = { whole.plane ( 0 ), whole.plane ( 1 ) };

	song_feed_seek ( feed, 0, false );

	int32_t frames = song_feed_read ( feed, planes, most );

	if ( frames == 0 || !out.make ( 2, rate, frames ) )
		return false;

	for ( int32_t c = 0; c < 2; c++ )
		stock::bytes_copy ( out.plane ( c ), whole.plane ( c ), frames * static_cast < int64_t > ( sizeof ( float ) ) );

	out.set_loop ( static_cast < int32_t > ( stock::min ( song_feed_frame ( feed, feed.song.loop_start ), static_cast < int64_t > ( frames - 1 ) ) ), static_cast < int32_t > ( stock::min ( song_feed_frame ( feed, feed.song.loop_end ), static_cast < int64_t > ( frames ) ) ) );

	return true;

}