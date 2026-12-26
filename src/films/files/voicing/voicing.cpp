#include "films/files/voicing/voicing.h"
#include "sound/formats/vorbis/setup/setup.h"
#include "stock/essentials/basics/basics.h"
#include "stock/essentials/endian/endian.h"
#include "stock/math/scalar/scalar.h"
#include "stock/memory/bytes/bytes.h"

bool films::voicing_open ( voicing& to, const sound::supply& from, const track& of, double length, stock::text& why ) {

	to.from = &from;
	to.of = &of;
	to.channels = of.channels;
	to.rate = of.sample_rate;

	if ( of.codec == track_codec::VORBIS && !voicing_setups ( to, why ) )
		return false;

	if ( of.codec == track_codec::OPUS && !voicing_opus ( to, why ) )
		return false;

	bool whole = of.codec == track_codec::WHOLE && ( of.real ? of.bits == 32 : of.bits == 16 || of.bits == 24 || of.bits == 32 );

	if ( of.codec != track_codec::VORBIS && of.codec != track_codec::OPUS && !whole ) {

		why = stock::text ( "Lathe reads Opus, Vorbis and plain sound" );
		return false;

	}

	if ( to.channels < 1 || to.channels > VOICING_CHANNELS_MOST || to.rate < 1000 || to.rate > 768000 || of.packets.empty ( ) || !( length > 0.0 ) ) {

		why = stock::text ( "its shape makes no sense" );
		return false;

	}

	to.frames = stock::min < int64_t > ( static_cast < int64_t > ( length * to.rate + 0.5 ), VOICING_BYTES_MOST / ( to.channels * 4 ) );
	voicing_head ( to );
	voicing_seek ( to, 0 );

	return to.frames > 0;

}

bool films::voicing_setups ( voicing& to, stock::text& why ) {

	const stock::list < uint8_t >& setup = to.of->setup;
	int64_t sizes [ VOICING_SETUPS ] = { };
	int64_t starts [ VOICING_SETUPS ] = { };
	int32_t at = 1;

	why = stock::text ( "its start is damaged" );

	if ( setup.empty ( ) || setup [ 0 ] != VOICING_SETUPS - 1 )
		return false;

	for ( int32_t i = 0; i < VOICING_SETUPS - 1; i++ ) {

		uint8_t part = 255;

		while ( part == 255 ) {

			if ( at >= setup.count ( ) )
				return false;

			part = setup [ at++ ];
			sizes [ i ] += part;

		}

	}

	starts [ 0 ] = at;
	starts [ 1 ] = starts [ 0 ] + sizes [ 0 ];
	starts [ 2 ] = starts [ 1 ] + sizes [ 1 ];
	sizes [ 2 ] = setup.count ( ) - starts [ 2 ];

	if ( sizes [ 2 ] <= 0 || !sound::decoding_start ( to.decoder, setup.data ( ) + starts [ 0 ], sizes [ 0 ], setup.data ( ) + starts [ 1 ], sizes [ 1 ], setup.data ( ) + starts [ 2 ], sizes [ 2 ], why ) )
		return false;

	why = stock::text ( );
	to.channels = to.decoder.setup.channels;
	to.rate = static_cast < int32_t > ( to.decoder.setup.sample_rate );

	return true;

}

bool films::voicing_opus ( voicing& to, stock::text& why ) {

	const stock::list < uint8_t >& setup = to.of->setup;
	stock::list < uint8_t > head = setup;

	if ( setup.count ( ) >= VOICING_OPUS_BOX && setup [ 0 ] == 0 ) {

		head.resize ( setup.count ( ) + 8 );
		stock::bytes_copy ( head.data ( ), "OpusHead", 8 );
		stock::bytes_copy ( head.data ( ) + 8, setup.data ( ), setup.count ( ) );
		head [ 8 ] = 1;
		stock::write_le16 ( head.data ( ) + 10, static_cast < uint16_t > ( stock::read_be16 ( setup.data ( ) + 2 ) ) );
		stock::write_le32 ( head.data ( ) + 12, stock::read_be32 ( setup.data ( ) + 4 ) );
		stock::write_le16 ( head.data ( ) + 16, static_cast < uint16_t > ( stock::read_be16 ( setup.data ( ) + 8 ) ) );

	}

	if ( !sound::opus_start ( to.opus, head.data ( ), head.count ( ), why ) )
		return false;

	to.channels = to.opus.layout.channels;
	to.rate = OPUS_RATE;

	return true;

}

const stock::list < float >* films::voicing_planes ( voicing& of ) {

	stock::list < stock::list < float > >& planes = of.of->codec == track_codec::OPUS ? of.opus.planes : of.decoder.planes;

	for ( stock::list < float >& plane : planes )
		plane.clear ( );

	bool fine = of.of->codec == track_codec::OPUS ? sound::opus_next ( of.opus, of.bytes.data ( ), of.bytes.count ( ) ) > 0 : sound::decoding_packet ( of.decoder, of.bytes.data ( ), of.bytes.count ( ) );

	return fine && !planes.empty ( ) ? planes.data ( ) : nullptr;

}

void films::voicing_head ( voicing& to ) {

	int32_t data = static_cast < int32_t > ( static_cast < uint32_t > ( to.frames * to.channels * 4 ) );
	uint8_t* head = to.head;

	stock::bytes_copy ( head, "RIFF    WAVEfmt ", 16 );
	stock::write_le32 ( head + 4, static_cast < uint32_t > ( data ) + VOICING_HEAD - 8 );
	stock::write_le32 ( head + 16, 16 );
	stock::write_le16 ( head + 20, 3 );
	stock::write_le16 ( head + 22, static_cast < uint16_t > ( to.channels ) );
	stock::write_le32 ( head + 24, static_cast < uint32_t > ( to.rate ) );
	stock::write_le32 ( head + 28, static_cast < uint32_t > ( to.rate * to.channels * 4 ) );
	stock::write_le16 ( head + 32, static_cast < uint16_t > ( to.channels * 4 ) );
	stock::write_le16 ( head + 34, 32 );
	stock::bytes_copy ( head + 36, "data", 4 );
	stock::write_le32 ( head + 40, static_cast < uint32_t > ( data ) );

}

bool films::voicing_more ( voicing& of ) {

	return of.more && of.more ( of.given );

}

void films::voicing_seek ( voicing& of, int64_t frame ) {

	const stock::list < track_packet >& packets = of.of->packets;
	double time = static_cast < double > ( frame ) / of.rate + static_cast < double > ( of.of->delay ) * 1.0e-9;

	if ( of.jump )
		of.jump ( of.given, time );

	while ( !packets.empty ( ) && packets.back ( ).time <= time )
		if ( !voicing_more ( of ) )
			break;

	int32_t low = 0;
	int32_t high = packets.count ( );

	while ( high - low > 1 ) {

		int32_t half = low + ( high - low ) / 2;

		if ( packets [ half ].time <= time )
			low = half;
		else
			high = half;

	}

	of.ready.clear ( );

	if ( of.of->codec == track_codec::VORBIS ) {

		sound::decoding_restart ( of.decoder );
		low = stock::max ( low - 2, 0 );

	}

	if ( of.of->codec == track_codec::OPUS ) {

		sound::opus_restart ( of.opus );

		while ( low > 0 && packets [ low ].time > time - VOICING_OPUS_EARLY )
			low--;

	}

	of.next = low;
	of.at = -1;

}

bool films::voicing_step ( voicing& of ) {

	const stock::list < track_packet >& packets = of.of->packets;

	while ( of.next >= packets.count ( ) )
		if ( !voicing_more ( of ) )
			return false;

	const track_packet& one = packets [ of.next++ ];
	int64_t start = static_cast < int64_t > ( stock::floor ( ( one.time - static_cast < double > ( of.of->delay ) * 1.0e-9 ) * of.rate + 0.5 ) );
	int64_t early = 0;

	if ( one.size > FILM_PACKETS_MOST || !packets_load ( *of.from, one.at, one.size, of.bytes ) )
		return true;

	const stock::list < float >* planes = of.of->codec == track_codec::WHOLE ? nullptr : voicing_planes ( of );
	int32_t count = of.of->codec == track_codec::WHOLE ? of.bytes.count ( ) / ( of.of->bits / 8 * of.channels ) : planes ? planes [ 0 ].count ( ) : 0;

	if ( count <= 0 )
		return true;

	if ( of.at < 0 ) {

		if ( stock::abs ( static_cast < double > ( start ) ) <= VOICING_TICK * of.rate )
			start = 0;

		early = stock::max < int64_t > ( -start, 0 );

		if ( early >= count )
			return true;

		start = stock::max < int64_t > ( start, 0 );
		of.at = start;

	}

	int64_t end = of.at + of.ready.count ( ) / of.channels;
	int64_t gap = start - end;

	if ( gap > static_cast < int64_t > ( VOICING_GAP * of.rate ) ) {

		if ( gap <= VOICING_NEAR ) {

			for ( int64_t i = 0; i < gap * of.channels; i++ )
				of.ready.push ( 0.0f );

		} else {

			of.ready.clear ( );
			of.at = start;

		}

	}

	if ( of.of->codec == track_codec::WHOLE ) {

		voicing_whole ( of );
		voicing_cut ( of, early );

		return true;

	}

	int32_t from = of.ready.count ( );

	of.ready.resize ( from + count * of.channels );

	for ( int32_t c = 0; c < of.channels; c++ ) {

		const float* plane = planes [ c ].data ( );
		bool placed = of.of->codec == track_codec::VORBIS || of.opus.layout.family == 1;
		float* to = of.ready.data ( ) + from + ( placed ? sound::setup_channel ( of.channels, c ) : c );

		for ( int32_t i = 0; i < count; i++ )
			to [ i * of.channels ] = plane [ i ];

	}

	voicing_cut ( of, early );

	return true;

}

void films::voicing_whole ( voicing& of ) {

	int32_t wide = of.of->bits / 8;
	int32_t count = of.bytes.count ( ) / ( wide * of.channels ) * of.channels;

	for ( int32_t i = 0; i < count; i++ ) {

		const uint8_t* from = of.bytes.data ( ) + i * wide;
		uint32_t bits = 0;
		float value = 0.0f;

		for ( int32_t b = 0; b < wide; b++ )
			bits |= static_cast < uint32_t > ( from [ of.of->big ? wide - 1 - b : b ] ) << ( 32 - wide * 8 + b * 8 );

		if ( of.of->real )
			stock::bytes_copy ( &value, &bits, 4 );
		else
			value = static_cast < float > ( static_cast < double > ( static_cast < int32_t > ( bits ) ) / 2147483648.0 );

		of.ready.push ( stock::is_finite ( value ) ? value : 0.0f );

	}

}

void films::voicing_cut ( voicing& of, int64_t frames ) {

	int32_t gone = static_cast < int32_t > ( frames ) * of.channels;

	for ( int32_t i = 0; gone > 0 && i + gone < of.ready.count ( ); i++ )
		of.ready [ i ] = of.ready [ i + gone ];

	of.ready.resize ( of.ready.count ( ) - gone );

}

bool films::voicing_reach ( voicing& of, int64_t frame ) {

	int64_t end = of.at + of.ready.count ( ) / of.channels;

	if ( of.at < 0 ? of.next != 0 || frame > 0 : frame < of.at || frame > end + VOICING_NEAR )
		voicing_seek ( of, frame );

	while ( of.at < 0 || frame >= of.at + of.ready.count ( ) / of.channels ) {

		if ( of.at >= 0 ) {

			of.at += of.ready.count ( ) / of.channels;
			of.ready.clear ( );

		}

		if ( !voicing_step ( of ) )
			return false;

	}

	return true;

}

os::file_error films::voicing_read ( void* given, int64_t offset, void* into, int64_t size, int64_t& got ) {

	voicing& of = *static_cast < voicing* > ( given );
	uint8_t* out = static_cast < uint8_t* > ( into );
	int64_t wide = of.channels * 4;

	got = 0;
	size = stock::min ( size, VOICING_HEAD + of.frames * wide - offset );

	while ( offset >= 0 && got < size ) {

		int64_t at = offset + got;

		if ( at < VOICING_HEAD ) {

			out [ got++ ] = of.head [ at ];

			continue;

		}

		int64_t frame = ( at - VOICING_HEAD ) / wide;
		int64_t inside = ( at - VOICING_HEAD ) % wide;
		bool there = voicing_reach ( of, frame );
		int64_t quiet = there ? of.at - frame : of.frames - frame;

		if ( quiet > 0 ) {

			int64_t part = stock::min ( size - got, quiet * wide - inside );

			stock::bytes_zero ( out + got, part );
			got += part;

			continue;

		}

		int64_t from = ( frame - of.at ) * wide + inside;
		int64_t part = stock::min ( size - got, static_cast < int64_t > ( of.ready.count ( ) ) * 4 - from );

		stock::bytes_copy ( out + got, reinterpret_cast < const uint8_t* > ( of.ready.data ( ) ) + from, part );
		got += part;

	}

	return os::file_error::NONE;

}