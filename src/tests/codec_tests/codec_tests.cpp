#include "tests/codec_tests/codec_tests.h"
#include "stock/codecs/adler/adler.h"
#include "stock/codecs/base64/base64.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/codecs/crc/crc.h"
#include "stock/codecs/deflate/deflate.h"
#include "stock/codecs/huffman/huffman.h"
#include "stock/codecs/inflate/inflate.h"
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

void tests::codec_sample ( int32_t kind, int32_t size, uint32_t seed, stock::list < uint8_t >& out ) {

	const char* words [ 16 ] = { "the ", "engine ", "loads ", "a ", "scene ", "with ", "entities ", "and ", "their ", "components ", "while ", "shaders ", "compile ", "in ", "parallel ", "frames.\n" };

	out.clear ( );
	out.reserve ( size );

	while ( out.count ( ) < size ) {

		seed = seed * 1664525u + 1013904223u;

		uint32_t pick = seed >> 16;
		int32_t mode = kind == 3 ? ( ( out.count ( ) >> 12 ) & 1 ) * 2 : kind;

		if ( mode == 0 ) {

			for ( const char* letter = words [ pick & 15 ]; *letter != 0 && out.count ( ) < size; letter++ )
				out.push ( static_cast < uint8_t > ( *letter ) );

		} else if ( mode == 1 ) {

			int32_t run = 1 + static_cast < int32_t > ( pick % 300 );

			for ( int32_t i = 0; i < run && out.count ( ) < size; i++ )
				out.push ( static_cast < uint8_t > ( seed >> 24 ) );

		} else if ( mode == 2 ) {

			out.push ( static_cast < uint8_t > ( seed >> 24 ) );

		} else {

			out.push ( static_cast < uint8_t > ( 'a' + ( ( seed >> 24 ) & 3 ) ) );

		}

	}

}

bool tests::codec_bytes_are ( const stock::list < uint8_t >& got, const uint8_t* wanted, int32_t size ) {

	return got.count ( ) == size && stock::bytes_equal ( got.data ( ), wanted, size );

}

void tests::huffman_lengths_are_complete_and_limited ( check& report ) {

	const uint8_t sample_lengths [ 8 ] = { 3, 3, 3, 3, 3, 2, 4, 4 };
	const uint16_t sample_codes [ 8 ] = { 2, 3, 4, 5, 6, 0, 14, 15 };
	const int32_t skewed [ 4 ] = { 1, 1, 2, 4 };
	uint8_t lengths [ HUFFMAN_SYMBOLS_MOST ];
	uint16_t codes [ 8 ];
	int32_t counts [ HUFFMAN_SYMBOLS_MOST ];
	uint32_t seed = 2024;
	bool complete = true;
	bool limited = true;
	bool zeros_kept = true;

	stock::huffman_codes ( sample_lengths, 8, codes );
	report.expect ( stock::bytes_equal ( codes, sample_codes, sizeof ( codes ) ), "the canonical codes of the RFC 1951 example" );
	stock::huffman_lengths ( skewed, 4, 15, lengths );
	report.expect ( lengths [ 0 ] == 3 && lengths [ 1 ] == 3 && lengths [ 2 ] == 2 && lengths [ 3 ] == 1, "a skewed alphabet gets the textbook lengths" );
	counts [ 0 ] = 0;
	counts [ 1 ] = 9;
	counts [ 2 ] = 0;
	stock::huffman_lengths ( counts, 3, 15, lengths );
	report.expect ( lengths [ 0 ] == 0 && lengths [ 1 ] == 1 && lengths [ 2 ] == 0, "one used symbol gets one bit" );
	counts [ 1 ] = 0;
	stock::huffman_lengths ( counts, 3, 15, lengths );
	report.expect ( lengths [ 0 ] == 0 && lengths [ 1 ] == 0 && lengths [ 2 ] == 0, "no used symbols get no lengths" );

	for ( int32_t round = 0; round < 400; round++ ) {

		int32_t limit = round % 3 == 0 ? 7 : round % 3 == 1 ? 9 : 15;
		int32_t symbols = 2 + round % ( limit == 7 ? 127 : 287 );
		int32_t older = 1;
		int32_t newer = 1;

		for ( int32_t i = 0; i < symbols; i++ ) {

			seed = seed * 1664525u + 1013904223u;

			if ( round % 4 == 0 ) {

				counts [ i ] = i < 40 ? newer : static_cast < int32_t > ( seed >> 28 );

				int32_t next = older + newer;

				older = newer;
				newer = next;

			} else {

				counts [ i ] = ( seed >> 29 ) == 0 ? 0 : static_cast < int32_t > ( seed >> ( 8 + round % 20 ) );

			}

		}

		counts [ 0 ] = stock::max ( counts [ 0 ], 1 );
		counts [ symbols - 1 ] = stock::max ( counts [ symbols - 1 ], 1 );
		stock::huffman_lengths ( counts, symbols, limit, lengths );
		complete = complete && stock::huffman_shape_of ( lengths, symbols ) == stock::huffman_shape::COMPLETE;

		for ( int32_t i = 0; i < symbols; i++ ) {

			limited = limited && lengths [ i ] <= limit;
			zeros_kept = zeros_kept && ( counts [ i ] == 0 ) == ( lengths [ i ] == 0 );

		}

	}

	report.expect ( complete, "every code of two or more symbols fills the code space exactly" );
	report.expect ( limited, "no length passes the limit, even for Fibonacci weights" );
	report.expect ( zeros_kept, "exactly the unused symbols get no code" );

}

void tests::inflate_reads_hand_checked_streams ( check& report ) {

	const uint8_t empty_raw [ 2 ] = { 0x03, 0x00 };
	const uint8_t stored_hello [ 10 ] = { 0x01, 0x05, 0x00, 0xFA, 0xFF, 'h', 'e', 'l', 'l', 'o' };
	const uint8_t stored_split [ 15 ] = { 0x00, 0x02, 0x00, 0xFD, 0xFF, 'h', 'e', 0x01, 0x03, 0x00, 0xFC, 0xFF, 'l', 'l', 'o' };
	const uint8_t fixed_a [ 3 ] = { 0x4B, 0x04, 0x00 };
	const uint8_t fixed_run [ 4 ] = { 0x4B, 0x84, 0x03, 0x00 };
	const uint8_t fixed_then_stored [ 8 ] = { 0x4A, 0x04, 0x04, 0x01, 0x00, 0xFE, 0xFF, 'b' };
	const uint8_t zlib_hello [ 13 ] = { 0x78, 0x9C, 0xCB, 0x48, 0xCD, 0xC9, 0xC9, 0x07, 0x00, 0x06, 0x2C, 0x02, 0x15 };
	const uint8_t zlib_empty [ 8 ] = { 0x78, 0x9C, 0x03, 0x00, 0x00, 0x00, 0x00, 0x01 };
	const uint8_t gzip_empty [ 20 ] = { 0x1F, 0x8B, 0x08, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0xFF, 0x03, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00 };
	stock::list < uint8_t > out;

	out.push ( 7 );
	report.expect ( stock::inflate ( empty_raw, 2, out ) == stock::inflate_error::NONE && out.count ( ) == 0, "an empty fixed block is no bytes" );
	report.expect ( stock::inflate ( stored_hello, 10, out ) == stock::inflate_error::NONE && codec_bytes_are ( out, stored_hello + 5, 5 ), "a stored block" );
	report.expect ( stock::inflate ( stored_split, 15, out ) == stock::inflate_error::NONE && codec_bytes_are ( out, reinterpret_cast < const uint8_t* > ( "hello" ), 5 ), "two stored blocks" );
	report.expect ( stock::inflate ( fixed_a, 3, out ) == stock::inflate_error::NONE && codec_bytes_are ( out, reinterpret_cast < const uint8_t* > ( "a" ), 1 ), "one literal in a fixed block" );
	report.expect ( stock::inflate ( fixed_run, 4, out ) == stock::inflate_error::NONE && codec_bytes_are ( out, reinterpret_cast < const uint8_t* > ( "aaaaaaaaaa" ), 10 ), "a literal then a copy at distance one" );
	report.expect ( stock::inflate ( fixed_then_stored, 8, out ) == stock::inflate_error::NONE && codec_bytes_are ( out, reinterpret_cast < const uint8_t* > ( "ab" ), 2 ), "a stored block starts on the next whole byte" );
	report.expect ( stock::inflate_zlib ( zlib_hello, 13, out ) == stock::inflate_error::NONE && codec_bytes_are ( out, reinterpret_cast < const uint8_t* > ( "hello" ), 5 ), "a zlib stream with its Adler-32" );
	report.expect ( stock::inflate_zlib ( zlib_empty, 8, out ) == stock::inflate_error::NONE && out.count ( ) == 0, "an empty zlib stream" );
	report.expect ( stock::inflate_gzip ( gzip_empty, 20, out ) == stock::inflate_error::NONE && out.count ( ) == 0, "an empty gzip member" );

}

void tests::inflate_reads_gzip_header_fields_and_members ( check& report ) {

	const uint8_t front [ 18 ] = { 0x1F, 0x8B, 0x08, 0x1E, 0x01, 0x02, 0x03, 0x04, 0x00, 0x03, 0x04, 0x00, 'x', 'y', 'z', 'w', 'n', 0x00 };
	const uint8_t plain [ 10 ] = { 0x1F, 0x8B, 0x08, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0xFF };
	const uint8_t body_hello [ 10 ] = { 0x01, 0x05, 0x00, 0xFA, 0xFF, 'h', 'e', 'l', 'l', 'o' };
	const uint8_t body_world [ 10 ] = { 0x01, 0x05, 0x00, 0xFA, 0xFF, 'w', 'o', 'r', 'l', 'd' };
	stock::list < uint8_t > file;
	stock::list < uint8_t > out;
	uint8_t number [ 4 ];

	file.add ( front, 18 );
	file.add ( reinterpret_cast < const uint8_t* > ( "c" ), 2 );
	stock::write_le16 ( number, static_cast < uint16_t > ( stock::crc32 ( file.data ( ), file.count ( ) ) ) );
	file.add ( number, 2 );
	file.add ( body_hello, 10 );
	stock::write_le32 ( number, stock::crc32 ( "hello", 5 ) );
	file.add ( number, 4 );
	stock::write_le32 ( number, 5 );
	file.add ( number, 4 );

	int32_t first = file.count ( );

	file.add ( plain, 10 );
	file.add ( body_world, 10 );
	stock::write_le32 ( number, stock::crc32 ( "world", 5 ) );
	file.add ( number, 4 );
	stock::write_le32 ( number, 5 );
	file.add ( number, 4 );

	report.expect ( stock::inflate_gzip ( file.data ( ), first, out ) == stock::inflate_error::NONE && codec_bytes_are ( out, reinterpret_cast < const uint8_t* > ( "hello" ), 5 ), "extra field, name, comment and header CRC are read past" );
	report.expect ( stock::inflate_gzip ( file.data ( ), file.count ( ), out ) == stock::inflate_error::NONE && codec_bytes_are ( out, reinterpret_cast < const uint8_t* > ( "helloworld" ), 10 ), "two members make one output" );
	file [ 20 ] ^= 1;
	report.same ( static_cast < int64_t > ( stock::inflate_gzip ( file.data ( ), file.count ( ), out ) ), static_cast < int64_t > ( stock::inflate_error::CHECKSUM ), "a wrong header CRC is refused" );
	file [ 20 ] ^= 1;
	file [ first - 4 ] = 6;
	report.same ( static_cast < int64_t > ( stock::inflate_gzip ( file.data ( ), file.count ( ), out ) ), static_cast < int64_t > ( stock::inflate_error::LENGTH ), "a wrong length is refused" );
	report.same ( out.count ( ), 0, "a refused stream leaves no output" );
	file [ first - 4 ] = 5;
	file [ first - 6 ] ^= 0x40;
	report.same ( static_cast < int64_t > ( stock::inflate_gzip ( file.data ( ), file.count ( ), out ) ), static_cast < int64_t > ( stock::inflate_error::CHECKSUM ), "a wrong data CRC is refused" );
	file [ first - 6 ] ^= 0x40;
	file [ 3 ] = 0x20;
	report.same ( static_cast < int64_t > ( stock::inflate_gzip ( file.data ( ), file.count ( ), out ) ), static_cast < int64_t > ( stock::inflate_error::HEADER ), "reserved flags are refused" );
	file [ 3 ] = 0x1E;
	file [ first + 1 ] = 0x8C;
	report.same ( static_cast < int64_t > ( stock::inflate_gzip ( file.data ( ), file.count ( ), out ) ), static_cast < int64_t > ( stock::inflate_error::HEADER ), "a second member with a bad magic number is refused" );
	report.same ( static_cast < int64_t > ( stock::inflate_gzip ( file.data ( ), 0, out ) ), static_cast < int64_t > ( stock::inflate_error::TRUNCATED ), "an empty file is not a gzip file" );

}

void tests::inflate_rejects_malformed_streams ( check& report ) {

	const uint8_t block_kind [ 1 ] = { 0x07 };
	const uint8_t stored_bad_length [ 10 ] = { 0x01, 0x05, 0x00, 0xFA, 0xFE, 'h', 'e', 'l', 'l', 'o' };
	const uint8_t stored_short [ 6 ] = { 0x01, 0x05, 0x00, 0xFA, 0xFF, 'h' };
	const uint8_t too_far [ 3 ] = { 0x03, 0x02, 0x00 };
	const uint8_t bad_symbol [ 2 ] = { 0x1B, 0x03 };
	const uint8_t trailing [ 3 ] = { 0x03, 0x00, 0x00 };
	const uint8_t oversubscribed [ 4 ] = { 0x05, 0x00, 0x92, 0x04 };
	const uint8_t not_final [ 2 ] = { 0x02, 0x00 };
	const uint8_t zlib_bad_check [ 8 ] = { 0x78, 0x9D, 0x03, 0x00, 0x00, 0x00, 0x00, 0x01 };
	const uint8_t zlib_dictionary [ 8 ] = { 0x78, 0xBB, 0x03, 0x00, 0x00, 0x00, 0x00, 0x01 };
	const uint8_t zlib_method [ 8 ] = { 0x79, 0x9C, 0x03, 0x00, 0x00, 0x00, 0x00, 0x01 };
	const uint8_t zlib_bad_sum [ 8 ] = { 0x78, 0x9C, 0x03, 0x00, 0x00, 0x00, 0x00, 0x02 };
	const uint8_t zlib_short [ 7 ] = { 0x78, 0x9C, 0x03, 0x00, 0x00, 0x00, 0x00 };
	stock::list < uint8_t > out;
	stock::list < uint8_t > zeros;
	stock::list < uint8_t > packed;

	auto error_of = [ ] ( stock::inflate_error error ) {

		return static_cast < int64_t > ( error );

	};

	report.same ( error_of ( stock::inflate ( block_kind, 0, out ) ), error_of ( stock::inflate_error::TRUNCATED ), "no bytes at all" );
	report.same ( error_of ( stock::inflate ( block_kind, 1, out ) ), error_of ( stock::inflate_error::BLOCK_KIND ), "block kind 3" );
	report.same ( error_of ( stock::inflate ( stored_bad_length, 10, out ) ), error_of ( stock::inflate_error::STORED_LENGTH ), "a stored length that does not match its complement" );
	report.same ( error_of ( stock::inflate ( stored_short, 6, out ) ), error_of ( stock::inflate_error::TRUNCATED ), "a stored block cut short" );
	report.same ( error_of ( stock::inflate ( too_far, 3, out ) ), error_of ( stock::inflate_error::DISTANCE ), "a copy from before the start" );
	report.same ( error_of ( stock::inflate ( bad_symbol, 2, out ) ), error_of ( stock::inflate_error::SYMBOL ), "length symbol 286 in a fixed block" );
	report.same ( error_of ( stock::inflate ( trailing, 3, out ) ), error_of ( stock::inflate_error::TRAILING ), "bytes after the last block" );
	report.same ( error_of ( stock::inflate ( oversubscribed, 4, out ) ), error_of ( stock::inflate_error::CODE_LENGTHS ), "an over-subscribed code length code" );
	report.same ( error_of ( stock::inflate ( not_final, 2, out ) ), error_of ( stock::inflate_error::TRUNCATED ), "a stream that ends without a last block" );
	report.same ( error_of ( stock::inflate_zlib ( zlib_bad_check, 8, out ) ), error_of ( stock::inflate_error::HEADER ), "a zlib header that fails its check" );
	report.same ( error_of ( stock::inflate_zlib ( zlib_dictionary, 8, out ) ), error_of ( stock::inflate_error::DICTIONARY ), "a preset dictionary" );
	report.same ( error_of ( stock::inflate_zlib ( zlib_method, 8, out ) ), error_of ( stock::inflate_error::HEADER ), "a method other than deflate" );
	report.same ( error_of ( stock::inflate_zlib ( zlib_bad_sum, 8, out ) ), error_of ( stock::inflate_error::CHECKSUM ), "a wrong Adler-32" );
	report.same ( error_of ( stock::inflate_zlib ( zlib_short, 7, out ) ), error_of ( stock::inflate_error::TRUNCATED ), "a missing Adler-32" );
	zeros.fill ( 100000, 0 );
	stock::deflate ( zeros.data ( ), zeros.count ( ), packed );
	report.same ( error_of ( stock::inflate ( packed.data ( ), packed.count ( ), out, 1000 ) ), error_of ( stock::inflate_error::TOO_LARGE ), "output past the limit is refused" );
	report.same ( error_of ( stock::inflate ( packed.data ( ), packed.count ( ), out, 100000 ) ), error_of ( stock::inflate_error::NONE ), "output right at the limit is fine" );
	report.same ( error_of ( stock::inflate ( packed.data ( ), packed.count ( ), out, 99999 ) ), error_of ( stock::inflate_error::TOO_LARGE ), "one byte past the limit is not" );
	report.same ( out.count ( ), 0, "a refused stream leaves no output" );
	report.same ( stock::text ( stock::inflate_error_name ( stock::inflate_error::DISTANCE ) ), "distance", "errors have names" );

}

void tests::deflate_writes_the_known_small_streams ( check& report ) {

	const uint8_t empty_raw [ 2 ] = { 0x03, 0x00 };
	const uint8_t empty_stored [ 5 ] = { 0x01, 0x00, 0x00, 0xFF, 0xFF };
	const uint8_t fixed_a [ 3 ] = { 0x4B, 0x04, 0x00 };
	const uint8_t zlib_empty [ 8 ] = { 0x78, 0xDA, 0x03, 0x00, 0x00, 0x00, 0x00, 0x01 };
	const uint8_t zlib_hello [ 13 ] = { 0x78, 0x5E, 0xCB, 0x48, 0xCD, 0xC9, 0xC9, 0x07, 0x00, 0x06, 0x2C, 0x02, 0x15 };
	const uint8_t gzip_empty [ 20 ] = { 0x1F, 0x8B, 0x08, 0x00, 0x00, 0x00, 0x00, 0x00, 0x02, 0xFF, 0x03, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00 };
	stock::list < uint8_t > out;

	report.expect ( stock::deflate ( "", 0, out ) && codec_bytes_are ( out, empty_raw, 2 ), "nothing is an empty fixed block" );
	report.expect ( stock::deflate ( "", 0, out, stock::deflate_level::STORE ) && codec_bytes_are ( out, empty_stored, 5 ), "nothing stored is an empty stored block" );
	report.expect ( stock::deflate ( "a", 1, out ) && codec_bytes_are ( out, fixed_a, 3 ), "one letter is one fixed literal" );
	report.expect ( stock::deflate_zlib ( "", 0, out ) && codec_bytes_are ( out, zlib_empty, 8 ), "an empty zlib stream at the thorough level" );
	report.expect ( stock::deflate_zlib ( "hello", 5, out, stock::deflate_level::FAST ) && codec_bytes_are ( out, zlib_hello, 13 ), "hello at the fast level is the well known stream" );
	report.expect ( stock::deflate_gzip ( "", 0, out ) && codec_bytes_are ( out, gzip_empty, 20 ), "an empty gzip member" );
	report.expect ( !stock::deflate ( "", -1, out ) && out.count ( ) == 0, "a negative size is refused" );

}

void tests::deflate_round_trips_varied_data ( check& report ) {

	const int32_t sizes [ 18 ] = { 0, 1, 2, 3, 4, 257, 258, 259, 24575, 24576, 24577, 32767, 32768, 32769, 65535, 65536, 65537, 140000 };
	const stock::deflate_level levels [ 3 ] = { stock::deflate_level::STORE, stock::deflate_level::FAST, stock::deflate_level::THOROUGH };
	stock::list < uint8_t > data;
	stock::list < uint8_t > packed;
	stock::list < uint8_t > back;
	bool raw = true;
	bool zlib = true;
	bool gzip = true;
	bool smaller = true;

	for ( int32_t kind = 0; kind < 5; kind++ ) {

		for ( int32_t size_at = 0; size_at < 18; size_at++ ) {

			codec_sample ( kind, sizes [ size_at ], static_cast < uint32_t > ( kind * 100 + size_at ), data );

			for ( int32_t level = 0; level < 3; level++ ) {

				raw = raw && stock::deflate ( data.data ( ), data.count ( ), packed, levels [ level ] ) && stock::inflate ( packed.data ( ), packed.count ( ), back ) == stock::inflate_error::NONE && codec_bytes_are ( back, data.data ( ), data.count ( ) );

				if ( level > 0 && ( kind == 0 || kind == 1 || kind == 4 ) && data.count ( ) > 1000 )
					smaller = smaller && packed.count ( ) < data.count ( ) / 2;

				if ( kind == 2 )
					smaller = smaller && packed.count ( ) <= data.count ( ) + data.count ( ) / 4000 + 6;

				if ( ( size_at + level ) % 3 != 0 )
					continue;

				zlib = zlib && stock::deflate_zlib ( data.data ( ), data.count ( ), packed, levels [ level ] ) && stock::inflate_zlib ( packed.data ( ), packed.count ( ), back ) == stock::inflate_error::NONE && codec_bytes_are ( back, data.data ( ), data.count ( ) );
				gzip = gzip && stock::deflate_gzip ( data.data ( ), data.count ( ), packed, levels [ level ] ) && stock::inflate_gzip ( packed.data ( ), packed.count ( ), back ) == stock::inflate_error::NONE && codec_bytes_are ( back, data.data ( ), data.count ( ) );

			}

		}

	}

	report.expect ( raw, "raw streams of text, runs, random, mixed and four letter data at every level and edge size come back" );
	report.expect ( zlib, "zlib streams come back" );
	report.expect ( gzip, "gzip streams come back" );
	report.expect ( smaller, "text and runs shrink by more than half and random bytes grow by no more than the stored headers" );

}

void tests::deflate_thorough_beats_fast_on_text ( check& report ) {

	stock::list < uint8_t > data;
	stock::list < uint8_t > fast;
	stock::list < uint8_t > thorough;

	codec_sample ( 0, 200000, 77, data );
	stock::deflate ( data.data ( ), data.count ( ), fast, stock::deflate_level::FAST );
	stock::deflate ( data.data ( ), data.count ( ), thorough, stock::deflate_level::THOROUGH );
	report.expect ( thorough.count ( ) < fast.count ( ), "lazy matching and longer chains give a smaller stream" );
	report.expect ( fast.count ( ) < data.count ( ) / 3, "even the fast level takes text below a third" );

}

void tests::inflate_survives_flipped_and_cut_streams ( check& report ) {

	stock::list < uint8_t > data;
	stock::list < uint8_t > packed;
	stock::list < uint8_t > broken;
	stock::list < uint8_t > back;
	bool zlib_flips = true;
	bool zlib_cuts = true;
	bool gzip_flips = true;
	bool gzip_cuts = true;
	bool raw_cuts = true;

	for ( int32_t kind = 0; kind < 4; kind++ ) {

		for ( int32_t level = 1; level < 3; level++ ) {

			stock::deflate_level chosen = level == 1 ? stock::deflate_level::FAST : stock::deflate_level::THOROUGH;

			codec_sample ( kind, kind == 2 ? 1500 : 6000, static_cast < uint32_t > ( 31 * kind + level ), data );
			stock::deflate_zlib ( data.data ( ), data.count ( ), packed, chosen );

			for ( int32_t at = 0; at < packed.count ( ); at++ ) {

				broken = packed;
				broken [ at ] ^= 0xFF;
				zlib_flips = zlib_flips && stock::inflate_zlib ( broken.data ( ), broken.count ( ), back ) != stock::inflate_error::NONE && back.count ( ) == 0;
				zlib_cuts = zlib_cuts && stock::inflate_zlib ( packed.data ( ), at, back ) != stock::inflate_error::NONE;

			}

			stock::deflate ( data.data ( ), data.count ( ), packed, chosen );

			for ( int32_t at = 0; at < packed.count ( ); at++ )
				raw_cuts = raw_cuts && stock::inflate ( packed.data ( ), at, back ) != stock::inflate_error::NONE;

			stock::deflate_gzip ( data.data ( ), data.count ( ), packed, chosen );

			for ( int32_t at = 0; at < packed.count ( ); at++ ) {

				broken = packed;
				broken [ at ] ^= 0xFF;

				bool refused = stock::inflate_gzip ( broken.data ( ), broken.count ( ), back ) != stock::inflate_error::NONE;

				gzip_flips = gzip_flips && ( refused || ( at >= 4 && at < 10 && codec_bytes_are ( back, data.data ( ), data.count ( ) ) ) );
				gzip_cuts = gzip_cuts && stock::inflate_gzip ( packed.data ( ), at, back ) != stock::inflate_error::NONE;

			}

		}

	}

	report.expect ( zlib_flips, "every flipped byte of a zlib stream is refused" );
	report.expect ( zlib_cuts, "every cut zlib stream is refused" );
	report.expect ( raw_cuts, "every cut raw stream is refused" );
	report.expect ( gzip_flips, "every flipped gzip byte outside the time, extra flags and system is refused" );
	report.expect ( gzip_cuts, "every cut gzip stream is refused" );

}

void tests::inflate_survives_random_bytes ( check& report ) {

	uint8_t bytes [ 400 ];
	stock::list < uint8_t > out;
	uint32_t seed = 99991;
	int32_t finished = 0;
	int32_t refused = 0;

	for ( int32_t round = 0; round < 6000; round++ ) {

		seed = seed * 1664525u + 1013904223u;

		int32_t size = static_cast < int32_t > ( seed >> 23 ) % 400;

		for ( int32_t i = 0; i < size; i++ ) {

			seed = seed * 1664525u + 1013904223u;
			bytes [ i ] = static_cast < uint8_t > ( seed >> 24 );

		}

		if ( size > 0 && round % 3 == 0 )
			bytes [ 0 ] = static_cast < uint8_t > ( ( bytes [ 0 ] & 0xF8 ) | 4 | ( round & 1 ) );

		if ( size > 0 && round % 3 == 1 )
			bytes [ 0 ] = static_cast < uint8_t > ( ( bytes [ 0 ] & 0xF8 ) | 2 | ( round & 1 ) );

		refused += stock::inflate ( bytes, size, out, 1 << 20 ) != stock::inflate_error::NONE ? 1 : 0;
		finished++;

	}

	report.same ( finished, 6000, "six thousand random streams all return" );
	report.expect ( refused > 5000, "nearly all of them are refused" );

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
	into.add ( "huffman_lengths_are_complete_and_limited", huffman_lengths_are_complete_and_limited );
	into.add ( "inflate_reads_hand_checked_streams", inflate_reads_hand_checked_streams );
	into.add ( "inflate_reads_gzip_header_fields_and_members", inflate_reads_gzip_header_fields_and_members );
	into.add ( "inflate_rejects_malformed_streams", inflate_rejects_malformed_streams );
	into.add ( "deflate_writes_the_known_small_streams", deflate_writes_the_known_small_streams );
	into.add ( "deflate_round_trips_varied_data", deflate_round_trips_varied_data );
	into.add ( "deflate_thorough_beats_fast_on_text", deflate_thorough_beats_fast_on_text );
	into.add ( "inflate_survives_flipped_and_cut_streams", inflate_survives_flipped_and_cut_streams );
	into.add ( "inflate_survives_random_bytes", inflate_survives_random_bytes );

}