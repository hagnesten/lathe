#include "sound/songs/notes/notes.h"
#include "stock/containers/sorting/sorting.h"
#include "stock/essentials/basics/basics.h"
#include "stock/essentials/endian/endian.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/writer/writer.h"

bool sound::notes_known ( const stock::text& path ) {

	return path.ends ( ".mid" ) || path.ends ( ".midi" );

}

bool sound::notes_read ( const uint8_t* bytes, int64_t size, note_song& out, stock::text& why ) {

	out = note_song ( );

	if ( size >= 20 && stock::bytes_compare ( bytes, "RIFF", 4 ) == 0 && stock::bytes_compare ( bytes + 8, "RMID", 4 ) == 0 ) {

		bytes += 20;
		size -= 20;

	}

	if ( size < 14 || stock::bytes_compare ( bytes, "MThd", 4 ) != 0 || stock::read_be32 ( bytes + 4 ) < 6 ) {

		why = stock::text ( "it is not a MIDI file" );

		return false;

	}

	int32_t shape = stock::read_be16 ( bytes + 8 );
	int32_t tracks = stock::read_be16 ( bytes + 10 );
	int32_t division = stock::read_be16 ( bytes + 12 );
	int64_t at = 8 + static_cast < int64_t > ( stock::read_be32 ( bytes + 4 ) );
	int64_t last = 0;
	int64_t loop_start = -1;
	int64_t loop_end = -1;
	int32_t read = 0;

	if ( shape > 1 || division == 0 || ( division & 0x8000 && ( division & 0xff ) == 0 ) || tracks > NOTES_TRACKS_MOST ) {

		why = stock::text ( shape > 1 ? "it holds separate songs, not one" : "its header is damaged" );

		return false;

	}

	while ( read < tracks && at + 8 <= size ) {

		note_track track;
		int64_t length = stock::read_be32 ( bytes + at + 4 );
		bool named = stock::bytes_compare ( bytes + at, "MTrk", 4 ) == 0;

		track.bytes = bytes + at + 8;
		track.size = stock::min ( length, size - at - 8 );
		at += 8 + length;

		if ( !named )
			continue;

		read++;

		if ( !notes_track ( track, out.events ) ) {

			why = stock::writer ( ).add ( "track " ).number ( read ).add ( " is damaged" ).take ( );

			return false;

		}

		last = stock::max ( last, track.tick );
		loop_start = track.loop_start >= 0 ? track.loop_start : loop_start;
		loop_end = track.loop_end >= 0 ? track.loop_end : loop_end;

	}

	if ( out.events.empty ( ) ) {

		why = stock::text ( "it has no notes" );

		return false;

	}

	stock::sort_stable ( out.events, [ ] ( const note_event& a, const note_event& b ) { return a.tick < b.tick; } );
	notes_time ( out, division, last, loop_start, loop_end );

	return true;

}

bool sound::notes_number ( note_track& track, int64_t& out ) {

	out = 0;

	for ( int32_t i = 0; i < 4 && track.at < track.size; i++ ) {

		uint8_t part = track.bytes [ track.at++ ];

		out = ( out << 7 ) | ( part & 0x7f );

		if ( part < 0x80 )
			return true;

	}

	return false;

}

bool sound::notes_track ( note_track& track, stock::list < note_event >& out ) {

	bool ended = false;

	while ( !ended && track.at < track.size ) {

		int64_t wait = 0;

		if ( !notes_number ( track, wait ) || track.at >= track.size || out.count ( ) >= NOTES_EVENTS_MOST )
			return false;

		track.tick += wait;

		uint8_t status = track.bytes [ track.at ];

		if ( status == 0xff ) {

			track.at++;

			if ( !notes_meta ( track, out, ended ) )
				return false;

			continue;

		}

		if ( status == 0xf0 || status == 0xf7 ) {

			int64_t length = 0;

			track.at++;
			track.status = 0;

			if ( !notes_number ( track, length ) || length > track.size - track.at )
				return false;

			track.at += length;

			continue;

		}

		if ( status >= 0xf0 )
			return false;

		if ( status >= 0x80 ) {

			track.status = status;
			track.at++;

		}

		if ( track.status == 0 || !notes_message ( track, track.status, out ) )
			return false;

	}

	return true;

}

bool sound::notes_message ( note_track& track, uint8_t status, stock::list < note_event >& out ) {

	const note_act acts [ 7 ] = { note_act::OFF, note_act::ON, note_act::PRESS, note_act::CONTROL, note_act::PROGRAM, note_act::PRESSURE, note_act::BEND };
	note_event made;
	bool one = ( status & 0xe0 ) == 0xc0;

	if ( track.at + ( one ? 1 : 2 ) > track.size )
		return false;

	uint8_t first = track.bytes [ track.at++ ];
	uint8_t second = one ? 0 : track.bytes [ track.at++ ];

	if ( ( first | second ) & 0x80 )
		return false;

	made.tick = track.tick;
	made.act = acts [ ( status >> 4 ) - 8 ];
	made.channel = status & 15;
	made.which = first;
	made.value = one ? first : second;

	if ( made.act == note_act::BEND )
		made.value = first | ( second << 7 );

	if ( made.act == note_act::ON && second == 0 ) {

		made.act = note_act::OFF;
		made.value = 64;

	}

	if ( made.act == note_act::CONTROL && first == NOTES_LOOP_CONTROL && track.loop_start < 0 )
		track.loop_start = track.tick;

	out.push ( made );

	return true;

}

bool sound::notes_meta ( note_track& track, stock::list < note_event >& out, bool& ended ) {

	int64_t length = 0;
	uint8_t what = track.at < track.size ? track.bytes [ track.at++ ] : 0;

	track.status = 0;

	if ( !notes_number ( track, length ) || length > track.size - track.at )
		return false;

	const uint8_t* bytes = track.bytes + track.at;

	track.at += length;
	ended = what == 0x2f;

	if ( what == 0x51 && length == 3 ) {

		note_event made;

		made.tick = track.tick;
		made.act = note_act::TEMPO;
		made.value = ( bytes [ 0 ] << 16 ) | ( bytes [ 1 ] << 8 ) | bytes [ 2 ];
		out.push ( made );

	}

	if ( what != 0x06 )
		return true;

	stock::text name = stock::text ( reinterpret_cast < const char* > ( bytes ), static_cast < int32_t > ( length ) );

	if ( stock::equal_folded ( name.get ( ), "loopStart" ) || stock::equal_folded ( name.get ( ), "loop start" ) )
		track.loop_start = track.tick;

	if ( stock::equal_folded ( name.get ( ), "loopEnd" ) || stock::equal_folded ( name.get ( ), "loop end" ) )
		track.loop_end = track.tick;

	return true;

}

void sound::notes_time ( note_song& song, int32_t division, int64_t ticks, int64_t loop_start, int64_t loop_end ) {

	bool frames = ( division & 0x8000 ) != 0;
	double rate = 256 - ( division >> 8 );
	double each = frames ? 1.0 / ( ( rate == 29.0 ? 30000.0 / 1001.0 : rate ) * ( division & 0xff ) ) : NOTES_BEAT_MICROSECONDS / 1.0e6 / division;
	double second = 0.0;
	int64_t tick = 0;

	for ( note_event& one : song.events ) {

		double next = second + static_cast < double > ( one.tick - tick ) * each;

		if ( loop_start >= tick && loop_start < one.tick )
			song.loop_start = second + static_cast < double > ( loop_start - tick ) * each;

		if ( loop_end >= tick && loop_end < one.tick )
			song.loop_end = second + static_cast < double > ( loop_end - tick ) * each;

		second = next;
		tick = one.tick;
		one.second = second;

		if ( one.act == note_act::TEMPO && !frames && one.value > 0 )
			each = one.value / 1.0e6 / division;

	}

	song.seconds = second + static_cast < double > ( stock::max ( ticks - tick, static_cast < int64_t > ( 0 ) ) ) * each;

	if ( loop_start >= tick )
		song.loop_start = second + static_cast < double > ( loop_start - tick ) * each;

	if ( loop_end >= tick )
		song.loop_end = second + static_cast < double > ( loop_end - tick ) * each;

	if ( song.loop_end <= song.loop_start )
		song.loop_end = song.seconds;

	if ( song.loop_end <= song.loop_start )
		song.loop_start = 0.0;

}