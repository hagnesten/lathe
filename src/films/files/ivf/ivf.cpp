#include "films/files/ivf/ivf.h"
#include "films/av1/decoding/decoding.h"
#include "films/vp8/heading/heading.h"
#include "films/vp9/decoding/decoding.h"
#include "stock/essentials/basics/basics.h"
#include "stock/essentials/endian/endian.h"

bool films::ivf_is ( const uint8_t* bytes, int64_t size ) {

	return size >= 4 && bytes [ 0 ] == 'D' && bytes [ 1 ] == 'K' && bytes [ 2 ] == 'I' && bytes [ 3 ] == 'F';

}

bool films::ivf_open ( ivf_reading& of, const sound::supply& from, track_set& out, stock::text& why ) {

	track made;
	const uint8_t* head = packets_window ( of.from, from ) ? packets_look ( of.from, 0, IVF_HEAD ) : nullptr;

	if ( !head ) {

		why = stock::text ( "it ends inside its head" );
		return false;

	}

	of.out = &out;
	of.at = stock::max < int64_t > ( stock::read_le16 ( head + 6 ), IVF_HEAD );
	of.rate = stock::read_le32 ( head + 16 );
	of.per = stock::read_le32 ( head + 20 );
	made.name = stock::text ( reinterpret_cast < const char* > ( head + 8 ), 4 );
	made.codec = made.name == "VP80" ? track_codec::VP8 : made.name == "VP90" ? track_codec::VP9 : made.name == "AV01" ? track_codec::AV1 : track_codec::OTHER;
	made.picture = true;
	made.width = stock::read_le16 ( head + 12 );
	made.height = stock::read_le16 ( head + 14 );
	out.tracks.push ( stock::move ( made ) );

	if ( of.per > 0.0 && of.rate > 0.0 )
		return true;

	why = stock::text ( "it does not say how fast it runs" );

	return false;

}

void films::ivf_grow ( ivf_reading& of, int64_t until ) {

	track& made = of.out->tracks [ 0 ];

	while ( of.at < until && !of.done ) {

		const uint8_t* each = packets_look ( of.from, of.at, IVF_FRAME_HEAD );
		track_packet one;

		one.at = of.at + IVF_FRAME_HEAD;
		one.size = each ? static_cast < int32_t > ( stock::min < uint32_t > ( stock::read_le32 ( each ), FILM_PACKETS_SIZE_MOST + 1 ) ) : 0;
		one.time = each ? static_cast < double > ( stock::read_le64 ( each + 4 ) ) * of.per / of.rate : 0.0;
		of.done = !each || one.size > of.from.size - one.at;

		if ( of.done )
			return;

		int32_t seen = stock::min ( one.size, IVF_BEGIN );
		const uint8_t* start = seen > 0 ? packets_look ( of.from, one.at, seen ) : nullptr;

		one.hidden = made.codec == track_codec::VP8 && start && !vp8_shows ( start [ 0 ] );

		switch ( start ? made.codec : track_codec::NONE ) {

			case track_codec::VP8: one.key = vp8_begins ( start [ 0 ] ); break;
			case track_codec::VP9: one.key = vp9_begins ( start [ 0 ] ); break;
			case track_codec::AV1: one.key = av1_begins ( start, seen ); break;
			default: break;

		}

		one.key = one.key || made.packets.empty ( );
		packets_add ( made, one );
		of.at = one.at + one.size;

	}

	of.done = of.done || of.at >= of.from.size;

}