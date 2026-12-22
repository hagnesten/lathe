#include "tests/ciphers_tests/ciphers_tests.h"
#include "stock/ciphers/chacha/chacha.h"
#include "stock/ciphers/curve25519/curve25519.h"
#include "stock/ciphers/deriving/deriving.h"
#include "stock/ciphers/poly1305/poly1305.h"
#include "stock/ciphers/sealing/sealing.h"
#include "stock/codecs/hex/hex.h"
#include "stock/codecs/hmac/hmac.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/writer/writer.h"

stock::list < uint8_t > tests::ciphers_bytes ( const char* hex ) {

	stock::list < uint8_t > out;

	stock::hex_read ( hex, stock::length ( hex ), out );

	return out;

}

stock::list < uint8_t > tests::ciphers_run ( uint8_t from, int32_t count ) {

	stock::list < uint8_t > out;

	for ( int32_t i = 0; i < count; i++ )
		out.push ( static_cast < uint8_t > ( from + i ) );

	return out;

}

stock::text tests::ciphers_poly1305 ( const char* key, const char* message, int32_t first ) {

	stock::list < uint8_t > secret = ciphers_bytes ( key );
	stock::list < uint8_t > said = ciphers_bytes ( message );
	stock::poly1305 made;
	uint8_t tag [ POLY1305_TAG_BYTES ] = { };

	made.start ( secret.data ( ) );
	made.add ( said.data ( ), first );
	made.add ( said.data ( ) + first, said.count ( ) - first );
	made.finish ( tag );

	return stock::hex_write ( tag, POLY1305_TAG_BYTES );

}

stock::text tests::ciphers_curve ( const char* secret, const char* point ) {

	uint8_t shared [ CURVE25519_BYTES ] = { };

	stock::curve25519_shared ( ciphers_bytes ( secret ).data ( ), ciphers_bytes ( point ).data ( ), shared );

	return stock::hex_write ( shared, CURVE25519_BYTES );

}

void tests::chacha20_matches_the_rfc_8439_vectors ( check& report ) {

	stock::list < uint8_t > key = ciphers_run ( 0, CHACHA_KEY_BYTES );
	stock::chacha20 stream;
	uint8_t block [ CHACHA_BLOCK_BYTES ] = { };

	stream.start ( key.data ( ), ciphers_bytes ( "000000090000004a00000000" ).data ( ), 1 );
	stream.block ( block );
	report.same ( stock::hex_write ( block, CHACHA_BLOCK_BYTES ), "10f1e7e4d13b5915500fdd1fa32071c4c7d1f4c733c068030422aa9ac3d46c4ed2826446079faa0914c2d705d98b02a2b5129cd1de164eb9cbd083e8a2503c4e", "the block of section 2.3.2" );

	const char* said = "Ladies and Gentlemen of the class of '99: If I could offer you only one tip for the future, sunscreen would be it.";
	uint8_t hidden [ 114 ] = { };

	stream.start ( key.data ( ), ciphers_bytes ( "000000000000004a00000000" ).data ( ), 1 );
	stream.apply ( reinterpret_cast < const uint8_t* > ( said ), hidden, 114 );
	report.same ( stock::hex_write ( hidden, 114 ), "6e2e359a2568f98041ba0728dd0d6981e97e7aec1d4360c20a27afccfd9fae0bf91b65c5524733ab8f593dabcd62b3571639d624e65152ab8f530c359f0861d807ca0dbf500d6a6156a38e088a22b65e52bc514d16ccf806818ce91ab77937365af90bbf74a35be6b40b8eedf2785e42874d", "the message of section 2.4.2" );

	stock::list < uint8_t > plain = ciphers_run ( 0, 1000 );
	stock::list < uint8_t > whole = plain;
	stock::list < uint8_t > single = plain;
	int32_t at = 0;

	stream.start ( key.data ( ), key.data ( ), 7 );
	stream.apply ( whole.data ( ), whole.data ( ), whole.count ( ) );
	stream.start ( key.data ( ), key.data ( ), 7 );

	while ( at < 1000 ) {

		int32_t size = stock::min ( 1000 - at, CHACHA_BLOCK_BYTES );

		stream.apply ( single.data ( ) + at, single.data ( ) + at, size );
		at += size;

	}

	report.expect ( stock::bytes_equal ( whole.data ( ), single.data ( ), 1000 ), "four blocks at a time give what one at a time does" );

}

void tests::poly1305_matches_the_rfc_8439_vectors ( check& report ) {

	const char* key = "85d6be7857556d337f4452fe42d506a80103808afb0db2fd4abff6af4149f51b";
	const char* message = "43727970746f6772617068696320466f72756d2052657365617263682047726f7570";

	report.same ( ciphers_poly1305 ( key, message, 0 ), "a8061dc1305136c6c22b8baf0c0127a9", "the message of section 2.5.2" );
	report.same ( ciphers_poly1305 ( key, message, 5 ), "a8061dc1305136c6c22b8baf0c0127a9", "added in two uneven pieces" );
	report.same ( ciphers_poly1305 ( "0200000000000000000000000000000000000000000000000000000000000000", "ffffffffffffffffffffffffffffffff", 0 ), "03000000000000000000000000000000", "vector 7: the sum reaches 2^130 - 5" );
	report.same ( ciphers_poly1305 ( "02000000000000000000000000000000ffffffffffffffffffffffffffffffff", "02000000000000000000000000000000", 0 ), "03000000000000000000000000000000", "vector 8: adding the pad passes 2^128" );
	report.same ( ciphers_poly1305 ( "0100000000000000000000000000000000000000000000000000000000000000", "fffffffffffffffffffffffffffffffff0ffffffffffffffffffffffffffffff11000000000000000000000000000000", 0 ), "05000000000000000000000000000000", "vector 9: a carry runs through every limb" );
	report.same ( ciphers_poly1305 ( "0100000000000000000000000000000000000000000000000000000000000000", "fffffffffffffffffffffffffffffffffbfefefefefefefefefefefefefefefe01010101010101010101010101010101", 0 ), "00000000000000000000000000000000", "vector 10: the sum is exactly 2^130 - 5" );
	report.same ( ciphers_poly1305 ( "0200000000000000000000000000000000000000000000000000000000000000", "fdffffffffffffffffffffffffffffff", 0 ), "faffffffffffffffffffffffffffffff", "vector 11: the sum is just below 2^130 - 5" );

}

void tests::sealing_matches_the_rfc_8439_vector ( check& report ) {

	stock::list < uint8_t > key = ciphers_run ( 0x80, SEALING_KEY_BYTES );
	stock::list < uint8_t > nonce = ciphers_bytes ( "070000004041424344454647" );
	stock::list < uint8_t > seen = ciphers_bytes ( "50515253c0c1c2c3c4c5c6c7" );
	const char* said = "Ladies and Gentlemen of the class of '99: If I could offer you only one tip for the future, sunscreen would be it.";
	uint8_t bytes [ 114 ] = { };
	uint8_t tag [ SEALING_TAG_BYTES ] = { };

	stock::bytes_copy ( bytes, said, 114 );
	stock::sealing_close ( key.data ( ), nonce.data ( ), seen.data ( ), seen.count ( ), bytes, 114, tag );
	report.same ( stock::hex_write ( bytes, 114 ), "d31a8d34648e60db7b86afbc53ef7ec2a4aded51296e08fea9e2b5a736ee62d63dbea45e8ca9671282fafb69da92728b1a71de0a9e060b2905d6a5b67ecd3b3692ddbd7f2d778b8c9803aee328091b58fab324e4fad675945585808b4831d7bc3ff4def08e4b7a9de576d26586cec64b6116", "the message of section 2.8.2" );
	report.same ( stock::hex_write ( tag, SEALING_TAG_BYTES ), "1ae10b594f09e26a7e902ecbd0600691", "and its tag" );
	report.expect ( stock::sealing_open ( key.data ( ), nonce.data ( ), seen.data ( ), seen.count ( ), bytes, 114, tag ) && stock::bytes_equal ( bytes, said, 114 ), "opens to the same message" );

}

void tests::sealing_refuses_any_changed_bit ( check& report ) {

	stock::list < uint8_t > key = ciphers_run ( 1, SEALING_KEY_BYTES );
	stock::list < uint8_t > sent = ciphers_run ( 9, 8 + 40 + SEALING_TAG_BYTES );
	uint8_t nonce [ SEALING_NONCE_BYTES ] = { };
	int32_t opened = 0;
	int32_t touched = 0;

	stock::sealing_nonce ( 0x0102030405060708ull, nonce );
	report.same ( stock::hex_write ( nonce, SEALING_NONCE_BYTES ), "000000000807060504030201", "a packet's number makes its nonce, low byte first" );
	stock::sealing_close ( key.data ( ), nonce, sent.data ( ), 8, sent.data ( ) + 8, 40, sent.data ( ) + 48 );

	for ( int32_t bit = 0; bit < sent.count ( ) * 8; bit++ ) {

		stock::list < uint8_t > got = sent;

		got [ bit / 8 ] ^= static_cast < uint8_t > ( 1 << ( bit % 8 ) );

		stock::list < uint8_t > kept = got;

		opened += stock::sealing_open ( key.data ( ), nonce, got.data ( ), 8, got.data ( ) + 8, 40, got.data ( ) + 48 ) ? 1 : 0;
		touched += stock::bytes_equal ( got.data ( ), kept.data ( ), got.count ( ) ) ? 0 : 1;

	}

	report.same ( opened, 0, "no message with one bit changed in its header, body or tag opens" );
	report.same ( touched, 0, "and a refused message is left as it came" );
	stock::sealing_nonce ( 0x0102030405060709ull, nonce );
	report.expect ( !stock::sealing_open ( key.data ( ), nonce, sent.data ( ), 8, sent.data ( ) + 8, 40, sent.data ( ) + 48 ), "nor does one under another packet's number" );

}

void tests::deriving_matches_the_rfc_5869_vectors ( check& report ) {

	stock::list < uint8_t > secret;
	stock::list < uint8_t > salt = ciphers_run ( 0, 13 );
	stock::list < uint8_t > facts = ciphers_run ( 0xF0, 10 );
	uint8_t key [ DERIVING_KEY_BYTES ] = { };
	uint8_t made [ 82 ] = { };

	secret.fill ( 22, 0x0B );
	stock::hmac_sha256_of ( salt.data ( ), salt.count ( ), secret.data ( ), secret.count ( ), key );
	report.same ( stock::hex_write ( key, DERIVING_KEY_BYTES ), "077709362c2e32df0ddc3f0dc47bba6390b6c73bb50f9c3122ec844ad7c2b3e5", "case 1 extracts" );
	stock::deriving_expand ( key, facts.data ( ), facts.count ( ), made, 42 );
	report.same ( stock::hex_write ( made, 42 ), "3cb25f25faacd57a90434f64d0362f2a2d2d0a90cf1a5a4c5db02d56ecc4c5bf34007208d5b887185865", "and expands" );

	secret = ciphers_run ( 0, 80 );
	salt = ciphers_run ( 0x60, 80 );
	facts = ciphers_run ( 0xB0, 80 );
	stock::hmac_sha256_of ( salt.data ( ), salt.count ( ), secret.data ( ), secret.count ( ), key );
	stock::deriving_expand ( key, facts.data ( ), facts.count ( ), made, 82 );
	report.same ( stock::hex_write ( made, 82 ), "b11e398dc80327a1c8e7f78c596a49344f012eda2d4efad8a050cc4c19afa97c59045a99cac7827271cb41c65e590e09da3275600c2f09b8367793a9aca3db71cc30c58179ec3e87c14c01d5c1f3434f1d87", "case 2, with long inputs, makes three rounds" );

	secret.fill ( 22, 0x0B );
	stock::hmac_sha256_of ( nullptr, 0, secret.data ( ), secret.count ( ), key );
	stock::deriving_expand ( key, nullptr, 0, made, 42 );
	report.same ( stock::hex_write ( made, 42 ), "8da4e775a563c18f715f802a063c5a31b8a11f5c5ee1879ec3454e5f3c738d2d9d201395faa4b61a96c8", "case 3 has neither salt nor facts" );
	report.expect ( !stock::deriving_expand ( key, nullptr, 0, made, DERIVING_MOST + 1 ), "and more than 255 rounds is refused" );

}

void tests::curve25519_matches_the_rfc_7748_vectors ( check& report ) {

	report.same ( ciphers_curve ( "a546e36bf0527c9d3b16154b82465edd62144c0ac1fc5a18506a2244ba449ac4", "e6db6867583030db3594c1a424b15f7c726624ec26b3353b10a903a6d0ab1c4c" ), "c3da55379de9c6908e94ea4df28d084f32eccf03491c71f754b4075577a28552", "the first vector of section 5.2" );
	report.same ( ciphers_curve ( "4b66e9d4d1b4673c5ad22691957d6af5c11b6421e0ea01d42ca4169e7918ba0d", "e5210f12786811d3f4b7959d0538ae2c31dbe7106fc03c3efc4cd549c715a493" ), "95cbde9476e8907d7aade45cb4b873f88b595a68799fa152e6f8f7647aac7957", "the second, whose point has its spare top bit set" );

	uint8_t secret [ CURVE25519_BYTES ] = { 9 };
	uint8_t point [ CURVE25519_BYTES ] = { 9 };

	for ( int32_t i = 0; i < 1000; i++ ) {

		uint8_t shared [ CURVE25519_BYTES ] = { };

		stock::curve25519_shared ( secret, point, shared );
		stock::bytes_copy ( point, secret, CURVE25519_BYTES );
		stock::bytes_copy ( secret, shared, CURVE25519_BYTES );

		if ( i == 0 )
			report.same ( stock::hex_write ( secret, CURVE25519_BYTES ), "422c8e7a6227d7bca1350b3e2bb7279f7897b87bb6854b783c60e80311ae3079", "the repeated vector after one round" );

	}

	report.same ( stock::hex_write ( secret, CURVE25519_BYTES ), "684cf59ba83309552800ef566f2f4d3c1c3887c49360e3875f2eb94d99532c51", "and after a thousand" );

	const char* first = "77076d0a7318a57d3c16c17251b26645df4c2f87ebc0992ab177fba51db92c2a";
	const char* second = "5dab087e624a8a4b79e17f8b83800ee66f3bb1292618b6fd1c2f8b27ff88e0eb";
	uint8_t open [ CURVE25519_BYTES ] = { };

	stock::curve25519_public ( ciphers_bytes ( first ).data ( ), open );
	report.same ( stock::hex_write ( open, CURVE25519_BYTES ), "8520f0098930a754748b7ddcb43ef75a0dbf3a0d26381af4eba4a98eaa9b4e6a", "the public key of section 6.1" );
	report.same ( ciphers_curve ( second, "8520f0098930a754748b7ddcb43ef75a0dbf3a0d26381af4eba4a98eaa9b4e6a" ), "4a5d9d5ba4ce2de1728e3bf480350f25e07e21c947d19e3376f09b3c1e161742", "and the secret both sides reach, from one" );
	report.same ( ciphers_curve ( first, "de9edb7d7b7dc1b4d35b61c2ece435373f8343c85b78674dadfc7e146f882b4f" ), "4a5d9d5ba4ce2de1728e3bf480350f25e07e21c947d19e3376f09b3c1e161742", "and from the other" );

}

void tests::curve25519_refuses_points_of_low_order ( check& report ) {

	stock::list < uint8_t > secret = ciphers_run ( 3, CURVE25519_BYTES );
	const char* points [ 4 ] = { "0000000000000000000000000000000000000000000000000000000000000000", "0100000000000000000000000000000000000000000000000000000000000000", "ecffffffffffffffffffffffffffffffffffffffffffffffffffffffffffff7f", "edffffffffffffffffffffffffffffffffffffffffffffffffffffffffffff7f" };
	uint8_t shared [ CURVE25519_BYTES ] = { };
	int32_t taken = 0;

	for ( const char* point : points )
		taken += stock::curve25519_shared ( secret.data ( ), ciphers_bytes ( point ).data ( ), shared ) ? 1 : 0;

	report.same ( taken, 0, "the points 0, 1, p - 1 and p, which give every secret the same answer, are refused" );

}

void tests::ciphers_tests ( suite& into ) {

	into.add ( "chacha20_matches_the_rfc_8439_vectors", chacha20_matches_the_rfc_8439_vectors );
	into.add ( "poly1305_matches_the_rfc_8439_vectors", poly1305_matches_the_rfc_8439_vectors );
	into.add ( "sealing_matches_the_rfc_8439_vector", sealing_matches_the_rfc_8439_vector );
	into.add ( "sealing_refuses_any_changed_bit", sealing_refuses_any_changed_bit );
	into.add ( "deriving_matches_the_rfc_5869_vectors", deriving_matches_the_rfc_5869_vectors );
	into.add ( "curve25519_matches_the_rfc_7748_vectors", curve25519_matches_the_rfc_7748_vectors );
	into.add ( "curve25519_refuses_points_of_low_order", curve25519_refuses_points_of_low_order );

}