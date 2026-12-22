#include "stock/ciphers/signing/signing.h"
#include "stock/essentials/basics/basics.h"
#include "stock/essentials/bits/bits.h"
#include "stock/essentials/endian/endian.h"
#include "stock/memory/bytes/bytes.h"

int32_t stock::signing_digest_size ( digest_kind kind ) {

	return kind == digest_kind::SHA256 ? SHA256_SIZE : kind == digest_kind::SHA384 ? SHA384_SIZE : SHA512_SIZE;

}

void stock::signing_digest ( digest_kind kind, const void* data, int64_t size, uint8_t* out ) {

	if ( kind == digest_kind::SHA256 )
		sha256_of ( data, size, out );
	else if ( kind == digest_kind::SHA384 )
		sha384_of ( data, size, out );
	else
		sha512_of ( data, size, out );

}

bool stock::signing_key ( const uint8_t* value, int32_t size, const uint8_t* exponent, int32_t exponent_size, rsa_key& out ) {

	if ( !out.value.start ( value, size ) || !modular_load ( exponent, exponent_size, out.exponent ) )
		return false;

	out.bits = ( out.value.limbs - 1 ) * 64 + bit_width ( out.value.value.limbs [ out.value.limbs - 1 ] );

	for ( int32_t i = 1; i < MODULAR_LIMBS; i++ )
		if ( out.exponent.limbs [ i ] != 0 )
			return false;

	return out.bits >= SIGNING_KEY_BITS_LEAST && out.exponent.limbs [ 0 ] >= 3 && ( out.exponent.limbs [ 0 ] & 1 ) != 0;

}

bool stock::signing_undo ( const rsa_key& key, const uint8_t* signature, int32_t size, uint8_t* out ) {

	modular_number held;

	if ( size != key.value.bytes || !key.value.read ( signature, size, held ) )
		return false;

	key.value.enter ( held, held );
	key.value.power ( held, key.exponent, held );
	key.value.leave ( held, held );
	key.value.write ( held, out );

	return true;

}

bool stock::signing_plain ( const rsa_key& key, digest_kind kind, const uint8_t* digest, const uint8_t* signature, int32_t size ) {

	uint8_t known [ SIGNING_KNOWN_BYTES ] = { 0x30, 0x31, 0x30, 0x0D, 0x06, 0x09, 0x60, 0x86, 0x48, 0x01, 0x65, 0x03, 0x04, 0x02, 0x01, 0x05, 0x00, 0x04, 0x20 };
	uint8_t found [ MODULAR_BYTES_MOST ] = { };
	uint8_t wanted [ MODULAR_BYTES_MOST ] = { };
	int32_t hashed = signing_digest_size ( kind );
	int32_t filled = size - hashed - SIGNING_KNOWN_BYTES - 1;

	if ( !signing_undo ( key, signature, size, found ) )
		return false;

	known [ 1 ] = static_cast < uint8_t > ( SIGNING_KNOWN_BYTES - 2 + hashed );
	known [ 14 ] = static_cast < uint8_t > ( 1 + static_cast < int32_t > ( kind ) );
	known [ 18 ] = static_cast < uint8_t > ( hashed );
	wanted [ 1 ] = 1;
	bytes_fill ( wanted + 2, 0xFF, filled - 2 );
	bytes_copy ( wanted + filled + 1, known, SIGNING_KNOWN_BYTES );
	bytes_copy ( wanted + filled + 1 + SIGNING_KNOWN_BYTES, digest, hashed );

	return bytes_equal ( found, wanted, size );

}

bool stock::signing_salted ( const rsa_key& key, digest_kind kind, const uint8_t* digest, const uint8_t* signature, int32_t size ) {

	uint8_t found [ MODULAR_BYTES_MOST ] = { };
	uint8_t last [ SHA512_SIZE ] = { };
	int32_t hashed = signing_digest_size ( kind );
	int32_t whole = ( key.bits - 1 + 7 ) / 8;
	int32_t spare = whole * 8 - ( key.bits - 1 );
	int32_t masked = whole - hashed - 1;
	uint8_t* mask = found + ( key.value.bytes - whole );
	const uint8_t* check = mask + masked;

	if ( masked < hashed + 1 || !signing_undo ( key, signature, size, found ) )
		return false;

	if ( ( whole < key.value.bytes && found [ 0 ] != 0 ) || mask [ whole - 1 ] != 0xBC || ( mask [ 0 ] >> ( 8 - spare ) ) != 0 )
		return false;

	for ( int32_t at = 0; at < masked; at += hashed ) {

		uint8_t seed [ SHA512_SIZE + 4 ];
		uint8_t stream [ SHA512_SIZE ];

		bytes_copy ( seed, check, hashed );
		write_be32 ( seed + hashed, static_cast < uint32_t > ( at / hashed ) );
		signing_digest ( kind, seed, hashed + 4, stream );

		for ( int32_t i = 0; i < min ( hashed, masked - at ); i++ )
			mask [ at + i ] ^= stream [ i ];

	}

	mask [ 0 ] &= static_cast < uint8_t > ( 0xFF >> spare );

	int32_t empty = masked - hashed - 1;

	for ( int32_t i = 0; i < empty; i++ )
		if ( mask [ i ] != 0 )
			return false;

	if ( mask [ empty ] != 1 )
		return false;

	uint8_t message [ 8 + SHA512_SIZE * 2 ] = { };

	bytes_copy ( message + 8, digest, hashed );
	bytes_copy ( message + 8 + hashed, mask + empty + 1, hashed );
	signing_digest ( kind, message, 8 + hashed * 2, last );

	return bytes_equal ( last, check, hashed );

}