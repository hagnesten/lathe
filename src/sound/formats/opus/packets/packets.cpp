#include "sound/formats/opus/packets/packets.h"
#include "stock/essentials/basics/basics.h"
#include "stock/memory/bytes/bytes.h"

int32_t sound::opus_packet_size ( const uint8_t* bytes, int32_t size, int32_t& at ) {

	if ( at >= size )
		return -1;

	int32_t first = bytes [ at++ ];

	if ( first < 252 )
		return first;

	return at < size ? first + 4 * bytes [ at++ ] : -1;

}

bool sound::opus_packet_split ( const uint8_t* bytes, int32_t size, bool inside, opus_packet& to ) {

	to = opus_packet ( );

	if ( size < 1 )
		return false;

	int32_t first = bytes [ 0 ];
	int32_t kind = first >> 3;
	int32_t at = 1;
	int32_t end = size;
	bool even = true;

	to.channels = first & 4 ? 2 : 1;

	if ( kind >= 16 ) {

		const int8_t ends [ 4 ] = { 13, 17, 19, 21 };

		to.mode = opus_mode::MUSIC;
		to.end = ends [ ( kind - 16 ) >> 2 ];
		to.frame = 120 << ( kind & 3 );

	} else if ( kind >= 12 ) {

		to.mode = opus_mode::BOTH;
		to.end = kind >= 14 ? 21 : 19;
		to.rate = 16;
		to.frame = kind & 1 ? 960 : 480;

	} else {

		to.mode = opus_mode::SPEECH;
		to.rate = 8 + 4 * ( kind >> 2 );
		to.end = to.rate == 8 ? 13 : 17;
		to.frame = ( kind & 3 ) == 3 ? 2880 : 480 << ( kind & 3 );

	}

	switch ( first & 3 ) {

		case 0: to.count = 1; break;
		case 1: to.count = 2; break;
		case 2: to.count = 2; even = false; break;

		default: {

			if ( at >= size )
				return false;

			int32_t given = bytes [ at++ ];

			to.count = given & 63;
			even = ( given & 128 ) == 0;

			if ( to.count == 0 || to.count * to.frame > OPUS_PACKET_MOST )
				return false;

			while ( given & 64 ) {

				if ( at >= end )
					return false;

				int32_t more = bytes [ at++ ];

				end -= more == 255 ? 254 : more;

				if ( more != 255 )
					break;

			}

			if ( end < at )
				return false;

		}

	}

	int32_t last = to.count - 1;

	for ( int32_t i = 0; !even && i < last; i++ )
		if ( ( to.sizes [ i ] = opus_packet_size ( bytes, end, at ) ) < 0 )
			return false;

	if ( inside ) {

		to.sizes [ last ] = opus_packet_size ( bytes, end, at );

		if ( to.sizes [ last ] < 0 )
			return false;

	} else {

		int32_t rest = end - at;

		for ( int32_t i = 0; !even && i < last; i++ )
			rest -= to.sizes [ i ];

		if ( rest < 0 || ( even && rest % to.count != 0 ) )
			return false;

		to.sizes [ last ] = even ? rest / to.count : rest;

	}

	for ( int32_t i = 0; i < to.count; i++ ) {

		if ( even )
			to.sizes [ i ] = to.sizes [ last ];

		to.starts [ i ] = at;
		at += to.sizes [ i ];

		if ( to.sizes [ i ] > OPUS_PART_MOST || at > end )
			return false;

	}

	to.used = at + size - end;

	return true;

}

void sound::opus_decoder_open ( opus_decoder& to, int32_t outs ) {

	to = opus_decoder ( );
	to.music.outs = outs;
	to.music.channels = outs;
	to.music.end = OPUS_BANDS;
	opus_music_forget ( to.music );

}

void sound::opus_decoder_fade ( const opus_music_plans& plans, const float* from, const float* to, float* out ) {

	for ( int32_t i = 0; i < OPUS_OVERLAP; i++ ) {

		float weight = plans.slope [ i ] * plans.slope [ i ];

		out [ i ] = weight * to [ i ] + ( 1.0f - weight ) * from [ i ];

	}

}

void sound::opus_decoder_guess ( opus_decoder& of, opus_music_plans& plans, int32_t frame, float* const* out ) {

	int32_t outs = of.music.outs;
	int32_t made = 0;

	while ( made < frame ) {

		float held [ 2 ] [ OPUS_FRAME_MOST ] = { };
		float added [ 2 ] [ OPUS_FRAME_MOST ] = { };
		float* first [ 2 ] = { held [ 0 ], held [ 1 ] };
		float* second [ 2 ] = { added [ 0 ], added [ 1 ] };
		int32_t scale = 3;

		while ( scale > 0 && 120 << scale > frame - made )
			scale--;

		int32_t count = 120 << scale;

		if ( of.last == opus_mode::SPEECH || of.last == opus_mode::BOTH )
			opus_speech_read ( of.speech, nullptr, of.speech.voices [ 0 ].rate, 1, count > 480 ? 4 : 2, of.speech.channels, first, outs );

		if ( of.last == opus_mode::MUSIC || of.last == opus_mode::BOTH ) {

			of.music.first = of.last == opus_mode::BOTH ? 17 : 0;
			opus_music_read ( of.music, plans, nullptr, 0, scale, second );

		}

		for ( int32_t c = 0; c < outs; c++ )
			for ( int32_t i = 0; i < count; i++ )
				out [ c ] [ made + i ] = held [ c ] [ i ] + added [ c ] [ i ];

		made += count;

	}

}

void sound::opus_decoder_frame ( opus_decoder& of, opus_music_plans& plans, const uint8_t* bytes, int32_t size, float* const* out ) {

	const opus_packet& packet = of.packet;
	opus_mode mode = packet.mode;
	int32_t outs = of.music.outs;
	int32_t frame = packet.frame;
	int32_t extra = 0;
	bool early = false;
	opus_range from;
	float links [ 2 ] [ OPUS_LINK ] = { };
	float* link [ 2 ] = { links [ 0 ], links [ 1 ] };

	if ( size <= 1 ) {

		if ( of.last == opus_mode::NONE )
			for ( int32_t c = 0; c < outs; c++ )
				stock::bytes_zero ( out [ c ], frame * 4 );
		else
			opus_decoder_guess ( of, plans, frame, out );

		of.linked = false;

		return;

	}

	bool crossed = of.last != opus_mode::NONE && ( mode == opus_mode::MUSIC ? of.last != opus_mode::MUSIC && !of.linked : of.last == opus_mode::MUSIC );

	if ( crossed && mode == opus_mode::MUSIC )
		opus_decoder_guess ( of, plans, stock::min ( OPUS_LINK, frame ), link );

	opus_range_open ( from, bytes, size );

	if ( mode != opus_mode::MUSIC ) {

		if ( of.last == opus_mode::MUSIC )
			of.speech = opus_speech ( );

		int32_t frames = stock::max ( frame / 960, 1 );

		opus_speech_read ( of.speech, &from, packet.rate, frames, frame == 480 ? 2 : 4, packet.channels, out, outs );

		if ( opus_range_used ( from ) + ( mode == opus_mode::BOTH ? 37 : 17 ) <= 8 * size && ( mode == opus_mode::SPEECH || opus_range_rare ( from, 12 ) ) ) {

			early = opus_range_rare ( from, 1 );
			extra = mode == opus_mode::BOTH ? static_cast < int32_t > ( opus_range_even ( from, 256 ) ) + 2 : size - ( ( opus_range_used ( from ) + 7 ) >> 3 );
			size -= extra;

			if ( size * 8 < opus_range_used ( from ) ) {

				size = 0;
				extra = 0;

			}

			from.size -= extra;

		}

	}

	if ( extra > 0 )
		crossed = false;

	if ( crossed && mode != opus_mode::MUSIC )
		opus_decoder_guess ( of, plans, stock::min ( OPUS_LINK, frame ), link );

	of.music.end = packet.end;
	of.music.channels = packet.channels;

	if ( extra > 0 && early ) {

		opus_range apart;

		of.music.first = 0;
		opus_range_open ( apart, bytes + size, extra );
		opus_music_read ( of.music, plans, &apart, extra, 1, link );

	}

	of.music.first = mode == opus_mode::MUSIC ? 0 : 17;

	if ( mode != opus_mode::SPEECH ) {

		float added [ 2 ] [ OPUS_FRAME_MOST ] = { };
		float* to [ 2 ] = { added [ 0 ], added [ 1 ] };
		int32_t scale = 0;

		while ( 120 << scale < frame )
			scale++;

		if ( mode != of.last && of.last != opus_mode::NONE && !of.linked )
			opus_music_forget ( of.music );

		opus_music_read ( of.music, plans, &from, size, scale, to );

		for ( int32_t c = 0; c < outs; c++ )
			for ( int32_t i = 0; i < frame; i++ )
				out [ c ] [ i ] = added [ c ] [ i ] + ( mode == opus_mode::BOTH ? out [ c ] [ i ] : 0.0f );

	} else if ( of.last == opus_mode::BOTH && !( extra > 0 && early && of.linked ) ) {

		const uint8_t quiet [ 2 ] = { 255, 255 };
		float added [ 2 ] [ OPUS_OVERLAP ] = { };
		float* to [ 2 ] = { added [ 0 ], added [ 1 ] };
		opus_range none;

		of.music.first = 0;
		opus_range_open ( none, quiet, 2 );
		opus_music_read ( of.music, plans, &none, 2, 0, to );

		for ( int32_t c = 0; c < outs; c++ )
			for ( int32_t i = 0; i < OPUS_OVERLAP; i++ )
				out [ c ] [ i ] += added [ c ] [ i ];

	}

	if ( extra > 0 && !early ) {

		opus_range apart;

		opus_music_forget ( of.music );
		of.music.first = 0;
		opus_range_open ( apart, bytes + size, extra );
		opus_music_read ( of.music, plans, &apart, extra, 1, link );

		for ( int32_t c = 0; c < outs; c++ ) {

			float* tail = out [ c ] + frame - OPUS_OVERLAP;

			opus_decoder_fade ( plans, tail, links [ c ] + OPUS_OVERLAP, tail );

		}

	}

	bool bridged = extra > 0 && early && ( of.last != opus_mode::SPEECH || of.linked );

	for ( int32_t c = 0; c < outs && ( crossed || bridged ); c++ ) {

		if ( frame < OPUS_LINK ) {

			opus_decoder_fade ( plans, links [ c ], out [ c ], out [ c ] );

			continue;

		}

		stock::bytes_copy ( out [ c ], links [ c ], OPUS_OVERLAP * 4 );
		opus_decoder_fade ( plans, links [ c ] + OPUS_OVERLAP, out [ c ] + OPUS_OVERLAP, out [ c ] + OPUS_OVERLAP );

	}

	of.last = mode;
	of.linked = extra > 0 && !early;

}

int32_t sound::opus_decoder_read ( opus_decoder& of, opus_music_plans& plans, const uint8_t* bytes, int32_t size, bool inside, float* const* out ) {

	float* to [ 2 ] = { out [ 0 ], out [ 1 ] };

	if ( !opus_packet_split ( bytes, size, inside, of.packet ) )
		return 0;

	for ( int32_t i = 0; i < of.packet.count; i++ ) {

		opus_decoder_frame ( of, plans, bytes + of.packet.starts [ i ], of.packet.sizes [ i ], to );
		to [ 0 ] += of.packet.frame;

		if ( to [ 1 ] )
			to [ 1 ] += of.packet.frame;

	}

	return of.packet.count * of.packet.frame;

}