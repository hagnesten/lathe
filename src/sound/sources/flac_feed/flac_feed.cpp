#include "sound/sources/flac_feed/flac_feed.h"
#include "stock/essentials/basics/basics.h"

bool sound::flac_feed_open ( flac_feed& feed, stock::list < uint8_t >& bytes, stock::text& why ) {

	int64_t body = 0;

	feed.bytes = stock::move ( bytes );

	if ( !flac_describe ( feed.bytes.data ( ), feed.bytes.count ( ), feed.facts, body ) ) {

		why = stock::text ( "the FLAC file's header is damaged" );

		return false;

	}

	feed.marks.push ( { 0, body * 8 } );
	flac_feed_seek ( feed, 0 );

	return true;

}

bool sound::flac_feed_next ( flac_feed& feed ) {

	int64_t next = feed.block_at + feed.block.frames;
	int64_t bits = feed.from.at;

	if ( bits >= feed.from.size * 8 || !flac_frame ( feed.from, feed.facts, feed.block ) ) {

		feed.block.frames = 0;
		feed.from.at = feed.from.size * 8;

		return false;

	}

	feed.block_at = next;
	feed.used = 0;

	if ( next - feed.marks.back ( ).frame >= FLAC_FEED_MARK_EVERY )
		feed.marks.push ( { next, bits } );

	return true;

}

void sound::flac_feed_seek ( flac_feed& feed, int64_t frame ) {

	int32_t mark = feed.marks.count ( ) - 1;

	while ( mark > 0 && feed.marks [ mark ].frame > frame )
		mark--;

	feed.from = bit_reader { feed.bytes.data ( ), feed.bytes.count ( ), feed.marks [ mark ].bits };
	feed.block_at = feed.marks [ mark ].frame;
	feed.block.frames = 0;
	feed.used = 0;

	while ( flac_feed_next ( feed ) && feed.block_at + feed.block.frames <= frame )
		feed.used = 0;

	feed.used = feed.block.frames > 0 ? static_cast < int32_t > ( frame - feed.block_at ) : 0;

}

int32_t sound::flac_feed_read ( flac_feed& feed, float* const* planes, int32_t count ) {

	int32_t done = 0;

	while ( done < count && ( feed.used < feed.block.frames || flac_feed_next ( feed ) ) ) {

		int32_t part = stock::min ( count - done, feed.block.frames - feed.used );
		float scale = 1.0f / static_cast < float > ( 1ll << ( feed.block.bits - 1 ) );

		for ( int32_t c = 0; c < feed.facts.channels; c++ )
			for ( int32_t i = 0; i < part; i++ )
				planes [ c ] [ done + i ] = static_cast < float > ( feed.block.samples [ c ] [ feed.used + i ] ) * scale;

		feed.used += part;
		done += part;

	}

	return done;

}