#include "sound/formats/flac/reading/reading.h"
#include "sound/formats/ogg/ogg.h"
#include "stock/essentials/basics/basics.h"
#include "stock/memory/bytes/bytes.h"

bool sound::flac_is ( const uint8_t* bytes, int64_t size ) {

	return bytes && size >= 4 && stock::bytes_equal ( bytes, "fLaC", 4 );

}

bool sound::flac_in_ogg ( const uint8_t* bytes, int64_t size ) {

	return bytes && size >= OGG_HEADER + 6 && stock::bytes_equal ( bytes, "OggS", 4 ) && bytes [ OGG_HEADER - 1 ] == 1 && stock::bytes_equal ( bytes + OGG_HEADER + 1, "\x7f" "FLAC", 5 );

}

bool sound::flac_describe ( const uint8_t* bytes, int64_t size, flac_facts& out, int64_t& body ) {

	bool last = false;

	body = 4;

	while ( !last ) {

		if ( size - body < 4 )
			return false;

		int32_t kind = bytes [ body ] & 0x7f;
		int64_t length = bytes [ body + 1 ] << 16 | bytes [ body + 2 ] << 8 | bytes [ body + 3 ];

		last = ( bytes [ body ] & 0x80 ) != 0;
		body += 4;

		if ( length > size - body || ( kind == 0 && length != FLAC_FACTS_BYTES ) )
			return false;

		if ( kind == 0 ) {

			bit_reader from { bytes + body, length, 80 };

			out.sample_rate = static_cast < int32_t > ( bits_take ( from, 20 ) );
			out.channels = static_cast < int32_t > ( bits_take ( from, 3 ) ) + 1;
			out.bits = static_cast < int32_t > ( bits_take ( from, 5 ) ) + 1;
			out.frames = static_cast < int64_t > ( bits_take ( from, 4 ) ) << 32;
			out.frames |= bits_take ( from, 32 );

		}

		body += length;

	}

	return out.sample_rate > 0 && out.bits >= 4;

}

bool sound::flac_read ( const uint8_t* bytes, int64_t size, clip& out, stock::text& why ) {

	flac_facts facts;
	flac_block block;
	stock::list < float > planes [ FLAC_CHANNELS_MOST ];
	int64_t body = 0;
	int64_t frames = 0;

	if ( !flac_is ( bytes, size ) || !flac_describe ( bytes, size, facts, body ) ) {

		why = stock::text ( "the FLAC file's header is damaged" );

		return false;

	}

	bit_reader from { bytes, size, body * 8 };

	while ( from.at < size * 8 && ( facts.frames == 0 || frames < facts.frames ) ) {

		if ( !flac_frame ( from, facts, block ) ) {

			why = stock::text ( "the FLAC file is damaged or ends early" );

			return false;

		}

		float scale = 1.0f / static_cast < float > ( 1ll << ( block.bits - 1 ) );

		frames += block.frames;

		if ( frames * facts.channels > FLAC_SAMPLES_MOST ) {

			why = stock::text ( "the sound is too long" );

			return false;

		}

		for ( int32_t c = 0; c < facts.channels; c++ ) {

			int32_t start = planes [ c ].count ( );

			planes [ c ].resize ( start + block.frames );

			for ( int32_t i = 0; i < block.frames; i++ )
				planes [ c ] [ start + i ] = static_cast < float > ( block.samples [ c ] [ i ] ) * scale;

		}

	}

	if ( frames < facts.frames ) {

		why = stock::text ( "the FLAC file is damaged or ends early" );

		return false;

	}

	if ( facts.frames > 0 )
		frames = facts.frames;

	if ( frames == 0 || !out.make ( facts.channels, facts.sample_rate, static_cast < int32_t > ( frames ) ) ) {

		why = stock::text ( "the FLAC file holds no sound" );

		return false;

	}

	for ( int32_t c = 0; c < facts.channels; c++ )
		stock::bytes_copy ( out.plane ( c ), planes [ c ].data ( ), frames * static_cast < int64_t > ( sizeof ( float ) ) );

	return true;

}

bool sound::flac_read_ogg ( const uint8_t* bytes, int64_t size, clip& out, stock::text& why ) {

	ogg_stream stream;
	stock::list < uint8_t > whole;

	if ( !ogg_read ( bytes, size, stream, why ) )
		return false;

	for ( int32_t i = 0; i < stream.packets.count ( ); i++ ) {

		const ogg_packet& packet = stream.packets [ i ];
		int32_t skipped = i == 0 ? stock::min ( packet.size, FLAC_OGG_PREFIX ) : 0;

		whole.add ( stream.bytes.data ( ) + packet.from + skipped, packet.size - skipped );

	}

	return flac_read ( whole.data ( ), whole.count ( ), out, why );

}