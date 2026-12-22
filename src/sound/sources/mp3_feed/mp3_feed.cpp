#include "sound/sources/mp3_feed/mp3_feed.h"
#include "stock/essentials/basics/basics.h"
#include "stock/memory/allocator/allocator.h"
#include "stock/memory/bytes/bytes.h"

sound::mp3_feed::~mp3_feed ( ) {

	mp3_feed_close ( *this );

}

void sound::mp3_feed_close ( mp3_feed& feed ) {

	stock::destroy ( feed.reader );
	feed.reader = nullptr;
	feed.bytes = stock::list < uint8_t > ( );
	feed.places = stock::list < int32_t > ( );

}

bool sound::mp3_feed_open ( mp3_feed& feed, stock::list < uint8_t >& bytes, stock::text& why ) {

	mp3_feed_close ( feed );
	feed.bytes = stock::move ( bytes );
	feed.trim = mp3_trim ( );

	const uint8_t* all = feed.bytes.data ( );
	int64_t size = feed.bytes.count ( );
	mp3_frame frame;
	int64_t at = mp3_frame_find ( all, size, mp3_skip_tags ( all, size ), mp3_frame ( ), frame );

	feed.like = frame;

	if ( at >= 0 && mp3_trim_read ( all + at, frame, feed.trim ) )
		at = mp3_frame_find ( all, size, at + frame.bytes, feed.like, frame );

	while ( at >= 0 ) {

		feed.places.push ( static_cast < int32_t > ( at ) );
		at = mp3_frame_find ( all, size, at + frame.bytes, feed.like, frame );

	}

	feed.each = feed.like.granules * MP3_LINES;
	feed.total = static_cast < int64_t > ( feed.places.count ( ) ) * feed.each - feed.trim.front - feed.trim.back;

	if ( feed.places.empty ( ) || feed.total <= 0 ) {

		why = stock::text ( "the MP3 file holds no layer III sound" );

		return false;

	}

	feed.reader = stock::create < mp3_reader > ( stock::memory_tag::SOUND );
	mp3_tables_make ( feed.reader->tables );
	mp3_waves_make ( feed.reader->waves );
	mp3_feed_seek ( feed, 0 );

	return true;

}

bool sound::mp3_feed_next ( mp3_feed& feed ) {

	mp3_frame frame;
	float* planes [ 2 ] = { feed.samples [ 0 ], feed.samples [ 1 ] };

	if ( feed.next >= feed.places.count ( ) )
		return false;

	const uint8_t* bytes = feed.bytes.data ( ) + feed.places [ feed.next ];

	mp3_frame_read ( bytes, feed.bytes.count ( ) - feed.places [ feed.next ], frame );
	mp3_frame_decode ( *feed.reader, bytes, frame, planes );
	feed.next++;
	feed.have = feed.each;
	feed.used = 0;

	return true;

}

void sound::mp3_feed_seek ( mp3_feed& feed, int64_t frame ) {

	int64_t wanted = frame + feed.trim.front;
	int32_t target = static_cast < int32_t > ( stock::min ( wanted / feed.each, static_cast < int64_t > ( feed.places.count ( ) ) ) );
	int32_t from = stock::max ( target - MP3_FEED_LEAD, 0 );

	for ( int32_t kept = 0; from > 0 && kept < MP3_BACK_MOST; from-- )
		kept += stock::max ( feed.places [ from ] - feed.places [ from - 1 ] - feed.like.head_bytes - feed.like.side_bytes, 0 );

	feed.reader->packed.clear ( );
	stock::bytes_zero ( feed.reader->voices, sizeof ( feed.reader->voices ) );
	feed.next = from;
	feed.have = 0;

	while ( feed.next <= target && mp3_feed_next ( feed ) )
		feed.used = 0;

	feed.used = target < feed.places.count ( ) ? static_cast < int32_t > ( wanted - static_cast < int64_t > ( target ) * feed.each ) : feed.have;

}

int32_t sound::mp3_feed_read ( mp3_feed& feed, float* const* planes, int32_t count ) {

	int32_t done = 0;

	while ( done < count && ( feed.used < feed.have || mp3_feed_next ( feed ) ) ) {

		int32_t part = stock::min ( count - done, feed.have - feed.used );

		for ( int32_t c = 0; c < feed.like.channels; c++ )
			stock::bytes_copy ( planes [ c ] + done, feed.samples [ c ] + feed.used, part * static_cast < int64_t > ( sizeof ( float ) ) );

		feed.used += part;
		done += part;

	}

	return done;

}