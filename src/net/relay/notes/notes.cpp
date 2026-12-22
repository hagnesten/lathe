#include "net/relay/notes/notes.h"
#include "stock/strings/writer/writer.h"

bool net::notes_is ( const uint8_t* bytes, int32_t size ) {

	return size > 0 && bytes [ 0 ] >= NOTES_FIRST && bytes [ 0 ] < static_cast < uint8_t > ( note_kind::END );

}

void net::notes_place_write ( stock::pack_writer& out, const os::net_address& place ) {

	out.u8 ( static_cast < uint8_t > ( place.family ) );

	if ( place.family == os::address_family::NONE )
		return;

	out.raw ( place.bytes, place.family == os::address_family::V4 ? 4 : 16 );
	out.u16 ( place.port );

}

void net::notes_place_read ( stock::pack_reader& in, os::net_address& out ) {

	uint8_t family = in.u8 ( );

	out = os::net_address ( );

	if ( family == static_cast < uint8_t > ( os::address_family::NONE ) )
		return;

	if ( family > static_cast < uint8_t > ( os::address_family::V6 ) ) {

		in.failed = true;

		return;

	}

	out.family = static_cast < os::address_family > ( family );
	in.raw ( out.bytes, out.family == os::address_family::V4 ? 4 : 16 );
	out.port = in.u16 ( );

}

void net::notes_write ( const note& made, stock::list < uint8_t >& out ) {

	stock::pack_writer body;

	body.u8 ( static_cast < uint8_t > ( made.kind ) );
	body.u64 ( made.salt );
	notes_body_write ( body, made );

	while ( made.kind == note_kind::ASK && body.bytes.count ( ) < NOTES_ASK_BYTES )
		body.u8 ( 0 );

	out = stock::move ( body.bytes );

}

void net::notes_body_write ( stock::pack_writer& out, const note& made ) {

	switch ( made.kind ) {

		case note_kind::ASK:
			out.u64 ( NOTES_PROTOCOL );
			out.u32 ( made.version );
			out.raw ( made.check, NOTES_SECRET_BYTES );
			out.raw ( made.pass, NOTES_SECRET_BYTES );
			out.u8 ( static_cast < uint8_t > ( ( made.hosting ? 1 : 0 ) | ( made.hidden ? 2 : 0 ) ) );
			out.raw ( made.code, NOTES_CODE_LETTERS );
			break;

		case note_kind::CHECK:
			out.raw ( made.check, NOTES_SECRET_BYTES );
			break;

		case note_kind::SEATED:
			out.raw ( made.pass, NOTES_SECRET_BYTES );
			out.raw ( made.pair, NOTES_SECRET_BYTES );
			out.raw ( made.code, NOTES_CODE_LETTERS );
			out.u16 ( made.number );
			notes_place_write ( out, made.place );
			break;

		case note_kind::REFUSED:
			out.u8 ( static_cast < uint8_t > ( made.refusal ) );
			break;

		case note_kind::GUEST:
			out.raw ( made.pair, NOTES_SECRET_BYTES );
			out.u16 ( made.number );
			notes_place_write ( out, made.place );
			break;

		case note_kind::PROBE:
		case note_kind::PROBED:
			out.raw ( made.pair, NOTES_SECRET_BYTES );
			out.u16 ( made.number );
			break;

		case note_kind::MET:
			out.u16 ( made.number );
			break;

		default:
			break;

	}

}

bool net::notes_read ( const uint8_t* bytes, int32_t size, note& out ) {

	out = note ( );

	if ( !notes_is ( bytes, size ) || bytes [ 0 ] == static_cast < uint8_t > ( note_kind::CARRY ) )
		return false;

	stock::pack_reader in ( bytes, size );

	out.kind = static_cast < note_kind > ( in.u8 ( ) );
	out.salt = in.u64 ( );
	notes_body_read ( in, out );

	return !in.failed && ( out.kind == note_kind::ASK ? size == NOTES_ASK_BYTES : in.left_bytes ( ) == 0 );

}

void net::notes_body_read ( stock::pack_reader& in, note& out ) {

	switch ( out.kind ) {

		case note_kind::ASK: {

			uint64_t protocol = in.u64 ( );

			out.version = in.u32 ( );
			in.raw ( out.check, NOTES_SECRET_BYTES );
			in.raw ( out.pass, NOTES_SECRET_BYTES );

			uint8_t wants = in.u8 ( );

			out.hosting = ( wants & 1 ) != 0;
			out.hidden = ( wants & 2 ) != 0;
			in.raw ( out.code, NOTES_CODE_LETTERS );
			in.failed = in.failed || protocol != NOTES_PROTOCOL || wants > 3;
			break;

		}

		case note_kind::CHECK:
			in.raw ( out.check, NOTES_SECRET_BYTES );
			break;

		case note_kind::SEATED:
			in.raw ( out.pass, NOTES_SECRET_BYTES );
			in.raw ( out.pair, NOTES_SECRET_BYTES );
			in.raw ( out.code, NOTES_CODE_LETTERS );
			out.number = in.u16 ( );
			notes_place_read ( in, out.place );
			break;

		case note_kind::REFUSED: {

			uint8_t why = in.u8 ( );

			in.failed = in.failed || why == 0 || why >= static_cast < uint8_t > ( note_refusal::NO_ANSWER );
			out.refusal = static_cast < note_refusal > ( why );
			break;

		}

		case note_kind::GUEST:
			in.raw ( out.pair, NOTES_SECRET_BYTES );
			out.number = in.u16 ( );
			notes_place_read ( in, out.place );
			break;

		case note_kind::PROBE:
		case note_kind::PROBED:
			in.raw ( out.pair, NOTES_SECRET_BYTES );
			out.number = in.u16 ( );
			break;

		case note_kind::MET:
			out.number = in.u16 ( );
			break;

		default:
			break;

	}

}

bool net::notes_code_read ( const char* given, char* out ) {

	const char* choices = NOTES_CODE_FROM;
	int32_t letters = 0;

	for ( ; *given; given++ ) {

		char one = *given >= 'a' && *given <= 'z' ? static_cast < char > ( *given - 'a' + 'A' ) : *given;
		bool known = false;

		if ( one == '-' || one == ' ' )
			continue;

		for ( int32_t i = 0; i < NOTES_CODE_CHOICES; i++ )
			known = known || choices [ i ] == one;

		if ( !known || letters == NOTES_CODE_LETTERS )
			return false;

		out [ letters++ ] = one;

	}

	return letters == NOTES_CODE_LETTERS;

}

void net::notes_code_say ( const char* code, stock::text& out ) {

	int32_t half = NOTES_CODE_LETTERS / 2;

	out = stock::writer ( ).add ( code, half ).letter ( '-' ).add ( code + half, half ).take ( );

}

const char* net::notes_refusal_name ( note_refusal of ) {

	switch ( of ) {

		case note_refusal::VERSION: return "the relay is of another version";
		case note_refusal::NO_SUCH_CODE: return "no game has that code";
		case note_refusal::TOO_MANY_TRIES: return "too many wrong codes were tried from here; wait a minute";
		case note_refusal::ROOM_FULL: return "the game is full";
		case note_refusal::RELAY_FULL: return "the relay has no room for another game";
		case note_refusal::NO_ANSWER: return "the relay does not answer";
		default: return "nothing was refused";

	}

}