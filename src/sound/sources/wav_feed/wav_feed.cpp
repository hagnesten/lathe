#include "sound/sources/wav_feed/wav_feed.h"
#include "stock/essentials/endian/endian.h"
#include "stock/essentials/basics/basics.h"
#include "stock/memory/bytes/bytes.h"

bool sound::wav_feed_open ( wav_feed& feed, const os::file& from, stock::text& why ) {

	uint8_t head [ 12 ] = { };
	int64_t size = 0;
	int64_t got = 0;

	feed = wav_feed ( );

	if ( from.size ( size ) != os::file_error::NONE || from.read_at ( 0, head, 12, got ) != os::file_error::NONE || got != 12 || stock::read_le32 ( head ) != 0x46464952u || stock::read_le32 ( head + 8 ) != 0x45564157u ) {

		why = stock::text ( "it is not a WAV file" );

		return false;

	}

	int64_t end = stock::min ( size, static_cast < int64_t > ( stock::read_le32 ( head + 4 ) ) + 8 );
	int64_t at = 12;
	int64_t data_size = 0;
	int64_t counted = -1;
	bool have_format = false;
	bool have_data = false;

	while ( at + 8 <= end ) {

		uint8_t chunk_head [ 8 ] = { };

		if ( from.read_at ( at, chunk_head, 8, got ) != os::file_error::NONE || got != 8 )
			break;

		uint32_t name = stock::read_le32 ( chunk_head );
		uint32_t chunk = stock::read_le32 ( chunk_head + 4 );
		int64_t body = at + 8;
		int64_t room = end - body;

		if ( name == 0x20746D66u ) {

			bool fits = !have_format && chunk <= room && chunk <= WAV_FEED_FORMAT_MOST;

			feed.described.resize ( fits ? static_cast < int32_t > ( chunk ) : 0 );

			if ( !fits || from.read_at ( body, feed.described.data ( ), chunk, got ) != os::file_error::NONE || got != chunk ) {

				why = stock::text ( "its format is damaged" );

				return false;

			}

			wav_status read = wav_read_format ( feed.described.data ( ), chunk, feed.format );

			if ( read != wav_status::OK ) {

				why = stock::text ( wav_status_name ( read ) );

				return false;

			}

			have_format = true;

		} else if ( name == 0x61746164u ) {

			if ( !have_format ) {

				why = stock::text ( "its samples come before their format" );

				return false;

			}

			feed.data_at = body;
			data_size = stock::min ( static_cast < int64_t > ( chunk ), room );
			have_data = true;

		} else if ( name == 0x74636166u && chunk >= 4 && chunk <= room ) {

			uint8_t fact [ 4 ] = { };

			if ( from.read_at ( body, fact, 4, got ) == os::file_error::NONE && got == 4 )
				counted = stock::read_le32 ( fact );

		} else if ( name == 0x6C706D73u && chunk <= room && chunk >= 60 && chunk <= 4096 ) {

			uint8_t loop [ 60 ] = { };

			if ( from.read_at ( body, loop, 60, got ) == os::file_error::NONE && got == 60 && stock::read_le32 ( loop + 28 ) != 0 ) {

				uint32_t start = stock::read_le32 ( loop + 36 + 8 );
				uint32_t last = stock::read_le32 ( loop + 36 + 12 );

				if ( last < 0x7FFFFFFFu ) {

					feed.loop_start = start;
					feed.loop_end = static_cast < int64_t > ( last ) + 1;

				}

			}

		}

		at = body + static_cast < int64_t > ( chunk ) + ( chunk & 1u );

	}

	if ( !have_format || !have_data ) {

		why = stock::text ( "it has no format or no samples" );

		return false;

	}

	feed.frames = data_size / feed.format.block * feed.format.block_frames;

	if ( feed.format.block_frames > 1 && counted >= 0 )
		feed.frames = stock::min ( feed.frames, counted );

	if ( feed.loop_start < 0 || feed.loop_end <= feed.loop_start || feed.loop_end > feed.frames ) {

		feed.loop_start = 0;
		feed.loop_end = 0;

	}

	if ( feed.frames <= 0 ) {

		why = stock::text ( "it holds no sound" );

		return false;

	}

	return true;

}

bool sound::wav_feed_unpack ( wav_feed& feed, const os::file& from, int64_t block ) {

	int64_t got = 0;

	if ( feed.block_at == block )
		return true;

	feed.block_at = -1;
	feed.bytes.resize ( feed.format.block );

	if ( !feed.block.samples && !feed.block.make ( feed.format.channels, feed.format.sample_rate, feed.format.block_frames ) )
		return false;

	if ( from.read_at ( feed.data_at + block * feed.format.block, feed.bytes.data ( ), feed.format.block, got ) != os::file_error::NONE || got != feed.format.block )
		return false;

	if ( !wav_unpack ( feed.bytes.data ( ), feed.format, feed.block ) )
		return false;

	feed.block_at = block;

	return true;

}

int32_t sound::wav_feed_read_packed ( wav_feed& feed, const os::file& from, int64_t frame, float* const* planes, int32_t count ) {

	int32_t done = 0;

	count = static_cast < int32_t > ( stock::min ( static_cast < int64_t > ( count ), feed.frames - frame ) );

	while ( done < count && wav_feed_unpack ( feed, from, ( frame + done ) / feed.format.block_frames ) ) {

		int32_t inside = static_cast < int32_t > ( ( frame + done ) % feed.format.block_frames );
		int32_t part = stock::min ( count - done, feed.format.block_frames - inside );

		for ( int32_t c = 0; c < feed.format.channels; c++ )
			stock::bytes_copy ( planes [ c ] + done, feed.block.plane ( c ) + inside, static_cast < int64_t > ( part ) * static_cast < int64_t > ( sizeof ( float ) ) );

		done += part;

	}

	return done;

}

int32_t sound::wav_feed_read ( wav_feed& feed, const os::file& from, int64_t frame, float* const* planes, int32_t count ) {

	if ( frame < 0 || frame >= feed.frames || count <= 0 )
		return 0;

	if ( feed.format.code == WAV_FORMAT_MICROSOFT || feed.format.code == WAV_FORMAT_IMA )
		return wav_feed_read_packed ( feed, from, frame, planes, count );

	int32_t block = feed.format.block;
	int32_t width = feed.format.bits / 8;
	int32_t most = WAV_FEED_READ_MOST / block;
	int32_t done = 0;

	count = static_cast < int32_t > ( stock::min ( static_cast < int64_t > ( count ), feed.frames - frame ) );

	if ( most < 1 )
		most = 1;

	while ( done < count ) {

		int32_t part = stock::min ( count - done, most );
		int64_t wanted = static_cast < int64_t > ( part ) * block;
		int64_t got = 0;

		feed.bytes.resize ( static_cast < int32_t > ( wanted ) );

		if ( from.read_at ( feed.data_at + ( frame + done ) * block, feed.bytes.data ( ), wanted, got ) != os::file_error::NONE || got < block )
			break;

		part = static_cast < int32_t > ( got / block );

		const uint8_t* bytes = feed.bytes.data ( );

		for ( int32_t c = 0; c < feed.format.channels; c++ )
			for ( int32_t i = 0; i < part; i++ )
				planes [ c ] [ done + i ] = wav_sample ( bytes + static_cast < int64_t > ( i ) * block + c * width, feed.format.bits, feed.format.code );

		done += part;

	}

	return done;

}