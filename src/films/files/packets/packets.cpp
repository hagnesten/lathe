#include "films/files/packets/packets.h"
#include "stock/essentials/basics/basics.h"
#include "stock/math/scalar/scalar.h"

bool films::track::read ( ) const {

	return codec == track_codec::VP8 || codec == track_codec::VP9 || codec == track_codec::AV1 || mixed ( );

}

bool films::track::mixed ( ) const {

	return codec == track_codec::AVC || codec == track_codec::HEVC;

}

bool films::packets_window ( track_window& to, const sound::supply& from ) {

	to.from = &from;
	to.at = 0;
	to.held = 0;
	to.bytes.resize ( FILM_PACKETS_WINDOW );

	return from.size ( to.size ) == os::file_error::NONE;

}

const uint8_t* films::packets_look ( track_window& from, int64_t at, int32_t size ) {

	if ( at < 0 || size <= 0 || size > FILM_PACKETS_WINDOW || at > from.size - size )
		return nullptr;

	if ( at >= from.at && at + size <= from.at + from.held )
		return from.bytes.data ( ) + ( at - from.at );

	from.at = at;
	from.held = 0;

	if ( from.from->read_at ( at, from.bytes.data ( ), stock::min < int64_t > ( FILM_PACKETS_WINDOW, from.size - at ), from.held ) != os::file_error::NONE || from.held < size ) {

		from.held = 0;
		return nullptr;

	}

	return from.bytes.data ( );

}

bool films::packets_load ( const sound::supply& from, int64_t at, int64_t size, stock::list < uint8_t >& out ) {

	int64_t done = 0;

	if ( size < 0 || size > FILM_PACKETS_SIZE_MOST )
		return false;

	out.resize ( static_cast < int32_t > ( size ) );

	while ( done < size ) {

		int64_t got = 0;

		if ( from.read_at ( at + done, out.data ( ) + done, size - done, got ) != os::file_error::NONE || got <= 0 )
			return false;

		done += got;

	}

	return true;

}

uint64_t films::packets_big ( const uint8_t* bytes, int32_t size ) {

	uint64_t out = 0;

	for ( int32_t i = 0; i < size; i++ )
		out = ( out << 8 ) | bytes [ i ];

	return out;

}

bool films::packets_add ( track& to, const track_packet& one ) {

	if ( to.packets.count ( ) >= FILM_PACKETS_MOST || one.size <= 0 || one.size > FILM_PACKETS_SIZE_MOST || !( stock::abs ( one.time ) < FILM_PACKETS_TIME_MOST ) )
		return false;

	to.packets.push ( one );

	return true;

}

void films::packets_settle ( track_set& of ) {

	double first = FILM_PACKETS_TIME_MOST;

	for ( const track& each : of.tracks )
		if ( !each.packets.empty ( ) )
			first = stock::min ( first, each.packets [ 0 ].time );

	if ( !of.begun && first < FILM_PACKETS_TIME_MOST ) {

		of.first = first;
		of.begun = true;

	}

	for ( track& each : of.tracks ) {

		for ( ; each.settled < each.packets.count ( ); each.settled++ ) {

			track_packet& one = each.packets [ each.settled ];

			one.time = stock::max ( one.time - of.first, each.mixed ( ) ? 0.0 : each.before );
			each.before = stock::max ( each.before, one.time );

		}

	}

}

const films::track* films::packets_picture ( const track_set& of ) {

	for ( const track& each : of.tracks )
		if ( each.picture )
			return &each;

	return nullptr;

}

const films::track* films::packets_heard ( const track_set& of ) {

	for ( const track& each : of.tracks )
		if ( each.heard && each.codec != track_codec::OTHER && !each.packets.empty ( ) )
			return &each;

	return nullptr;

}

const films::track* films::packets_unread ( const track_set& of ) {

	for ( const track& each : of.tracks )
		if ( each.heard && each.codec == track_codec::OTHER )
			return &each;

	return nullptr;

}

const char* films::packets_known ( const char* code ) {

	const char* const names [ ] [ 2 ] = {

		{ "avc", "H.264" },
		{ "V_MPEG4/ISO/AVC", "H.264" },
		{ "hvc", "H.265" },
		{ "hev", "H.265" },
		{ "V_MPEGH", "H.265" },
		{ "V_VP8", "VP8" },
		{ "VP80", "VP8" },
		{ "mp4v", "MPEG-4" },
		{ "V_MPEG4", "MPEG-4" },
		{ "ap", "ProRes" },
		{ "V_PRORES", "ProRes" },
		{ "mp4a", "AAC" },
		{ "A_AAC", "AAC" },
		{ "ac-3", "AC-3" },
		{ "A_AC3", "AC-3" },
		{ "A_OPUS", "Opus" },
		{ "A_FLAC", "FLAC" },
		{ "fLaC", "FLAC" },
		{ "A_MPEG/L3", "MP3" }

	};

	for ( const auto& one : names )
		if ( stock::text ( code ).starts ( one [ 0 ] ) )
			return one [ 1 ];

	return code;

}