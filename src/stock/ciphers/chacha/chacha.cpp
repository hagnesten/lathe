#include "stock/ciphers/chacha/chacha.h"
#include "stock/essentials/bits/bits.h"
#include "stock/essentials/endian/endian.h"

void stock::chacha20_quarter ( uint32_t* words, int32_t a, int32_t b, int32_t c, int32_t d ) {

	words [ a ] += words [ b ];
	words [ d ] = rotate_left_32 ( words [ d ] ^ words [ a ], 16 );
	words [ c ] += words [ d ];
	words [ b ] = rotate_left_32 ( words [ b ] ^ words [ c ], 12 );
	words [ a ] += words [ b ];
	words [ d ] = rotate_left_32 ( words [ d ] ^ words [ a ], 8 );
	words [ c ] += words [ d ];
	words [ b ] = rotate_left_32 ( words [ b ] ^ words [ c ], 7 );

}

void stock::chacha20_quarters ( uint32_t ( &words ) [ 16 ] [ CHACHA_LANES ], int32_t a, int32_t b, int32_t c, int32_t d ) {

	for ( int32_t i = 0; i < CHACHA_LANES; i++ ) {

		words [ a ] [ i ] += words [ b ] [ i ];
		words [ d ] [ i ] = rotate_left_32 ( words [ d ] [ i ] ^ words [ a ] [ i ], 16 );

	}

	for ( int32_t i = 0; i < CHACHA_LANES; i++ ) {

		words [ c ] [ i ] += words [ d ] [ i ];
		words [ b ] [ i ] = rotate_left_32 ( words [ b ] [ i ] ^ words [ c ] [ i ], 12 );

	}

	for ( int32_t i = 0; i < CHACHA_LANES; i++ ) {

		words [ a ] [ i ] += words [ b ] [ i ];
		words [ d ] [ i ] = rotate_left_32 ( words [ d ] [ i ] ^ words [ a ] [ i ], 8 );

	}

	for ( int32_t i = 0; i < CHACHA_LANES; i++ ) {

		words [ c ] [ i ] += words [ d ] [ i ];
		words [ b ] [ i ] = rotate_left_32 ( words [ b ] [ i ] ^ words [ c ] [ i ], 7 );

	}

}

void stock::chacha20::start ( const uint8_t* key, const uint8_t* nonce, uint32_t counter ) {

	state [ 0 ] = 0x61707865u;
	state [ 1 ] = 0x3320646Eu;
	state [ 2 ] = 0x79622D32u;
	state [ 3 ] = 0x6B206574u;

	for ( int32_t i = 0; i < 8; i++ )
		state [ 4 + i ] = read_le32 ( key + i * 4 );

	state [ 12 ] = counter;

	for ( int32_t i = 0; i < 3; i++ )
		state [ 13 + i ] = read_le32 ( nonce + i * 4 );

}

void stock::chacha20::block ( uint8_t* out ) {

	uint32_t words [ 16 ] = { };

	for ( int32_t i = 0; i < 16; i++ )
		words [ i ] = state [ i ];

	for ( int32_t round = 0; round < 10; round++ ) {

		chacha20_quarter ( words, 0, 4, 8, 12 );
		chacha20_quarter ( words, 1, 5, 9, 13 );
		chacha20_quarter ( words, 2, 6, 10, 14 );
		chacha20_quarter ( words, 3, 7, 11, 15 );
		chacha20_quarter ( words, 0, 5, 10, 15 );
		chacha20_quarter ( words, 1, 6, 11, 12 );
		chacha20_quarter ( words, 2, 7, 8, 13 );
		chacha20_quarter ( words, 3, 4, 9, 14 );

	}

	for ( int32_t i = 0; i < 16; i++ )
		write_le32 ( out + i * 4, words [ i ] + state [ i ] );

	state [ 12 ]++;

}

void stock::chacha20::blocks ( uint8_t* out ) {

	uint32_t words [ 16 ] [ CHACHA_LANES ] = { };

	for ( int32_t i = 0; i < 16; i++ )
		for ( int32_t lane = 0; lane < CHACHA_LANES; lane++ )
			words [ i ] [ lane ] = state [ i ] + ( i == 12 ? static_cast < uint32_t > ( lane ) : 0u );

	for ( int32_t round = 0; round < 10; round++ ) {

		chacha20_quarters ( words, 0, 4, 8, 12 );
		chacha20_quarters ( words, 1, 5, 9, 13 );
		chacha20_quarters ( words, 2, 6, 10, 14 );
		chacha20_quarters ( words, 3, 7, 11, 15 );
		chacha20_quarters ( words, 0, 5, 10, 15 );
		chacha20_quarters ( words, 1, 6, 11, 12 );
		chacha20_quarters ( words, 2, 7, 8, 13 );
		chacha20_quarters ( words, 3, 4, 9, 14 );

	}

	for ( int32_t i = 0; i < 16; i++ )
		for ( int32_t lane = 0; lane < CHACHA_LANES; lane++ )
			write_le32 ( out + lane * CHACHA_BLOCK_BYTES + i * 4, words [ i ] [ lane ] + state [ i ] + ( i == 12 ? static_cast < uint32_t > ( lane ) : 0u ) );

	state [ 12 ] += CHACHA_LANES;

}

void stock::chacha20::apply ( const uint8_t* from, uint8_t* to, int64_t size ) {

	uint8_t stream [ CHACHA_BLOCK_BYTES * CHACHA_LANES ];
	int64_t at = 0;

	while ( size - at >= CHACHA_BLOCK_BYTES * CHACHA_LANES ) {

		blocks ( stream );

		for ( int32_t i = 0; i < CHACHA_BLOCK_BYTES * CHACHA_LANES; i += 8 )
			write_le64 ( to + at + i, read_le64 ( from + at + i ) ^ read_le64 ( stream + i ) );

		at += CHACHA_BLOCK_BYTES * CHACHA_LANES;

	}

	while ( at < size ) {

		block ( stream );

		for ( int32_t i = 0; i < CHACHA_BLOCK_BYTES && at < size; i++, at++ )
			to [ at ] = static_cast < uint8_t > ( from [ at ] ^ stream [ i ] );

	}

}