#include "sound/formats/opus/writing/writing.h"
#include "sound/formats/ogg/ogg.h"
#include "sound/formats/opus/packets/packets.h"
#include "sound/formats/opus/reading/reading.h"
#include "sound/formats/vorbis/setup/setup.h"
#include "sound/mixing/resampler/resampler.h"
#include "stock/essentials/basics/basics.h"
#include "stock/essentials/endian/endian.h"
#include "stock/strings/writer/writer.h"

constexpr uint8_t opus_surround_pairs [ OPUS_SURROUND + 1 ] = { 0, 0, 1, 1, 2, 2, 2, 3, 3 };

constexpr uint8_t opus_surround_places [ OPUS_SURROUND + 1 ] [ OPUS_SURROUND ] = { { }, { 0 }, { 0, 1 }, { 0, 2, 1 }, { 0, 1, 2, 3 }, { 0, 4, 1, 2, 3 }, { 0, 4, 1, 2, 3, 5 }, { 0, 4, 1, 2, 3, 5, 6 }, { 0, 6, 1, 2, 3, 4, 5, 7 } };

constexpr int32_t opus_write_ends [ 3 ] [ 2 ] = { { 8000, 13 }, { 16000, 17 }, { 24000, 19 } };

void sound::opus_write_open ( opus_writing& at ) {

	for ( int32_t s = 0; s < at.layout.streams; s++ ) {

		const float* planes [ 2 ] = { };

		for ( int32_t c = 0; c < at.layout.channels; c++ ) {

			int32_t first = s < at.layout.pairs ? s * 2 : s + at.layout.pairs;
			int32_t place = at.layout.places [ c ];

			if ( place == first || ( s < at.layout.pairs && place == first + 1 ) )
				planes [ place - first ] = at.from->plane ( setup_channel ( at.layout.channels, c ) );

		}

		opus_maker_open ( at.makers [ s ], planes [ 0 ], planes [ 1 ], at.from->frames, at.end );

	}

}

bool sound::opus_write_start ( opus_writing& at, const clip& from ) {

	int32_t channels = from.channels;

	if ( from.frames < 1 || channels < 1 || channels > CLIP_CHANNELS_MOST || from.sample_rate < 1 )
		return false;

	at.from = &from;

	for ( int32_t i = 2; i >= 0; i-- )
		if ( from.sample_rate <= opus_write_ends [ i ] [ 0 ] )
			at.end = opus_write_ends [ i ] [ 1 ];

	if ( from.sample_rate != OPUS_RATE ) {

		if ( !resample_clip ( from, OPUS_RATE, at.turned ) )
			return false;

		at.from = &at.turned;

	}

	at.layout.channels = channels;
	at.layout.skip = OPUS_MAKING_SKIP;
	at.layout.family = channels > OPUS_SURROUND ? 255 : channels > 2 ? 1 : 0;
	at.layout.pairs = channels > OPUS_SURROUND ? 0 : opus_surround_pairs [ channels ];
	at.layout.streams = channels - at.layout.pairs;

	for ( int32_t c = 0; c < channels; c++ )
		at.layout.places [ c ] = channels > OPUS_SURROUND ? static_cast < uint8_t > ( c ) : opus_surround_places [ channels ] [ c ];

	opus_music_open ( at.plans );
	opus_judge_open ( at.judge );
	at.makers.resize ( at.layout.streams );
	opus_write_open ( at );

	return true;

}

void sound::opus_write_heads ( const opus_writing& at, int32_t rate, stock::list < uint8_t > ( &heads ) [ 2 ] ) {

	const char* maker = "Lathe";
	stock::list < uint8_t >& head = heads [ 0 ];
	stock::list < uint8_t >& tags = heads [ 1 ];
	bool loops = at.from->has_loop ( );

	head.resize ( OPUS_HEAD );
	stock::bytes_copy ( head.data ( ), "OpusHead", 8 );
	head [ 8 ] = 1;
	head [ 9 ] = static_cast < uint8_t > ( at.layout.channels );
	stock::write_le16 ( head.data ( ) + 10, static_cast < uint16_t > ( at.layout.skip ) );
	stock::write_le32 ( head.data ( ) + 12, static_cast < uint32_t > ( rate ) );
	head [ 18 ] = static_cast < uint8_t > ( at.layout.family );

	if ( at.layout.family != 0 ) {

		head.push ( static_cast < uint8_t > ( at.layout.streams ) );
		head.push ( static_cast < uint8_t > ( at.layout.pairs ) );
		head.add ( at.layout.places, at.layout.channels );

	}

	tags.resize ( 21 );
	stock::bytes_copy ( tags.data ( ), "OpusTags", 8 );
	stock::write_le32 ( tags.data ( ) + 8, 5 );
	stock::bytes_copy ( tags.data ( ) + 12, maker, 5 );
	stock::write_le32 ( tags.data ( ) + 17, loops ? 2 : 0 );

	for ( int32_t i = 0; loops && i < 2; i++ ) {

		stock::text words = stock::writer ( ).add ( i == 0 ? "LOOPSTART=" : "LOOPLENGTH=" ).number ( i == 0 ? at.from->loop_start : at.from->loop_end - at.from->loop_start ).take ( );
		int32_t from = tags.count ( );

		tags.resize ( from + 4 + words.size ( ) );
		stock::write_le32 ( tags.data ( ) + from, static_cast < uint32_t > ( words.size ( ) ) );
		stock::bytes_copy ( tags.data ( ) + from + 4, words.get ( ), words.size ( ) );

	}

}

void sound::opus_write_part ( const opus_writing& at, int32_t stream, const uint8_t* bytes, int32_t size, stock::list < uint8_t >& packet ) {

	int32_t kind = at.end == 13 ? 19 : at.end == 17 ? 23 : at.end == 19 ? 27 : 31;

	packet.push ( static_cast < uint8_t > ( kind << 3 | ( stream < at.layout.pairs ? 4 : 0 ) ) );

	if ( stream + 1 < at.layout.streams ) {

		int32_t first = size < 252 ? size : 252 + ( size & 3 );

		packet.push ( static_cast < uint8_t > ( first ) );

		if ( size >= 252 )
			packet.push ( static_cast < uint8_t > ( ( size - first ) >> 2 ) );

	}

	packet.add ( bytes, size );

}

bool sound::opus_write ( const clip& from, int32_t rate, stock::list < uint8_t >& out ) {

	opus_writing at;
	ogg_writer pages;
	stock::list < uint8_t > heads [ 2 ];

	out.clear ( );

	if ( !opus_write_start ( at, from ) )
		return false;

	int64_t end = static_cast < int64_t > ( at.from->frames ) + at.layout.skip;
	int64_t count = ( end + OPUS_FRAME_MOST - 1 ) / OPUS_FRAME_MOST;

	opus_write_heads ( at, from.sample_rate, heads );
	pages.serial = static_cast < uint32_t > ( from.frames ) * 2654435761u ^ static_cast < uint32_t > ( rate );
	ogg_put ( pages, heads [ 0 ], 0, true, false, out );
	ogg_put ( pages, heads [ 1 ], 0, true, false, out );

	for ( int64_t i = 0; i < count; i++ ) {

		stock::list < uint8_t > packet;

		for ( int32_t s = 0; s < at.layout.streams; s++ ) {

			uint8_t bytes [ OPUS_PART_MOST ];
			int32_t each = at.layout.family == 1 && at.layout.channels > 5 && s + 1 == at.layout.streams ? rate / 3 : rate;

			opus_maker_look ( at.makers [ s ], at.plans, at.judge, i, each / 50, pages.laces.empty ( ) );

			int32_t size = opus_maker_size ( at.makers [ s ], each );

			opus_maker_put ( at.makers [ s ], bytes, size );
			opus_write_part ( at, s, bytes, size, packet );

		}

		ogg_put ( pages, packet, stock::min ( ( i + 1 ) * OPUS_FRAME_MOST, end ), i % OPUS_WRITING_PAGE == OPUS_WRITING_PAGE - 1, i + 1 == count, out );

	}

	return true;

}