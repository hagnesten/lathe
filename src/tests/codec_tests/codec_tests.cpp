#include "tests/codec_tests/codec_tests.h"
#include "stock/codecs/adler/adler.h"
#include "stock/codecs/base64/base64.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/codecs/crc/crc.h"
#include "stock/essentials/endian/endian.h"
#include "stock/codecs/hex/hex.h"
#include "stock/memory/allocator/allocator.h"
#include "stock/codecs/sha/sha.h"

void tests::endian_reads_and_writes_both_orders ( check& report ) {

	uint8_t bytes [ 9 ] = { 0x00, 0x01, 0x23, 0x45, 0x67, 0x89, 0xAB, 0xCD, 0xEF };
	uint8_t made [ 9 ] = { };

	report.expect ( stock::read_le16 ( bytes + 1 ) == 0x2301 && stock::read_be16 ( bytes + 1 ) == 0x0123, "16 bits in both orders at an odd address" );
	report.expect ( stock::read_le32 ( bytes + 1 ) == 0x67452301u && stock::read_be32 ( bytes + 1 ) == 0x01234567u, "32 bits in both orders" );
	report.expect ( stock::read_le64 ( bytes + 1 ) == 0xEFCDAB8967452301ull && stock::read_be64 ( bytes + 1 ) == 0x0123456789ABCDEFull, "64 bits in both orders" );
	stock::write_be64 ( made + 1, 0x0123456789ABCDEFull );
	report.expect ( stock::bytes_equal ( made, bytes, 9 ), "writing 64 bits high byte first" );
	stock::write_le64 ( made + 1, 0xEFCDAB8967452301ull );
	report.expect ( stock::bytes_equal ( made, bytes, 9 ), "writing 64 bits low byte first" );
	stock::bytes_zero ( made, 9 );
	stock::write_be32 ( made + 1, 0x01234567u );
	stock::write_le32 ( made + 5, 0xEFCDAB89u );
	report.expect ( stock::bytes_equal ( made, bytes, 9 ), "writing 32 bits in both orders" );
	stock::bytes_zero ( made, 9 );
	stock::write_be16 ( made + 1, 0x0123 );
	stock::write_le16 ( made + 3, 0x6745 );
	report.expect ( stock::bytes_equal ( made, bytes, 5 ), "writing 16 bits in both orders" );
	report.expect ( stock::flip_16 ( 0x1234 ) == 0x3412 && stock::flip_32 ( 0x12345678u ) == 0x78563412u && stock::flip_64 ( 0x0102030405060708ull ) == 0x0807060504030201ull, "flipping the byte order" );

}

void tests::crc32_matches_the_published_check_values ( check& report ) {

	const char* fox = "The quick brown fox jumps over the lazy dog";

	report.same ( stock::crc32 ( "", 0 ), 0, "nothing sums to zero" );
	report.same ( stock::crc32 ( "123456789", 9 ), 0xCBF43926u, "the check value of the catalogue" );
	report.same ( stock::crc32 ( "a", 1 ), 0xE8B7BE43u, "one letter" );
	report.same ( stock::crc32 ( "abc", 3 ), 0x352441C2u, "three letters" );
	report.same ( stock::crc32 ( fox, stock::length ( fox ) ), 0x414FA339u, "a sentence" );
	report.same ( stock::crc32 ( "IEND", 4 ), 0xAE426082u, "the last chunk of every PNG file" );

}

void tests::crc32c_matches_the_rfc_3720_vectors ( check& report ) {

	uint8_t bytes [ 32 ];

	report.same ( stock::crc32c ( "", 0 ), 0, "nothing sums to zero" );
	report.same ( stock::crc32c ( "123456789", 9 ), 0xE3069283u, "the check value of the catalogue" );
	stock::bytes_zero ( bytes, 32 );
	report.same ( stock::crc32c ( bytes, 32 ), 0x8A9136AAu, "32 bytes of zeros" );
	stock::bytes_fill ( bytes, 0xFF, 32 );
	report.same ( stock::crc32c ( bytes, 32 ), 0x62A8AB43u, "32 bytes of ones" );

	for ( int32_t i = 0; i < 32; i++ )
		bytes [ i ] = static_cast < uint8_t > ( i );

	report.same ( stock::crc32c ( bytes, 32 ), 0x46DD794Eu, "32 rising bytes" );

	for ( int32_t i = 0; i < 32; i++ )
		bytes [ i ] = static_cast < uint8_t > ( 31 - i );

	report.same ( stock::crc32c ( bytes, 32 ), 0x113FDB5Cu, "32 falling bytes" );

}

void tests::crc_continues_across_pieces ( check& report ) {

	uint8_t bytes [ 301 ];
	uint32_t seed = 99;
	uint32_t slow = 0xFFFFFFFFu;
	uint32_t slow_c = 0xFFFFFFFFu;

	for ( int32_t i = 0; i < 301; i++ ) {

		seed = seed * 1664525u + 1013904223u;
		bytes [ i ] = static_cast < uint8_t > ( seed >> 24 );

	}

	for ( int32_t i = 1; i < 301; i++ ) {

		slow ^= bytes [ i ];
		slow_c ^= bytes [ i ];

		for ( int32_t bit = 0; bit < 8; bit++ ) {

			slow = ( slow >> 1 ) ^ ( ( slow & 1 ) != 0 ? CRC_POLYNOMIAL_ZLIB : 0 );
			slow_c = ( slow_c >> 1 ) ^ ( ( slow_c & 1 ) != 0 ? CRC_POLYNOMIAL_CASTAGNOLI : 0 );

		}

	}

	uint32_t whole = stock::crc32 ( bytes + 1, 300 );
	uint32_t whole_c = stock::crc32c ( bytes + 1, 300 );
	bool joined = true;

	report.same ( whole, ~slow, "the table walk equals the bit by bit sum" );
	report.same ( whole_c, ~slow_c, "the same for the Castagnoli polynomial" );

	for ( int32_t cut = 0; cut <= 300; cut++ ) {

		joined = joined && stock::crc32 ( bytes + 1 + cut, 300 - cut, stock::crc32 ( bytes + 1, cut ) ) == whole;
		joined = joined && stock::crc32c ( bytes + 1 + cut, 300 - cut, stock::crc32c ( bytes + 1, cut ) ) == whole_c;

	}

	report.expect ( joined, "a sum carried over any cut equals the sum of the whole" );

}

void tests::adler32_matches_hand_worked_sums ( check& report ) {

	report.same ( stock::adler32 ( "", 0 ), 1, "nothing sums to one" );
	report.same ( stock::adler32 ( "a", 1 ), 0x00620062u, "one letter" );
	report.same ( stock::adler32 ( "abc", 3 ), 0x024D0127u, "three letters" );
	report.same ( stock::adler32 ( "123456789", 9 ), 0x091E01DEu, "nine digits" );
	report.same ( stock::adler32 ( "Wikipedia", 9 ), 0x11E60398u, "the worked example" );
	report.same ( stock::adler32 ( "pedia", 5, stock::adler32 ( "Wiki", 4 ) ), 0x11E60398u, "a sum carried across two pieces" );

}

void tests::adler32_survives_long_runs_of_high_bytes ( check& report ) {

	int32_t size = 1000003;
	uint8_t* bytes = static_cast < uint8_t* > ( stock::allocate ( size, stock::memory_tag::TESTS ) );
	uint32_t low = 1;
	uint32_t high = 0;
	uint32_t seed = 7;

	stock::bytes_fill ( bytes, 0xFF, size );

	for ( int32_t i = 600000; i < size; i++ ) {

		seed = seed * 1664525u + 1013904223u;
		bytes [ i ] = static_cast < uint8_t > ( seed >> 24 );

	}

	for ( int32_t i = 0; i < size; i++ ) {

		low = ( low + bytes [ i ] ) % ADLER_MODULUS;
		high = ( high + low ) % ADLER_MODULUS;

	}

	report.same ( stock::adler32 ( bytes, size ), ( high << 16 ) | low, "a megabyte in one call equals the byte by byte sum" );
	report.same ( stock::adler32 ( bytes + 5551, size - 5551, stock::adler32 ( bytes, 5551 ) ), ( high << 16 ) | low, "and in two pieces" );
	stock::release ( bytes );

}

void tests::sha_constants_come_out_as_published ( check& report ) {

	report.expect ( stock::sha_table.start [ 0 ] == 0x6A09E667F3BCC908ull && stock::sha_table.start [ 7 ] == 0x5BE0CD19137E2179ull, "the square roots of the first and eighth prime" );
	report.expect ( stock::sha_table.rounds [ 0 ] == 0x428A2F98D728AE22ull && stock::sha_table.rounds [ 1 ] == 0x7137449123EF65CDull, "the cube roots of 2 and 3" );
	report.expect ( stock::sha_table.rounds [ 63 ] >> 32 == 0xC67178F2u, "the last SHA-256 round constant" );
	report.expect ( stock::sha_table.rounds [ 79 ] == 0x6C44198C4A475817ull, "the last SHA-512 round constant" );

}

void tests::sha1_matches_the_fips_vectors ( check& report ) {

	const char* long_message = "abcdbcdecdefdefgefghfghighijhijkijkljklmklmnlmnomnopnopq";
	uint8_t digest [ SHA1_SIZE ];
	char letters [ 1000 ];
	stock::sha1 million;

	stock::sha1_of ( "", 0, digest );
	report.same ( stock::hex_write ( digest, SHA1_SIZE ), "da39a3ee5e6b4b0d3255bfef95601890afd80709", "the empty message" );
	stock::sha1_of ( "abc", 3, digest );
	report.same ( stock::hex_write ( digest, SHA1_SIZE ), "a9993e364706816aba3e25717850c26c9cd0d89d", "abc" );
	stock::sha1_of ( long_message, stock::length ( long_message ), digest );
	report.same ( stock::hex_write ( digest, SHA1_SIZE ), "84983e441c3bd26ebaae4aa1f95129e5e54670f1", "the 448 bit message" );
	stock::bytes_fill ( letters, 'a', 1000 );

	for ( int32_t i = 0; i < 1000; i++ )
		million.add ( letters, 1000 );

	million.finish ( digest );
	report.same ( stock::hex_write ( digest, SHA1_SIZE ), "34aa973cd4c4daa4f61eeb2bdbad27316534016f", "a million letters" );

}

void tests::sha256_matches_the_fips_vectors ( check& report ) {

	const char* long_message = "abcdbcdecdefdefgefghfghighijhijkijkljklmklmnlmnomnopnopq";
	uint8_t digest [ SHA256_SIZE ];
	char letters [ 1000 ];
	stock::sha256 million;

	stock::sha256_of ( "", 0, digest );
	report.same ( stock::hex_write ( digest, SHA256_SIZE ), "e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855", "the empty message" );
	stock::sha256_of ( "abc", 3, digest );
	report.same ( stock::hex_write ( digest, SHA256_SIZE ), "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad", "abc" );
	stock::sha256_of ( long_message, stock::length ( long_message ), digest );
	report.same ( stock::hex_write ( digest, SHA256_SIZE ), "248d6a61d20638b8e5c026930c3e6039a33ce45964ff2167f6ecedd419db06c1", "the 448 bit message" );
	stock::bytes_fill ( letters, 'a', 1000 );

	for ( int32_t i = 0; i < 1000; i++ )
		million.add ( letters, 1000 );

	million.finish ( digest );
	report.same ( stock::hex_write ( digest, SHA256_SIZE ), "cdc76e5c9914fb9281a1c7e284d73e67f1809a48a497200e046d39ccc7112cd0", "a million letters" );

}

void tests::sha512_matches_the_fips_vectors ( check& report ) {

	const char* long_message = "abcdefghbcdefghicdefghijdefghijkefghijklfghijklmghijklmnhijklmnoijklmnopjklmnopqklmnopqrlmnopqrsmnopqrstnopqrstu";
	uint8_t digest [ SHA512_SIZE ];
	char letters [ 1000 ];
	stock::sha512 million;

	stock::sha512_of ( "", 0, digest );
	report.same ( stock::hex_write ( digest, SHA512_SIZE ), "cf83e1357eefb8bdf1542850d66d8007d620e4050b5715dc83f4a921d36ce9ce47d0d13c5d85f2b0ff8318d2877eec2f63b931bd47417a81a538327af927da3e", "the empty message" );
	stock::sha512_of ( "abc", 3, digest );
	report.same ( stock::hex_write ( digest, SHA512_SIZE ), "ddaf35a193617abacc417349ae20413112e6fa4e89a97ea20a9eeee64b55d39a2192992a274fc1a836ba3c23a3feebbd454d4423643ce80e2a9ac94fa54ca49f", "abc" );
	stock::sha512_of ( long_message, stock::length ( long_message ), digest );
	report.same ( stock::hex_write ( digest, SHA512_SIZE ), "8e959b75dae313da8cf4f72814fc143f8f7779c6eb9f7fa17299aeadb6889018501d289e4900f7e4331b99dec4b5433ac7d329eeb6dd26545e96e55b874be909", "the 896 bit message" );
	stock::bytes_fill ( letters, 'a', 1000 );

	for ( int32_t i = 0; i < 1000; i++ )
		million.add ( letters, 1000 );

	million.finish ( digest );
	report.same ( stock::hex_write ( digest, SHA512_SIZE ), "e718483d0ce769644e2e42c7bc15b4638e1f98b13b2044285632a803afa973ebde0ff244877ea60a4cb0432ce577c31beb009c5c2c49aa2e4eadb217ad8cc09b", "a million letters" );

}

void tests::sha_digest_does_not_depend_on_piece_sizes ( check& report ) {

	uint8_t bytes [ 700 ];
	uint8_t whole_1 [ SHA1_SIZE ];
	uint8_t whole_256 [ SHA256_SIZE ];
	uint8_t whole_512 [ SHA512_SIZE ];
	uint32_t seed = 4242;
	bool same = true;

	for ( int32_t i = 0; i < 700; i++ ) {

		seed = seed * 1664525u + 1013904223u;
		bytes [ i ] = static_cast < uint8_t > ( seed >> 24 );

	}

	for ( int32_t size = 0; size <= 300; size++ ) {

		for ( int32_t piece = 1; piece <= 129; piece += size % 7 + 1 ) {

			uint8_t cut_1 [ SHA1_SIZE ];
			uint8_t cut_256 [ SHA256_SIZE ];
			uint8_t cut_512 [ SHA512_SIZE ];
			stock::sha1 one;
			stock::sha256 two;
			stock::sha512 three;

			stock::sha1_of ( bytes, size, whole_1 );
			stock::sha256_of ( bytes, size, whole_256 );
			stock::sha512_of ( bytes, size, whole_512 );

			for ( int32_t at = 0; at < size; at += piece ) {

				one.add ( bytes + at, stock::min ( piece, size - at ) );
				two.add ( bytes + at, stock::min ( piece, size - at ) );
				three.add ( bytes + at, stock::min ( piece, size - at ) );

			}

			one.finish ( cut_1 );
			two.finish ( cut_256 );
			three.finish ( cut_512 );
			same = same && stock::bytes_equal ( cut_1, whole_1, SHA1_SIZE ) && stock::bytes_equal ( cut_256, whole_256, SHA256_SIZE ) && stock::bytes_equal ( cut_512, whole_512, SHA512_SIZE );

		}

	}

	report.expect ( same, "every length up to 300 in every piece size gives the digest of the whole" );
	stock::sha256_of ( bytes, 55, whole_256 );
	report.expect ( !stock::bytes_equal ( whole_256, whole_512, SHA256_SIZE ), "different hashes differ" );

}

void tests::base64_matches_the_rfc_4648_vectors ( check& report ) {

	const char* plain [ 7 ] = { "", "f", "fo", "foo", "foob", "fooba", "foobar" };
	const char* coded [ 7 ] = { "", "Zg==", "Zm8=", "Zm9v", "Zm9vYg==", "Zm9vYmE=", "Zm9vYmFy" };

	for ( int32_t i = 0; i < 7; i++ ) {

		stock::list < uint8_t > back;

		report.same ( stock::base64_write ( plain [ i ], stock::length ( plain [ i ] ) ), coded [ i ], "writing a vector" );
		report.expect ( stock::base64_read ( coded [ i ], stock::length ( coded [ i ] ), back ), "reading a vector" );
		report.same ( stock::text ( reinterpret_cast < const char* > ( back.data ( ) ), back.count ( ) ), plain [ i ], "the bytes of a vector" );

	}

}

void tests::base64_url_and_bare_forms ( check& report ) {

	const uint8_t bytes [ 5 ] = { 0xFB, 0xFF, 0xBE, 0xFF, 0xFE };
	stock::list < uint8_t > back;

	report.same ( stock::base64_write ( bytes, 5 ), "+/++//4=", "the standard alphabet with padding" );
	report.same ( stock::base64_write ( bytes, 5, stock::base64_form::STANDARD_BARE ), "+/++//4", "the standard alphabet without padding" );
	report.same ( stock::base64_write ( bytes, 5, stock::base64_form::URL ), "-_--__4=", "the URL alphabet with padding" );
	report.same ( stock::base64_write ( bytes, 5, stock::base64_form::URL_BARE ), "-_--__4", "the URL alphabet without padding" );
	report.same ( stock::base64_write ( bytes, 4, stock::base64_form::URL_BARE ), "-_--_w", "two letters short of a group" );
	report.expect ( stock::base64_read ( "-_--__4", 7, back, stock::base64_form::URL_BARE ) && back.count ( ) == 5 && stock::bytes_equal ( back.data ( ), bytes, 5 ), "reading the bare URL form" );
	report.expect ( stock::base64_read ( "-_--__4=", 8, back, stock::base64_form::URL ) && back.count ( ) == 5, "reading the padded URL form" );
	report.expect ( stock::base64_read ( "+/++//4", 7, back, stock::base64_form::STANDARD_BARE ) && back.count ( ) == 5, "reading the bare standard form" );
	report.expect ( !stock::base64_read ( "-_--__4=", 8, back, stock::base64_form::STANDARD ), "URL letters are not standard letters" );
	report.expect ( !stock::base64_read ( "+/++//4=", 8, back, stock::base64_form::URL ), "standard letters are not URL letters" );
	report.expect ( !stock::base64_read ( "-_--__4=", 8, back, stock::base64_form::URL_BARE ), "padding is refused where the form has none" );
	report.expect ( !stock::base64_read ( "-_--__4", 7, back, stock::base64_form::URL ), "missing padding is refused where the form has it" );

}

void tests::base64_rejects_malformed_text ( check& report ) {

	const char* bad [ 12 ] = { "Z", "Zg=", "Zg", "Zm8", "Z===", "====", "Zg==Zg==", "Zm9v====", "Zm 9v", "Zm9v\n", "Zh==", "Zm9=" };
	stock::list < uint8_t > back;

	for ( int32_t i = 0; i < 12; i++ ) {

		back.push ( 1 );
		report.expect ( !stock::base64_read ( bad [ i ], stock::length ( bad [ i ] ), back ), bad [ i ] );
		report.same ( back.count ( ), 0, "nothing comes out of a refused text" );

	}

	report.expect ( !stock::base64_read ( "Zh", 2, back, stock::base64_form::STANDARD_BARE ), "stray bits after the last byte are refused" );
	report.expect ( !stock::base64_read ( "Zm9vY", 5, back, stock::base64_form::STANDARD_BARE ), "one letter cannot hold a byte" );
	report.expect ( stock::base64_read ( "", 0, back ) && back.count ( ) == 0, "empty text is zero bytes" );

}

void tests::base64_round_trips_every_short_length ( check& report ) {

	const stock::base64_form forms [ 4 ] = { stock::base64_form::STANDARD, stock::base64_form::STANDARD_BARE, stock::base64_form::URL, stock::base64_form::URL_BARE };
	uint8_t bytes [ 100 ];
	uint32_t seed = 31337;
	bool same = true;

	for ( int32_t i = 0; i < 100; i++ ) {

		seed = seed * 1664525u + 1013904223u;
		bytes [ i ] = static_cast < uint8_t > ( seed >> 24 );

	}

	for ( int32_t size = 0; size <= 100; size++ ) {

		for ( int32_t form = 0; form < 4; form++ ) {

			stock::text coded = stock::base64_write ( bytes, size, forms [ form ] );
			stock::list < uint8_t > back;
			int32_t wanted = stock::base64_padded ( forms [ form ] ) ? ( size + 2 ) / 3 * 4 : ( size * 4 + 2 ) / 3;

			same = same && coded.size ( ) == wanted && stock::base64_read ( coded.get ( ), coded.size ( ), back, forms [ form ] ) && back.count ( ) == size && stock::bytes_equal ( back.data ( ), bytes, size );

		}

	}

	report.expect ( same, "every length up to 100 in all four forms" );

}

void tests::hex_round_trips_and_rejects_bad_digits ( check& report ) {

	const uint8_t bytes [ 4 ] = { 0x00, 0x7F, 0xA5, 0xFF };
	stock::list < uint8_t > back;

	report.same ( stock::hex_write ( "foobar", 6, true ), "666F6F626172", "the RFC 4648 base 16 vector" );
	report.same ( stock::hex_write ( bytes, 4 ), "007fa5ff", "small letters by default" );
	report.same ( stock::hex_write ( bytes, 0 ), "", "no bytes, no digits" );
	report.expect ( stock::hex_read ( "007fA5Ff", 8, back ) && back.count ( ) == 4 && stock::bytes_equal ( back.data ( ), bytes, 4 ), "reading takes both cases" );
	report.expect ( stock::hex_read ( "", 0, back ) && back.count ( ) == 0, "empty text is zero bytes" );
	report.expect ( !stock::hex_read ( "abc", 3, back ), "an odd count of digits is refused" );
	report.expect ( !stock::hex_read ( "0g", 2, back ) && !stock::hex_read ( "0x10", 4, back ) && !stock::hex_read ( "1 23", 4, back ), "anything but a hex digit is refused" );
	report.same ( back.count ( ), 0, "nothing comes out of a refused text" );

}

void tests::codec_tests ( suite& into ) {

	into.add ( "endian_reads_and_writes_both_orders", endian_reads_and_writes_both_orders );
	into.add ( "crc32_matches_the_published_check_values", crc32_matches_the_published_check_values );
	into.add ( "crc32c_matches_the_rfc_3720_vectors", crc32c_matches_the_rfc_3720_vectors );
	into.add ( "crc_continues_across_pieces", crc_continues_across_pieces );
	into.add ( "adler32_matches_hand_worked_sums", adler32_matches_hand_worked_sums );
	into.add ( "adler32_survives_long_runs_of_high_bytes", adler32_survives_long_runs_of_high_bytes );
	into.add ( "sha_constants_come_out_as_published", sha_constants_come_out_as_published );
	into.add ( "sha1_matches_the_fips_vectors", sha1_matches_the_fips_vectors );
	into.add ( "sha256_matches_the_fips_vectors", sha256_matches_the_fips_vectors );
	into.add ( "sha512_matches_the_fips_vectors", sha512_matches_the_fips_vectors );
	into.add ( "sha_digest_does_not_depend_on_piece_sizes", sha_digest_does_not_depend_on_piece_sizes );
	into.add ( "base64_matches_the_rfc_4648_vectors", base64_matches_the_rfc_4648_vectors );
	into.add ( "base64_url_and_bare_forms", base64_url_and_bare_forms );
	into.add ( "base64_rejects_malformed_text", base64_rejects_malformed_text );
	into.add ( "base64_round_trips_every_short_length", base64_round_trips_every_short_length );
	into.add ( "hex_round_trips_and_rejects_bad_digits", hex_round_trips_and_rejects_bad_digits );

}