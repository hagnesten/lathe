#include "net/web/secure/secure.h"
#include "os/network/addresses/addresses.h"
#include "os/random/entropy/entropy.h"
#include "stock/essentials/basics/basics.h"
#include "stock/essentials/endian/endian.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/writer/writer.h"

uint32_t net::byte_reader::number ( int32_t count ) {

	const uint8_t* from = raw ( count );
	uint32_t made = 0;

	for ( int32_t i = 0; i < count && from; i++ )
		made = ( made << 8 ) | from [ i ];

	return made;

}

net::byte_reader net::byte_reader::inside ( int32_t length_bytes ) {

	byte_reader made;
	int32_t size = static_cast < int32_t > ( number ( length_bytes ) );

	made.bytes = raw ( size );
	made.left = failed ? 0 : size;
	made.failed = failed;

	return made;

}

const uint8_t* net::byte_reader::raw ( int32_t count ) {

	const uint8_t* from = bytes;

	if ( failed || count > left ) {

		failed = true;
		return nullptr;

	}

	bytes += count;
	left -= count;

	return from;

}

void net::secure_drop ( stock::list < uint8_t >& from, int32_t amount ) {

	int32_t kept = from.count ( ) - amount;

	stock::bytes_move ( from.data ( ), from.data ( ) + amount, kept );
	from.resize ( kept );

}

void net::secure_number ( uint32_t value, int32_t count, stock::list < uint8_t >& out ) {

	for ( int32_t i = count - 1; i >= 0; i-- )
		out.push ( static_cast < uint8_t > ( value >> ( i * 8 ) ) );

}

void net::secure_length ( stock::list < uint8_t >& out, int32_t from, int32_t count ) {

	uint32_t size = static_cast < uint32_t > ( out.count ( ) - from );

	for ( int32_t i = 0; i < count; i++ )
		out [ from - 1 - i ] = static_cast < uint8_t > ( size >> ( i * 8 ) );

}

bool net::secure_fail ( secure_client& of, const char* why ) {

	of.state = secure_state::FAILED;
	of.problem = stock::text ( why );

	return false;

}

void net::secure_say ( secure_client& of, const stock::list < uint8_t >& message ) {

	of.said.add ( message.data ( ), message.count ( ) );

	if ( of.outward.on ) {

		of.outward.close ( record_kind::HANDSHAKE, message.data ( ), message.count ( ), of.outgoing );
		return;

	}

	secrets_header ( record_kind::HANDSHAKE, message.count ( ), of.outgoing );
	of.outgoing.add ( message.data ( ), message.count ( ) );

}

void net::secure_greeting ( const secure_client& of, const uint8_t* random, stock::list < uint8_t >& out ) {

	const uint16_t signatures [ 8 ] = { 0x0403, 0x0503, 0x0804, 0x0805, 0x0806, 0x0401, 0x0501, 0x0601 };
	uint8_t open_key [ CURVE25519_BYTES ] = { };
	os::net_address numeric;

	stock::curve25519_public ( of.secret, open_key );
	secure_number ( static_cast < uint32_t > ( secure_message::CLIENT_HELLO ) << 24, 4, out );
	secure_number ( 0x0303, 2, out );
	out.add ( random, 32 );
	secure_number ( static_cast < uint32_t > ( of.session_size ), 1, out );
	out.add ( of.session, of.session_size );
	secure_number ( 4, 2, out );
	secure_number ( static_cast < uint32_t > ( secure_suite::CHACHA_20 ), 2, out );
	secure_number ( static_cast < uint32_t > ( secure_suite::AES_128 ), 2, out );
	secure_number ( 0x0100, 2, out );
	secure_number ( 0, 2, out );

	int32_t extensions = out.count ( );

	if ( !os::address_parse ( of.name.get ( ), numeric ) ) {

		uint32_t letters = static_cast < uint32_t > ( of.name.size ( ) );

		secure_number ( static_cast < uint32_t > ( secure_extension::NAME ), 2, out );
		secure_number ( letters + 5, 2, out );
		secure_number ( letters + 3, 2, out );
		secure_number ( 0, 1, out );
		secure_number ( letters, 2, out );
		out.add ( reinterpret_cast < const uint8_t* > ( of.name.get ( ) ), of.name.size ( ) );

	}

	secure_number ( static_cast < uint32_t > ( secure_extension::GROUPS ), 2, out );
	secure_number ( 4, 2, out );
	secure_number ( 2, 2, out );
	secure_number ( SECURE_GROUP_X25519, 2, out );
	secure_number ( static_cast < uint32_t > ( secure_extension::SIGNATURES ), 2, out );
	secure_number ( sizeof ( signatures ) + 2, 2, out );
	secure_number ( sizeof ( signatures ), 2, out );

	for ( uint16_t one : signatures )
		secure_number ( one, 2, out );

	secure_number ( static_cast < uint32_t > ( secure_extension::VERSIONS ), 2, out );
	secure_number ( 3, 2, out );
	secure_number ( 2, 1, out );
	secure_number ( SECURE_VERSION, 2, out );
	secure_number ( static_cast < uint32_t > ( secure_extension::KEY ), 2, out );
	secure_number ( CURVE25519_BYTES + 6, 2, out );
	secure_number ( CURVE25519_BYTES + 4, 2, out );
	secure_number ( SECURE_GROUP_X25519, 2, out );
	secure_number ( CURVE25519_BYTES, 2, out );
	out.add ( open_key, CURVE25519_BYTES );
	secure_length ( out, extensions, 2 );
	secure_length ( out, 4, 3 );

}

bool net::secure_start ( secure_client& of, const stock::text& name, const stock::list < certificate >* roots, int64_t today ) {

	uint8_t random [ 32 ] = { };
	stock::list < uint8_t > hello;

	of = secure_client ( );
	of.name = name;
	of.roots = roots;
	of.today = today;
	of.session_size = sizeof ( of.session );

	if ( !os::entropy_fill ( random, sizeof ( random ) ) || !os::entropy_fill ( of.session, sizeof ( of.session ) ) || !os::entropy_fill ( of.secret, sizeof ( of.secret ) ) )
		return secure_fail ( of, "this computer gives no random numbers" );

	secure_greeting ( of, random, hello );
	secure_say ( of, hello );
	of.state = secure_state::GREETED;

	return true;

}

bool net::secure_feed ( secure_client& of, const uint8_t* bytes, int32_t size ) {

	int32_t at = 0;

	of.received.add ( bytes, size );

	while ( of.state != secure_state::FAILED && of.state != secure_state::ENDED && of.received.count ( ) - at >= SECRETS_HEADER_BYTES ) {

		uint8_t* header = of.received.data ( ) + at;
		int32_t length = stock::read_be16 ( header + 3 );
		record_kind kind = static_cast < record_kind > ( header [ 0 ] );

		if ( header [ 1 ] != 3 || length > SECRETS_RECORD_MOST )
			return secure_fail ( of, "the server does not speak TLS" );

		if ( of.received.count ( ) - at - SECRETS_HEADER_BYTES < length )
			break;

		at += SECRETS_HEADER_BYTES + length;

		if ( kind == record_kind::CHANGE && of.state < secure_state::OPEN && length == 1 && header [ SECRETS_HEADER_BYTES ] == 1 )
			continue;

		if ( of.inward.on && ( kind != record_kind::DATA || !of.inward.open ( header, header + SECRETS_HEADER_BYTES, length, kind ) ) )
			return secure_fail ( of, "what the server sent was changed on the way" );

		if ( !secure_record ( of, kind, header + SECRETS_HEADER_BYTES, length ) )
			return false;

	}

	secure_drop ( of.received, at );

	return of.state != secure_state::FAILED;

}

bool net::secure_record ( secure_client& of, record_kind kind, const uint8_t* bytes, int32_t size ) {

	if ( kind == record_kind::HANDSHAKE && size > 0 ) {

		of.messages.add ( bytes, size );
		return secure_messages ( of );

	}

	if ( !of.messages.empty ( ) )
		return secure_fail ( of, "the server broke off in the middle of a message" );

	if ( kind == record_kind::DATA && of.state == secure_state::OPEN ) {

		of.plain.add ( bytes, size );
		return true;

	}

	if ( kind != record_kind::ALERT || size != 2 )
		return secure_fail ( of, "the server sent what does not belong there" );

	if ( bytes [ 1 ] == 0 && of.state == secure_state::OPEN ) {

		of.state = secure_state::ENDED;
		return true;

	}

	secure_fail ( of, "" );
	of.problem = stock::writer ( ).add ( bytes [ 1 ] == 70 || bytes [ 1 ] == 40 ? "the server does not offer TLS 1.3 with what Lathe speaks, alert " : "the server ended the connection with alert " ).number ( bytes [ 1 ] ).take ( );

	return false;

}

bool net::secure_messages ( secure_client& of ) {

	while ( of.messages.count ( ) >= 4 ) {

		int32_t size = static_cast < int32_t > ( stock::read_be32 ( of.messages.data ( ) ) & 0xFFFFFF ) + 4;

		if ( size > SECURE_MESSAGE_MOST )
			return secure_fail ( of, "the server sent a message that is too long" );

		if ( of.messages.count ( ) < size )
			return true;

		stock::list < uint8_t > whole;
		secure_message kind = static_cast < secure_message > ( of.messages [ 0 ] );
		bool turns = kind == secure_message::SERVER_HELLO || kind == secure_message::FINISHED || kind == secure_message::KEY_UPDATE;

		whole.add ( of.messages.data ( ), size );
		secure_drop ( of.messages, size );

		if ( turns && !of.messages.empty ( ) )
			return secure_fail ( of, "the server sent more before it changed its key" );

		if ( !secure_message_take ( of, kind, whole.data ( ), size ) )
			return false;

	}

	return true;

}

bool net::secure_message_take ( secure_client& of, secure_message kind, const uint8_t* whole, int32_t size ) {

	byte_reader in;
	bool fine = false;

	in.bytes = whole + 4;
	in.left = size - 4;

	if ( of.state == secure_state::OPEN ) {

		if ( kind == secure_message::KEY_UPDATE )
			return secure_turn_key ( of, in );

		return kind == secure_message::TICKET || secure_fail ( of, "the server sent what does not belong there" );

	}

	if ( kind == secure_message::SERVER_HELLO && of.state == secure_state::GREETED ) {

		of.said.add ( whole, size );
		return secure_answer ( of, in );

	}

	if ( kind == secure_message::EXTENSIONS && of.state == secure_state::ANSWERED )
		fine = secure_facts ( of, in );

	if ( kind == secure_message::CERTIFICATE_ASKED && of.state == secure_state::FACTS && !of.asked ) {

		byte_reader with = in.inside ( 1 );

		of.asked = true;
		of.asked_with.add ( with.bytes, with.left );
		fine = !in.failed || secure_fail ( of, "the server's question is damaged" );

	}

	if ( kind == secure_message::CERTIFICATE && of.state == secure_state::FACTS )
		fine = secure_shown ( of, in );

	if ( kind == secure_message::CERTIFICATE_PROOF && of.state == secure_state::SHOWN )
		fine = secure_proof ( of, in );

	if ( kind == secure_message::FINISHED && of.state == secure_state::PROVEN )
		return secure_finish ( of, in );

	of.said.add ( whole, size );

	return fine || of.state == secure_state::FAILED ? fine : secure_fail ( of, "the server's messages are out of order" );

}

bool net::secure_answer ( secure_client& of, byte_reader& in ) {

	uint8_t retry [ SHA256_SIZE ] = { };
	uint8_t shared [ CURVE25519_BYTES ] = { };
	uint8_t early [ SECRETS_BYTES ] = { };
	uint8_t derived [ SECRETS_BYTES ] = { };
	uint8_t handshake [ SECRETS_BYTES ] = { };
	uint8_t theirs [ SECRETS_BYTES ] = { };
	uint8_t ours [ SECRETS_BYTES ] = { };
	uint32_t version = in.number ( 2 );
	const uint8_t* random = in.raw ( 32 );
	byte_reader session = in.inside ( 1 );
	uint32_t suite = in.number ( 2 );
	uint32_t squeezed = in.number ( 1 );
	byte_reader extensions = in.inside ( 2 );
	const uint8_t* key = nullptr;
	uint32_t chosen = 0;

	if ( in.failed || in.left > 0 || version != 0x0303 || squeezed != 0 )
		return secure_fail ( of, "the server's answer is damaged" );

	while ( extensions.left > 0 && !extensions.failed ) {

		secure_extension which = static_cast < secure_extension > ( extensions.number ( 2 ) );
		byte_reader one = extensions.inside ( 2 );

		if ( which == secure_extension::VERSIONS )
			chosen = one.number ( 2 );

		if ( which == secure_extension::KEY && one.number ( 2 ) == SECURE_GROUP_X25519 && one.number ( 2 ) == CURVE25519_BYTES )
			key = one.raw ( CURVE25519_BYTES );

	}

	stock::sha256_of ( "HelloRetryRequest", 17, retry );

	if ( extensions.failed || chosen != SECURE_VERSION )
		return secure_fail ( of, "the server does not offer TLS 1.3" );

	if ( stock::bytes_equal ( random, retry, 32 ) || !key )
		return secure_fail ( of, "the server does not offer a key exchange over X25519" );

	if ( session.left != of.session_size || !stock::bytes_equal ( session.bytes, of.session, of.session_size ) || ( suite != static_cast < uint32_t > ( secure_suite::AES_128 ) && suite != static_cast < uint32_t > ( secure_suite::CHACHA_20 ) ) )
		return secure_fail ( of, "the server answered something that was not asked" );

	if ( !stock::curve25519_shared ( of.secret, key, shared ) )
		return secure_fail ( of, "the server's key is worthless" );

	const stock::sha256 nothing;
	const secure_suite with = static_cast < secure_suite > ( suite );

	secrets_extract ( nullptr, nullptr, early );
	secrets_derive ( early, "derived", nothing, derived );
	secrets_extract ( derived, shared, handshake );
	secrets_derive ( handshake, "s hs traffic", of.said, theirs );
	secrets_derive ( handshake, "c hs traffic", of.said, ours );
	secrets_derive ( handshake, "derived", nothing, derived );
	secrets_extract ( derived, nullptr, of.master );
	of.inward.start ( with, theirs );
	of.outward.start ( with, ours );
	stock::bytes_zero ( of.secret, sizeof ( of.secret ) );
	of.state = secure_state::ANSWERED;

	return true;

}

bool net::secure_facts ( secure_client& of, byte_reader& in ) {

	byte_reader extensions = in.inside ( 2 );

	while ( extensions.left > 0 && !extensions.failed ) {

		secure_extension which = static_cast < secure_extension > ( extensions.number ( 2 ) );

		extensions.inside ( 2 );

		if ( which != secure_extension::NAME && which != secure_extension::GROUPS )
			return secure_fail ( of, "the server answered something that was not asked" );

	}

	if ( in.failed || in.left > 0 || extensions.failed )
		return secure_fail ( of, "the server's facts are damaged" );

	of.state = secure_state::FACTS;

	return true;

}

bool net::secure_shown ( secure_client& of, byte_reader& in ) {

	byte_reader with = in.inside ( 1 );
	byte_reader all = in.inside ( 3 );

	while ( all.left > 0 && !all.failed ) {

		byte_reader one = all.inside ( 3 );

		all.inside ( 2 );
		of.chain.push ( certificate ( ) );

		if ( all.failed || of.chain.count ( ) > CERTIFICATES_CHAIN_MOST || !certificate_read ( one.bytes, one.left, of.chain.back ( ) ) )
			return secure_fail ( of, certificate_fault_name ( certificate_fault::DAMAGED ) );

	}

	if ( in.failed || in.left > 0 || with.left > 0 || of.chain.empty ( ) )
		return secure_fail ( of, certificate_fault_name ( certificate_fault::DAMAGED ) );

	of.state = secure_state::SHOWN;

	return true;

}

bool net::secure_proof ( secure_client& of, byte_reader& in ) {

	const char* about = "TLS 1.3, server CertificateVerify";
	uint8_t message [ 64 + 34 + SHA256_SIZE ] = { };
	uint32_t scheme = in.number ( 2 );
	byte_reader signature = in.inside ( 2 );
	stock::sha256 hash = of.said;
	certificate_signature how = certificate_signature::UNKNOWN;
	stock::digest_kind kind = stock::digest_kind::SHA256;

	if ( scheme >= 0x0804 && scheme <= 0x0806 ) {

		how = certificate_signature::RSA_SALTED;
		kind = static_cast < stock::digest_kind > ( scheme - 0x0804 );

	} else if ( ( scheme == 0x0403 && of.chain [ 0 ].key_kind == certificate_key::P256 ) || ( scheme == 0x0503 && of.chain [ 0 ].key_kind == certificate_key::P384 ) ) {

		how = certificate_signature::CURVE;
		kind = scheme == 0x0403 ? stock::digest_kind::SHA256 : stock::digest_kind::SHA384;

	}

	stock::bytes_fill ( message, ' ', 64 );
	stock::bytes_copy ( message + 64, about, 33 );
	hash.finish ( message + 98 );

	if ( in.failed || in.left > 0 || !certificate_verify ( of.chain [ 0 ], how, kind, message, sizeof ( message ), signature.bytes, signature.left ) )
		return secure_fail ( of, "the server does not hold the key of its certificate" );

	of.state = secure_state::PROVEN;

	return true;

}

bool net::secure_finish ( secure_client& of, byte_reader& in ) {

	uint8_t wanted [ SHA256_SIZE ] = { };
	uint8_t theirs [ SECRETS_BYTES ] = { };
	uint8_t ours [ SECRETS_BYTES ] = { };
	const uint8_t* whole = in.bytes - 4;
	const uint8_t* given = in.raw ( SHA256_SIZE );
	secure_suite suite = of.inward.suite;

	secrets_finished ( of.inward.secret, of.said, wanted );

	if ( in.failed || in.left > 0 || !stock::sealing_same ( given, wanted, SHA256_SIZE ) )
		return secure_fail ( of, "what the server sent was changed on the way" );

	of.said.add ( whole, 4 + SHA256_SIZE );
	secrets_derive ( of.master, "s ap traffic", of.said, theirs );
	secrets_derive ( of.master, "c ap traffic", of.said, ours );
	of.inward.start ( suite, theirs );

	stock::list < certificate > found;

	if ( !of.roots )
		certificate_trusted ( of.chain, found );

	certificate_fault fault = certificate_chain ( of.chain, of.roots ? *of.roots : found, of.name, of.today );

	if ( fault != certificate_fault::NONE )
		return secure_fail ( of, certificate_fault_name ( fault ) );

	secure_reply ( of );
	of.outward.start ( suite, ours );
	stock::bytes_zero ( of.master, sizeof ( of.master ) );
	of.state = secure_state::OPEN;

	return true;

}

void net::secure_reply ( secure_client& of ) {

	stock::list < uint8_t > message;
	uint8_t proof [ SHA256_SIZE ] = { };
	uint8_t change = 1;

	secrets_header ( record_kind::CHANGE, 1, of.outgoing );
	of.outgoing.push ( change );

	if ( of.asked ) {

		secure_number ( static_cast < uint32_t > ( secure_message::CERTIFICATE ) << 24, 4, message );
		secure_number ( static_cast < uint32_t > ( of.asked_with.count ( ) ), 1, message );
		message.add ( of.asked_with.data ( ), of.asked_with.count ( ) );
		secure_number ( 0, 3, message );
		secure_length ( message, 4, 3 );
		secure_say ( of, message );
		message.clear ( );

	}

	secrets_finished ( of.outward.secret, of.said, proof );
	secure_number ( ( static_cast < uint32_t > ( secure_message::FINISHED ) << 24 ) | SHA256_SIZE, 4, message );
	message.add ( proof, SHA256_SIZE );
	secure_say ( of, message );

}

bool net::secure_turn_key ( secure_client& of, byte_reader& in ) {

	uint32_t wants = in.number ( 1 );
	const uint8_t message [ 5 ] = { static_cast < uint8_t > ( secure_message::KEY_UPDATE ), 0, 0, 1, 0 };

	if ( in.failed || in.left > 0 || wants > 1 )
		return secure_fail ( of, "the server's change of key is damaged" );

	of.inward.update ( );

	if ( wants == 1 ) {

		of.outward.close ( record_kind::HANDSHAKE, message, sizeof ( message ), of.outgoing );
		of.outward.update ( );

	}

	return true;

}

bool net::secure_send ( secure_client& of, const uint8_t* bytes, int32_t size ) {

	const uint8_t message [ 5 ] = { static_cast < uint8_t > ( secure_message::KEY_UPDATE ), 0, 0, 1, 0 };

	if ( of.state != secure_state::OPEN )
		return false;

	for ( int32_t at = 0; at < size; at += SECRETS_PLAIN_MOST ) {

		if ( of.outward.records >= SECURE_RECORDS_A_KEY ) {

			of.outward.close ( record_kind::HANDSHAKE, message, sizeof ( message ), of.outgoing );
			of.outward.update ( );

		}

		of.outward.close ( record_kind::DATA, bytes + at, stock::min ( size - at, SECRETS_PLAIN_MOST ), of.outgoing );

	}

	return true;

}

void net::secure_end ( secure_client& of ) {

	const uint8_t goodbye [ 2 ] = { 1, 0 };

	if ( of.state == secure_state::OPEN )
		of.outward.close ( record_kind::ALERT, goodbye, sizeof ( goodbye ), of.outgoing );

	of.state = secure_state::ENDED;

}