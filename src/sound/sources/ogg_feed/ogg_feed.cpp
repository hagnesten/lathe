#include "sound/sources/ogg_feed/ogg_feed.h"
#include "stock/essentials/endian/endian.h"
#include "stock/essentials/basics/basics.h"
#include "stock/memory/bytes/bytes.h"

bool sound::ogg_feed_open ( ogg_feed& feed, const supply& from, stock::text& why ) {

	uint8_t mark [ 4 ] = { };
	int64_t got = 0;

	feed = ogg_feed ( );

	if ( from.size ( feed.file_size ) != os::file_error::NONE || feed.file_size < OGG_HEADER || from.read_at ( 0, mark, 4, got ) != os::file_error::NONE || got != 4 || mark [ 0 ] != 'O' || mark [ 1 ] != 'g' || mark [ 2 ] != 'g' || mark [ 3 ] != 'S' ) {

		why = stock::text ( "it is not an Ogg file" );

		return false;

	}

	if ( ogg_feed_heads ( feed, from, 1 ) && feed.packets [ 0 ].size >= 8 && stock::bytes_equal ( feed.bytes.data ( ) + feed.packets [ 0 ].from, "OpusHead", 8 ) )
		return ogg_feed_open_opus ( feed, from, why );

	if ( !ogg_feed_heads ( feed, from, OGG_FEED_HEADS ) ) {

		why = stock::text ( "the Ogg file has fewer than the three Vorbis headers" );

		return false;

	}

	const uint8_t* base = feed.bytes.data ( );
	const ogg_packet* heads = feed.packets.data ( );

	if ( !decoding_start ( feed.decoder, base + heads [ 0 ].from, heads [ 0 ].size, base + heads [ 1 ].from, heads [ 1 ].size, base + heads [ 2 ].from, heads [ 2 ].size, why ) )
		return false;

	feed.serial = feed.pager.serial;
	feed.next = OGG_FEED_HEADS;
	ogg_feed_tail ( feed, from );

	return true;

}

bool sound::ogg_feed_heads ( ogg_feed& feed, const supply& from, int32_t count ) {

	int64_t granule = -1;

	while ( feed.packets.count ( ) < count )
		if ( !ogg_feed_take ( feed, from, granule ) )
			return false;

	return true;

}

bool sound::ogg_feed_open_opus ( ogg_feed& feed, const supply& from, stock::text& why ) {

	vorbis_setup& facts = feed.decoder.setup;
	int64_t granule = -1;

	if ( !opus_start ( feed.reading, feed.bytes.data ( ) + feed.packets [ 0 ].from, feed.packets [ 0 ].size, why ) )
		return false;

	why = stock::text ( "the Opus stream holds no sound" );

	if ( !ogg_feed_heads ( feed, from, OGG_FEED_OPUS_HEADS ) )
		return false;

	const ogg_packet& tags = feed.packets [ 1 ];

	if ( tags.size >= 8 && stock::bytes_equal ( feed.bytes.data ( ) + tags.from, "OpusTags", 8 ) )
		setup_loops ( feed.bytes.data ( ) + tags.from, tags.size, 8, facts );

	feed.opus = true;
	feed.serial = feed.pager.serial;
	feed.next = OGG_FEED_OPUS_HEADS;
	facts.channels = feed.reading.layout.channels;
	facts.sample_rate = OPUS_RATE;
	ogg_feed_tail ( feed, from );

	while ( granule < 0 && ogg_feed_take ( feed, from, granule ) )
		while ( feed.next < feed.packets.count ( ) )
			ogg_feed_decode ( feed );

	if ( granule < 0 || feed.reading.frames == 0 )
		return false;

	feed.origin = stock::max < int64_t > ( granule - feed.reading.frames, 0 ) + feed.reading.layout.skip;
	feed.total = feed.total < 0 ? -1 : stock::max < int64_t > ( feed.total - feed.origin, 0 );
	ogg_feed_seek ( feed, from, 0 );
	why = stock::text ( );

	return true;

}

stock::list < stock::list < float > >& sound::ogg_feed_planes ( ogg_feed& feed ) {

	return feed.opus ? feed.reading.planes : feed.decoder.planes;

}

int32_t sound::ogg_feed_ready ( ogg_feed& feed ) {

	const stock::list < stock::list < float > >& planes = ogg_feed_planes ( feed );

	return planes.empty ( ) ? 0 : planes [ 0 ].count ( ) - feed.pending;

}

int64_t sound::ogg_feed_decoded ( const ogg_feed& feed ) {

	return feed.opus ? feed.reading.frames : feed.decoder.frames;

}

int64_t sound::ogg_feed_sync ( ogg_feed& feed, const supply& from, int64_t start ) {

	while ( start >= 0 && start + 4 <= feed.file_size ) {

		int64_t wanted = stock::min ( static_cast < int64_t > ( OGG_FEED_WINDOW ), feed.file_size - start );
		int64_t got = 0;

		feed.look.resize ( static_cast < int32_t > ( wanted ) );

		if ( from.read_at ( start, feed.look.data ( ), wanted, got ) != os::file_error::NONE || got < 4 )
			return feed.file_size;

		const uint8_t* bytes = feed.look.data ( );

		for ( int64_t i = 0; i + 4 <= got; i++ )
			if ( bytes [ i ] == 'O' && bytes [ i + 1 ] == 'g' && bytes [ i + 2 ] == 'g' && bytes [ i + 3 ] == 'S' )
				return start + i;

		start += got - 3;

	}

	return feed.file_size;

}

bool sound::ogg_feed_page ( ogg_feed& feed, const supply& from, int64_t& page_at, int64_t& granule ) {

	uint8_t head [ OGG_HEADER + 255 ] = { };
	int64_t got = 0;

	while ( feed.file_at >= 0 && feed.file_at + OGG_HEADER <= feed.file_size ) {

		int64_t at = feed.file_at;
		bool fine = from.read_at ( at, head, OGG_HEADER, got ) == os::file_error::NONE && got == OGG_HEADER && head [ 4 ] == 0;
		int32_t segments = fine ? head [ 26 ] : 0;
		int64_t length = OGG_HEADER + segments;

		fine = fine && at + length <= feed.file_size && ( segments == 0 || ( from.read_at ( at + OGG_HEADER, head + OGG_HEADER, segments, got ) == os::file_error::NONE && got == segments ) );

		for ( int32_t i = 0; fine && i < segments; i++ )
			length += head [ OGG_HEADER + i ];

		fine = fine && at + length <= feed.file_size;

		if ( fine ) {

			feed.page.resize ( static_cast < int32_t > ( length ) );
			fine = from.read_at ( at, feed.page.data ( ), length, got ) == os::file_error::NONE && got == length && ogg_page_crc ( feed.page.data ( ), length ) == stock::read_le32 ( feed.page.data ( ) + 22 );

		}

		if ( !fine ) {

			feed.file_at = ogg_feed_sync ( feed, from, at + 1 );

			continue;

		}

		page_at = at;
		granule = static_cast < int64_t > ( stock::read_le64 ( feed.page.data ( ) + 6 ) );
		feed.page_serial = stock::read_le32 ( feed.page.data ( ) + 14 );
		feed.file_at = at + length;

		return true;

	}

	return false;

}

bool sound::ogg_feed_take ( ogg_feed& feed, const supply& from, int64_t& granule ) {

	int64_t page_at = 0;
	int64_t read = -1;

	granule = -1;

	if ( feed.pager.ended || !ogg_feed_page ( feed, from, page_at, read ) )
		return false;

	int32_t before = feed.packets.count ( );

	if ( ogg_take ( feed.pager, feed.page.data ( ), feed.bytes, feed.packets ) && feed.packets.count ( ) > before )
		granule = read;

	if ( feed.pager.ended )
		feed.file_at = feed.file_size;

	return true;

}

void sound::ogg_feed_decode ( ogg_feed& feed ) {

	if ( feed.next >= feed.packets.count ( ) )
		return;

	const ogg_packet one = feed.packets [ feed.next++ ];

	if ( feed.heads > 0 ) {

		feed.heads--;

		return;

	}

	if ( feed.opus )
		opus_next ( feed.reading, feed.bytes.data ( ) + one.from, one.size );
	else
		decoding_packet ( feed.decoder, feed.bytes.data ( ) + one.from, one.size );

}

bool sound::ogg_feed_more ( ogg_feed& feed, const supply& from ) {

	int64_t granule = -1;

	while ( ogg_feed_ready ( feed ) <= 0 ) {

		ogg_feed_drop ( feed );

		if ( feed.next < feed.packets.count ( ) ) {

			ogg_feed_decode ( feed );

			continue;

		}

		ogg_feed_compact ( feed );

		if ( feed.done || !ogg_feed_take ( feed, from, granule ) ) {

			feed.done = true;

			return false;

		}

	}

	return true;

}

int32_t sound::ogg_feed_read ( ogg_feed& feed, const supply& from, float* const* planes, int32_t count ) {

	int32_t done = 0;
	int32_t channels = feed.decoder.setup.channels;
	bool mixed = feed.opus && feed.reading.layout.family != 1;

	while ( done < count ) {

		if ( feed.total >= 0 && feed.produced >= feed.total && feed.skip == 0 )
			break;

		if ( !ogg_feed_more ( feed, from ) )
			break;

		int32_t ready = ogg_feed_ready ( feed );

		if ( feed.skip > 0 ) {

			int32_t dropped = static_cast < int32_t > ( stock::min ( static_cast < int64_t > ( ready ), feed.skip ) );

			feed.pending += dropped;
			feed.skip -= dropped;
			feed.produced += dropped;

			continue;

		}

		int64_t wanted = stock::min ( static_cast < int64_t > ( ready ), static_cast < int64_t > ( count - done ) );

		if ( feed.total >= 0 )
			wanted = stock::min ( wanted, feed.total - feed.produced );

		int32_t taken = static_cast < int32_t > ( wanted );

		for ( int32_t c = 0; c < channels; c++ )
			stock::bytes_copy ( planes [ mixed ? c : setup_channel ( channels, c ) ] + done, ogg_feed_planes ( feed ) [ c ].data ( ) + feed.pending, static_cast < int64_t > ( taken ) * static_cast < int64_t > ( sizeof ( float ) ) );

		feed.pending += taken;
		feed.produced += taken;
		done += taken;

	}

	return done;

}

void sound::ogg_feed_rewind ( ogg_feed& feed, int64_t page_at ) {

	feed.pager = ogg_pager ( );

	if ( page_at > 0 ) {

		feed.pager.chosen = true;
		feed.pager.serial = feed.serial;

	}

	feed.bytes.clear ( );
	feed.packets.clear ( );
	feed.next = 0;
	feed.heads = page_at > 0 ? 0 : feed.opus ? OGG_FEED_OPUS_HEADS : OGG_FEED_HEADS;
	decoding_restart ( feed.decoder );
	opus_restart ( feed.reading );
	feed.pending = 0;
	feed.skip = 0;
	feed.produced = -feed.reading.layout.skip;
	feed.done = false;
	feed.file_at = page_at;

}

void sound::ogg_feed_seek ( ogg_feed& feed, const supply& from, int64_t wanted ) {

	int64_t limit = wanted + feed.origin - ( feed.opus ? OGG_FEED_OPUS_LEAD : 0 );

	for ( int32_t tries = 0; wanted > 0 && limit >= 0 && tries < OGG_FEED_TRIES; tries++ ) {

		int64_t page_at = ogg_feed_find ( feed, from, limit );

		if ( page_at <= 0 )
			break;

		ogg_feed_rewind ( feed, page_at );

		int64_t granule = -1;
		int64_t first = -1;
		bool placed = false;

		while ( ogg_feed_take ( feed, from, granule ) ) {

			while ( feed.next < feed.packets.count ( ) )
				ogg_feed_decode ( feed );

			if ( first < 0 && granule >= 0 )
				first = granule;

			if ( granule >= 0 && ogg_feed_decoded ( feed ) > 0 ) {

				placed = !feed.pager.ended;

				break;

			}

			ogg_feed_compact ( feed );

		}

		int64_t start = placed ? granule - ogg_feed_decoded ( feed ) - feed.origin : -1;

		if ( placed && start >= 0 && start <= wanted ) {

			feed.produced = start;
			feed.skip = wanted - start;

			return;

		}

		limit = ( first >= 0 ? first : limit ) - 1;

	}

	ogg_feed_rewind ( feed, 0 );
	feed.skip = wanted - feed.produced;

}

int64_t sound::ogg_feed_find ( ogg_feed& feed, const supply& from, int64_t frame ) {

	int64_t low = 0;
	int64_t high = feed.file_size;
	int64_t best = -1;
	int64_t page_at = 0;
	int64_t granule = -1;

	while ( high - low > OGG_FEED_WINDOW ) {

		int64_t middle = low + ( high - low ) / 2;
		bool found = false;

		feed.file_at = middle;

		while ( ogg_feed_page ( feed, from, page_at, granule ) && page_at < high ) {

			if ( feed.page_serial == feed.serial && granule >= 0 ) {

				found = true;

				break;

			}

		}

		if ( found && granule <= frame ) {

			best = granule > 0 ? page_at : best;
			low = page_at;

		} else {

			high = middle;

		}

	}

	feed.file_at = low;

	while ( ogg_feed_page ( feed, from, page_at, granule ) ) {

		if ( feed.page_serial != feed.serial || granule < 0 )
			continue;

		if ( granule > frame )
			break;

		best = granule > 0 ? page_at : best;

	}

	return best;

}

void sound::ogg_feed_tail ( ogg_feed& feed, const supply& from ) {

	int64_t kept = feed.file_at;
	int64_t page_at = 0;
	int64_t granule = -1;

	feed.total = -1;
	feed.file_at = ogg_feed_sync ( feed, from, stock::max ( static_cast < int64_t > ( 0 ), feed.file_size - OGG_FEED_WINDOW ) );

	while ( ogg_feed_page ( feed, from, page_at, granule ) ) {

		if ( feed.page_serial != feed.serial )
			continue;

		if ( granule >= 0 )
			feed.total = granule;

		if ( feed.page [ 5 ] & OGG_LAST )
			break;

	}

	feed.file_at = kept;

}

void sound::ogg_feed_compact ( ogg_feed& feed ) {

	if ( feed.next < feed.packets.count ( ) )
		return;

	int32_t keep = feed.pager.open ? static_cast < int32_t > ( feed.pager.growing.from ) : feed.bytes.count ( );

	if ( keep > 0 ) {

		int32_t rest = feed.bytes.count ( ) - keep;

		if ( rest > 0 )
			stock::bytes_move ( feed.bytes.data ( ), feed.bytes.data ( ) + keep, rest );

		feed.bytes.resize ( rest );

		if ( feed.pager.open )
			feed.pager.growing.from = 0;

	}

	feed.packets.clear ( );
	feed.next = 0;

}

void sound::ogg_feed_drop ( ogg_feed& feed ) {

	if ( ogg_feed_ready ( feed ) > 0 )
		return;

	for ( stock::list < float >& plane : ogg_feed_planes ( feed ) )
		plane.clear ( );

	feed.pending = 0;

}