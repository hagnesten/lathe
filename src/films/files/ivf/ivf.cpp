#include "films/files/ivf/ivf.h"
#include "films/vp9/decoding/decoding.h"
#include "stock/essentials/basics/basics.h"
#include "stock/essentials/endian/endian.h"

bool films::ivf_is ( const uint8_t* bytes, int64_t size ) {

	return size >= 4 && bytes [ 0 ] == 'D' && bytes [ 1 ] == 'K' && bytes [ 2 ] == 'I' && bytes [ 3 ] == 'F';

}

bool films::ivf_open ( const sound::supply& from, track_set& out, stock::text& why ) {

	track_window window;
	track made;
	const uint8_t* head = packets_window ( window, from ) ? packets_look ( window, 0, IVF_HEAD ) : nullptr;

	if ( !head ) {

		why = stock::text ( "it ends inside its head" );
		return false;

	}

	int64_t at = stock::max < int64_t > ( stock::read_le16 ( head + 6 ), IVF_HEAD );
	double rate = stock::read_le32 ( head + 16 );
	double per = stock::read_le32 ( head + 20 );

	made.name = stock::text ( reinterpret_cast < const char* > ( head + 8 ), 4 );
	made.codec = made.name == "VP90" ? track_codec::VP9 : made.name == "AV01" ? track_codec::AV1 : track_codec::OTHER;
	made.picture = true;
	made.width = stock::read_le16 ( head + 12 );
	made.height = stock::read_le16 ( head + 14 );

	if ( !( per > 0.0 ) || !( rate > 0.0 ) ) {

		why = stock::text ( "it does not say how fast it runs" );
		return false;

	}

	for ( const uint8_t* each = packets_look ( window, at, IVF_FRAME_HEAD ); each; each = packets_look ( window, at, IVF_FRAME_HEAD ) ) {

		track_packet one;

		one.at = at + IVF_FRAME_HEAD;
		one.size = static_cast < int32_t > ( stock::min < uint32_t > ( stock::read_le32 ( each ), FILM_PACKETS_SIZE_MOST + 1 ) );
		one.time = static_cast < double > ( stock::read_le64 ( each + 4 ) ) * per / rate;

		if ( one.size > window.size - one.at )
			break;

		const uint8_t* start = packets_look ( window, one.at, 1 );

		one.key = made.packets.empty ( ) || ( made.codec == track_codec::VP9 && start && vp9_begins ( start [ 0 ] ) );

		packets_add ( made, one );
		at = one.at + one.size;

	}

	out.tracks.push ( stock::move ( made ) );

	return true;

}