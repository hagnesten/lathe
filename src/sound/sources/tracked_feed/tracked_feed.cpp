#include "sound/sources/tracked_feed/tracked_feed.h"
#include "stock/math/scalar/scalar.h"
#include "stock/memory/bytes/bytes.h"

bool sound::tracked_feed_open ( tracked_feed& feed, const stock::list < uint8_t >& bytes, int32_t rate, stock::text& why ) {

	if ( !tracked_read ( bytes.data ( ), bytes.count ( ), feed.song, why ) )
		return false;

	player_start ( feed.player, feed.song, rate );
	tracked_feed_measure ( feed );
	tracked_feed_seek ( feed, 0, false );

	return true;

}

void sound::tracked_feed_measure ( tracked_feed& feed ) {

	tracked_player& player = feed.player;
	int64_t most = static_cast < int64_t > ( TRACKED_FEED_SECONDS ) * player.rate;

	do {

		feed.last = player.frame;
		player_tick ( player );
		player.frame = player.until;

	} while ( player.around < 0 && player.frame < most );

	feed.loop_start = stock::max ( player.around, static_cast < int64_t > ( 0 ) );

}

void sound::tracked_feed_seek ( tracked_feed& feed, int64_t frame, bool around ) {

	tracked_player& player = feed.player;

	if ( around && feed.frame == feed.last && frame == feed.loop_start ) {

		feed.frame = frame;

		return;

	}

	player_start ( player, feed.song, player.rate );
	feed.frame = stock::min ( frame, feed.last );
	player.silent = true;

	while ( player.frame < feed.frame )
		player_run ( player, nullptr, nullptr, static_cast < int32_t > ( stock::min ( feed.frame - player.frame, static_cast < int64_t > ( player.rate ) ) ) );

	player.silent = false;

}

int32_t sound::tracked_feed_read ( tracked_feed& feed, float* const* planes, int32_t count ) {

	bool over = feed.frame >= feed.last;
	int32_t got = static_cast < int32_t > ( stock::min ( static_cast < int64_t > ( count ), feed.last + ( over ? TRACKED_FALL : 0 ) - feed.frame ) );

	for ( int32_t c = 0; c < 2; c++ )
		stock::bytes_zero ( planes [ c ], count * static_cast < int64_t > ( sizeof ( float ) ) );

	if ( feed.frame == feed.last && got > 0 )
		player_rest ( feed.player );

	player_run ( feed.player, planes [ 0 ], planes [ 1 ], got );
	feed.frame += got;

	return got;

}