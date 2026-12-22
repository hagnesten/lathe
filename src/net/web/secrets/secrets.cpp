#include "net/web/secrets/secrets.h"
#include "stock/ciphers/deriving/deriving.h"
#include "stock/codecs/hmac/hmac.h"
#include "stock/essentials/endian/endian.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/text/text.h"

void net::secrets_extract ( const uint8_t* salt, const uint8_t* given, uint8_t* out ) {

	const uint8_t nothing [ SECRETS_BYTES ] = { };

	stock::hmac_sha256_of ( salt ? salt : nothing, SECRETS_BYTES, given ? given : nothing, SECRETS_BYTES, out );

}

void net::secrets_expand ( const uint8_t* secret, const char* label, const uint8_t* facts, int32_t facts_size, uint8_t* out, int32_t size ) {

	uint8_t message [ 4 + 6 + SECRETS_LABEL_MOST + SECRETS_BYTES ] = { };
	int32_t letters = stock::length ( label );
	int32_t at = 0;

	stock::write_be16 ( message, static_cast < uint16_t > ( size ) );
	message [ 2 ] = static_cast < uint8_t > ( 6 + letters );
	stock::bytes_copy ( message + 3, "tls13 ", 6 );
	stock::bytes_copy ( message + 9, label, letters );
	at = 9 + letters;
	message [ at++ ] = static_cast < uint8_t > ( facts_size );

	if ( facts_size > 0 )
		stock::bytes_copy ( message + at, facts, facts_size );

	stock::deriving_expand ( secret, message, at + facts_size, out, size );

}

void net::secrets_derive ( const uint8_t* secret, const char* label, const stock::sha256& said, uint8_t* out ) {

	stock::sha256 hash = said;
	uint8_t facts [ SHA256_SIZE ] = { };

	hash.finish ( facts );
	secrets_expand ( secret, label, facts, SHA256_SIZE, out, SECRETS_BYTES );

}

void net::secrets_finished ( const uint8_t* secret, const stock::sha256& said, uint8_t* out ) {

	stock::sha256 hash = said;
	uint8_t key [ SECRETS_BYTES ] = { };
	uint8_t facts [ SHA256_SIZE ] = { };

	hash.finish ( facts );
	secrets_expand ( secret, "finished", nullptr, 0, key, SECRETS_BYTES );
	stock::hmac_sha256_of ( key, SECRETS_BYTES, facts, SHA256_SIZE, out );

}

void net::secrets_header ( record_kind kind, int32_t size, stock::list < uint8_t >& out ) {

	uint8_t header [ SECRETS_HEADER_BYTES ] = { static_cast < uint8_t > ( kind ), 3, 3 };

	stock::write_be16 ( header + 3, static_cast < uint16_t > ( size ) );
	out.add ( header, SECRETS_HEADER_BYTES );

}

void net::traffic_secret::start ( secure_suite with, const uint8_t* from ) {

	suite = with;
	records = 0;
	on = true;
	stock::bytes_copy ( secret, from, SECRETS_BYTES );
	secrets_expand ( secret, "key", nullptr, 0, key, suite == secure_suite::AES_128 ? AES_KEY_BYTES : SEALING_KEY_BYTES );
	secrets_expand ( secret, "iv", nullptr, 0, nonce, SECRETS_NONCE_BYTES );

	if ( suite == secure_suite::AES_128 )
		counting.start ( key );

}

void net::traffic_secret::update ( ) {

	uint8_t next [ SECRETS_BYTES ] = { };

	secrets_expand ( secret, "traffic upd", nullptr, 0, next, SECRETS_BYTES );
	start ( suite, next );

}

void net::traffic_secret::next_nonce ( uint8_t* out ) {

	stock::bytes_copy ( out, nonce, SECRETS_NONCE_BYTES );
	stock::write_be64 ( out + 4, stock::read_be64 ( out + 4 ) ^ records++ );

}

void net::traffic_secret::close ( record_kind kind, const uint8_t* bytes, int32_t size, stock::list < uint8_t >& out ) {

	uint8_t mixed [ SECRETS_NONCE_BYTES ] = { };
	uint8_t tag [ SECRETS_TAG_BYTES ] = { };
	int32_t start = out.count ( );

	next_nonce ( mixed );
	secrets_header ( record_kind::DATA, size + 1 + SECRETS_TAG_BYTES, out );
	out.add ( bytes, size );
	out.push ( static_cast < uint8_t > ( kind ) );

	const uint8_t* header = out.data ( ) + start;
	uint8_t* hidden = out.data ( ) + start + SECRETS_HEADER_BYTES;

	if ( suite == secure_suite::AES_128 )
		counting.close ( mixed, header, SECRETS_HEADER_BYTES, hidden, size + 1, tag );
	else
		stock::sealing_close ( key, mixed, header, SECRETS_HEADER_BYTES, hidden, size + 1, tag );

	out.add ( tag, SECRETS_TAG_BYTES );

}

bool net::traffic_secret::open ( const uint8_t* header, uint8_t* bytes, int32_t& size, record_kind& kind ) {

	uint8_t mixed [ SECRETS_NONCE_BYTES ] = { };

	next_nonce ( mixed );
	size -= SECRETS_TAG_BYTES;

	if ( size < 1 )
		return false;

	if ( suite == secure_suite::AES_128 ? !counting.open ( mixed, header, SECRETS_HEADER_BYTES, bytes, size, bytes + size ) : !stock::sealing_open ( key, mixed, header, SECRETS_HEADER_BYTES, bytes, size, bytes + size ) )
		return false;

	while ( size > 0 && bytes [ size - 1 ] == 0 )
		size--;

	if ( size == 0 )
		return false;

	kind = static_cast < record_kind > ( bytes [ --size ] );

	return size <= SECRETS_PLAIN_MOST;

}