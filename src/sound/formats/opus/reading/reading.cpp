#include "sound/formats/opus/reading/reading.h"
#include "sound/formats/ogg/ogg.h"
#include "sound/formats/vorbis/decoding/decoding.h"
#include "sound/formats/vorbis/setup/setup.h"
#include "stock/essentials/basics/basics.h"
#include "stock/essentials/endian/endian.h"
#include "stock/math/exponential/exponential.h"
#include "stock/memory/bytes/bytes.h"

bool sound::opus_is ( const uint8_t* bytes, int64_t size ) {

	return bytes && size >= OGG_HEADER + 9 && stock::bytes_equal ( bytes, "OggS", 4 ) && OGG_HEADER + bytes [ 26 ] + 8 <= size && stock::bytes_equal ( bytes + OGG_HEADER + bytes [ 26 ], "OpusHead", 8 );

}

bool sound::opus_head ( const uint8_t* bytes, int64_t size, opus_layout& to, stock::text& why ) {

	to = opus_layout ( );
	why = stock::text ( "the start of the Opus sound is damaged" );

	if ( size < OPUS_HEAD || !stock::bytes_equal ( bytes, "OpusHead", 8 ) )
		return false;

	if ( bytes [ 8 ] >= 16 ) {

		why = stock::text ( "the Opus sound is of a newer kind than Lathe reads" );

		return false;

	}

	to.channels = bytes [ 9 ];
	to.skip = stock::read_le16 ( bytes + 10 );
	to.gain = stock::pow ( 10.0f, static_cast < float > ( static_cast < int16_t > ( stock::read_le16 ( bytes + 16 ) ) ) / 5120.0f );
	to.family = bytes [ 18 ];

	if ( to.family == 2 || to.family == 3 ) {

		why = stock::text ( "the Opus sound is ambisonic, which Lathe does not read" );

		return false;

	}

	if ( to.channels > CLIP_CHANNELS_MOST ) {

		why = stock::text ( "the Opus sound has more channels than Lathe reads" );

		return false;

	}

	if ( to.channels < 1 || ( to.family == 0 && to.channels > 2 ) || ( to.family == 1 && to.channels > OPUS_SURROUND ) )
		return false;

	if ( to.family == 0 ) {

		to.pairs = to.channels - 1;
		to.places [ 1 ] = 1;

	} else {

		if ( size < OPUS_HEAD + 2 + to.channels )
			return false;

		to.streams = bytes [ 19 ];
		to.pairs = bytes [ 20 ];

		if ( to.streams < 1 || to.pairs > to.streams || to.streams + to.pairs > 255 )
			return false;

		for ( int32_t c = 0; c < to.channels; c++ ) {

			to.places [ c ] = bytes [ 21 + c ];

			if ( to.places [ c ] != 255 && to.places [ c ] >= to.streams + to.pairs )
				return false;

		}

	}

	why = stock::text ( );

	return true;

}

void sound::opus_restart ( opus_reading& to ) {

	for ( int32_t i = 0; i < to.decoders.count ( ); i++ )
		opus_decoder_open ( to.decoders [ i ], i < to.layout.pairs ? 2 : 1 );

	for ( stock::list < float >& plane : to.planes )
		plane.clear ( );

	to.frames = 0;

}

bool sound::opus_start ( opus_reading& to, const uint8_t* head, int64_t size, stock::text& why ) {

	to = opus_reading ( );

	if ( !opus_head ( head, size, to.layout, why ) )
		return false;

	opus_music_open ( to.plans );
	to.decoders.resize ( to.layout.streams );
	to.parts.resize ( to.layout.streams + to.layout.pairs );
	to.planes.resize ( to.layout.channels );
	opus_restart ( to );

	return true;

}

int32_t sound::opus_next ( opus_reading& of, const uint8_t* bytes, int32_t size ) {

	int32_t frames = 0;
	int32_t part = 0;

	for ( int32_t i = 0; i < of.decoders.count ( ); i++ ) {

		opus_decoder& decoder = of.decoders [ i ];
		float* out [ 2 ] = { };

		for ( int32_t c = 0; c < decoder.music.outs; c++ ) {

			of.parts [ part ].resize ( OPUS_PACKET_MOST );
			out [ c ] = of.parts [ part++ ].data ( );

		}

		int32_t made = opus_decoder_read ( decoder, of.plans, bytes, size, i + 1 < of.decoders.count ( ), out );

		if ( made == 0 || ( i > 0 && made != frames ) )
			return 0;

		frames = made;
		bytes += decoder.packet.used;
		size -= decoder.packet.used;

	}

	for ( int32_t c = 0; c < of.layout.channels; c++ ) {

		stock::list < float >& plane = of.planes [ c ];
		int32_t from = plane.count ( );
		int32_t place = of.layout.places [ c ];

		plane.resize ( from + frames );

		for ( int32_t i = 0; i < frames; i++ )
			plane [ from + i ] = place == 255 ? 0.0f : stock::clamp ( of.parts [ place ] [ i ] * of.layout.gain, -OPUS_LOUDEST, OPUS_LOUDEST );

	}

	of.frames += frames;

	return frames;

}

bool sound::opus_read ( const uint8_t* bytes, int64_t size, clip& out, stock::text& why ) {

	ogg_stream stream;
	opus_reading reading;
	vorbis_setup tags;
	int64_t start = -1;

	if ( !ogg_read ( bytes, size, stream, why ) )
		return false;

	const uint8_t* base = stream.bytes.data ( );
	const stock::list < ogg_packet >& packets = stream.packets;

	if ( !opus_start ( reading, base + packets [ 0 ].from, packets [ 0 ].size, why ) )
		return false;

	if ( packets.count ( ) > 1 && packets [ 1 ].size >= 8 && stock::bytes_equal ( base + packets [ 1 ].from, "OpusTags", 8 ) )
		setup_loops ( base + packets [ 1 ].from, packets [ 1 ].size, 8, tags );

	for ( int32_t i = 2; i < packets.count ( ); i++ ) {

		opus_next ( reading, base + packets [ i ].from, packets [ i ].size );

		if ( start < 0 && packets [ i ].granule >= 0 )
			start = stock::max < int64_t > ( packets [ i ].granule - reading.frames, 0 );

		if ( reading.frames > DECODING_FRAMES_MOST ) {

			why = stock::text ( "the sound is too long" );

			return false;

		}

	}

	int64_t skip = reading.layout.skip;
	int64_t frames = reading.frames - skip;

	if ( start >= 0 && stream.last_granule >= start )
		frames = stock::min ( frames, stream.last_granule - start - skip );

	if ( frames <= 0 || !out.make ( reading.layout.channels, OPUS_RATE, static_cast < int32_t > ( frames ) ) ) {

		why = stock::text ( "the Opus stream holds no sound" );

		return false;

	}

	for ( int32_t c = 0; c < reading.layout.channels; c++ )
		stock::bytes_copy ( out.plane ( reading.layout.family == 1 ? setup_channel ( reading.layout.channels, c ) : c ), reading.planes [ c ].data ( ) + skip, frames * 4 );

	if ( tags.loop_end > tags.loop_start && tags.loop_end <= frames )
		out.set_loop ( static_cast < int32_t > ( tags.loop_start ), static_cast < int32_t > ( tags.loop_end ) );

	return true;

}