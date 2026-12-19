#include "net/transport/packets/packets.h"
#include "stock/codecs/crc/crc.h"
#include "stock/essentials/endian/endian.h"
#include "stock/memory/bytes/bytes.h"

uint32_t net::packet_check ( const uint8_t* bytes, int32_t size, uint32_t seed ) {

	return stock::crc32c ( bytes, size, seed );

}

void net::packet_seal ( stock::list < uint8_t >& bytes, uint32_t seed ) {

	uint8_t check [ PACKETS_CHECK_BYTES ] = { };

	stock::write_le32 ( check, packet_check ( bytes.data ( ), bytes.count ( ), seed ) );
	bytes.add ( check, PACKETS_CHECK_BYTES );

}

bool net::packet_checked ( const uint8_t* bytes, int32_t size, uint32_t seed ) {

	if ( !bytes || size < PACKETS_CHECK_BYTES + 1 )
		return false;

	return stock::read_le32 ( bytes + size - PACKETS_CHECK_BYTES ) == packet_check ( bytes, size - PACKETS_CHECK_BYTES, seed );

}

uint32_t net::packet_key_seed ( uint64_t key ) {

	return static_cast < uint32_t > ( key ) ^ static_cast < uint32_t > ( key >> 32 ) ^ 0x9E3779B9u;

}

bool net::packet_is_hello ( packet_kind kind ) {

	return kind == packet_kind::REQUEST || kind == packet_kind::CHALLENGE || kind == packet_kind::RESPONSE || kind == packet_kind::ACCEPT || kind == packet_kind::DENY;

}

void net::hello_write ( const hello& made, stock::list < uint8_t >& out ) {

	stock::pack_writer body;

	body.u8 ( static_cast < uint8_t > ( made.kind ) );
	body.u64 ( made.protocol );
	body.u32 ( made.version );
	body.u64 ( made.salt );

	if ( made.kind == packet_kind::CHALLENGE || made.kind == packet_kind::RESPONSE )
		body.raw ( made.token, PACKETS_TOKEN_BYTES );

	if ( made.kind == packet_kind::ACCEPT ) {

		body.u64 ( made.key );
		body.u16 ( made.slot );

	}

	if ( made.kind == packet_kind::DENY )
		body.u8 ( static_cast < uint8_t > ( made.reason ) );

	if ( made.kind == packet_kind::REQUEST || made.kind == packet_kind::RESPONSE )
		while ( body.bytes.count ( ) < PACKETS_HELLO_BYTES - PACKETS_CHECK_BYTES )
			body.u8 ( 0 );

	out = stock::move ( body.bytes );
	packet_seal ( out, PACKETS_HELLO_SEED );

}

bool net::hello_read ( const uint8_t* bytes, int32_t size, hello& out ) {

	out = hello ( );

	if ( !bytes || size < 1 + 8 + 4 + 8 + PACKETS_CHECK_BYTES || size > PACKETS_SIZE_MOST )
		return false;

	packet_kind kind = static_cast < packet_kind > ( bytes [ 0 ] );

	if ( !packet_is_hello ( kind ) )
		return false;

	if ( ( kind == packet_kind::REQUEST || kind == packet_kind::RESPONSE ) != ( size == PACKETS_HELLO_BYTES ) )
		return false;

	if ( !packet_checked ( bytes, size, PACKETS_HELLO_SEED ) )
		return false;

	stock::pack_reader in ( bytes, size - PACKETS_CHECK_BYTES );

	out.kind = static_cast < packet_kind > ( in.u8 ( ) );
	out.protocol = in.u64 ( );
	out.version = in.u32 ( );
	out.salt = in.u64 ( );

	if ( kind == packet_kind::CHALLENGE || kind == packet_kind::RESPONSE )
		in.raw ( out.token, PACKETS_TOKEN_BYTES );

	if ( kind == packet_kind::ACCEPT ) {

		out.key = in.u64 ( );
		out.slot = in.u16 ( );

	}

	if ( kind == packet_kind::DENY ) {

		uint8_t reason = in.u8 ( );

		if ( reason > static_cast < uint8_t > ( deny_reason::VERSION ) )
			return false;

		out.reason = static_cast < deny_reason > ( reason );

	}

	if ( in.failed )
		return false;

	if ( kind == packet_kind::REQUEST || kind == packet_kind::RESPONSE ) {

		while ( in.left_bytes ( ) > 0 )
			if ( in.u8 ( ) != 0 )
				return false;

	} else if ( in.left_bytes ( ) != 0 ) {

		return false;

	}

	return true;

}

void net::header_write ( stock::pack_writer& out, const packet_header& made ) {

	out.u8 ( static_cast < uint8_t > ( made.kind ) );
	out.u16 ( made.sequence );
	out.u16 ( made.ack );
	out.u32 ( made.ack_bits );

}

bool net::header_read ( stock::pack_reader& in, packet_header& out ) {

	uint8_t kind = in.u8 ( );

	out.kind = static_cast < packet_kind > ( kind );
	out.sequence = in.u16 ( );
	out.ack = in.u16 ( );
	out.ack_bits = in.u32 ( );

	return !in.failed && ( out.kind == packet_kind::PAYLOAD || out.kind == packet_kind::DISCONNECT );

}

const char* net::packet_kind_name ( packet_kind kind ) {

	switch ( kind ) {

		case packet_kind::REQUEST: return "request";
		case packet_kind::CHALLENGE: return "challenge";
		case packet_kind::RESPONSE: return "response";
		case packet_kind::ACCEPT: return "accept";
		case packet_kind::DENY: return "deny";
		case packet_kind::PAYLOAD: return "payload";
		case packet_kind::DISCONNECT: return "disconnect";
		default: return "none";

	}

}

const char* net::deny_reason_name ( deny_reason reason ) {

	switch ( reason ) {

		case deny_reason::FULL: return "the server is full";
		case deny_reason::VERSION: return "the server runs another version";
		default: return "refused";

	}

}