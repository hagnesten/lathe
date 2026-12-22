#include "stock/ciphers/aes/aes.h"
#include "stock/essentials/endian/endian.h"
#include "stock/memory/bytes/bytes.h"

uint64_t stock::aes_turn ( uint64_t bits ) {

	uint64_t moved = ( bits ^ ( bits >> 7 ) ) & 0x00AA00AA00AA00AAull;

	bits ^= moved ^ ( moved << 7 );
	moved = ( bits ^ ( bits >> 14 ) ) & 0x0000CCCC0000CCCCull;
	bits ^= moved ^ ( moved << 14 );
	moved = ( bits ^ ( bits >> 28 ) ) & 0x00000000F0F0F0F0ull;

	return bits ^ moved ^ ( moved << 28 );

}

void stock::aes_split ( const uint8_t* from, aes_planes& out ) {

	out = aes_planes ( );

	for ( int32_t group = 0; group < 8; group++ ) {

		uint64_t turned = aes_turn ( read_le64 ( from + group * 8 ) );

		for ( int32_t bit = 0; bit < 8; bit++ )
			out.bits [ bit ] |= ( ( turned >> ( bit * 8 ) ) & 0xFF ) << ( group * 8 );

	}

}

void stock::aes_join ( const aes_planes& from, uint8_t* to ) {

	for ( int32_t group = 0; group < 8; group++ ) {

		uint64_t turned = 0;

		for ( int32_t bit = 0; bit < 8; bit++ )
			turned |= ( ( from.bits [ bit ] >> ( group * 8 ) ) & 0xFF ) << ( bit * 8 );

		write_le64 ( to + group * 8, aes_turn ( turned ) );

	}

}

void stock::aes_reduce ( uint64_t* wide, aes_planes& out ) {

	for ( int32_t i = 14; i >= 8; i-- ) {

		wide [ i - 4 ] ^= wide [ i ];
		wide [ i - 5 ] ^= wide [ i ];
		wide [ i - 7 ] ^= wide [ i ];
		wide [ i - 8 ] ^= wide [ i ];

	}

	for ( int32_t i = 0; i < 8; i++ )
		out.bits [ i ] = wide [ i ];

}

void stock::aes_multiply ( const aes_planes& a, const aes_planes& b, aes_planes& out ) {

	uint64_t wide [ 15 ] = { };

	for ( int32_t i = 0; i < 8; i++ )
		for ( int32_t j = 0; j < 8; j++ )
			wide [ i + j ] ^= a.bits [ i ] & b.bits [ j ];

	aes_reduce ( wide, out );

}

void stock::aes_square ( aes_planes& of, int32_t times ) {

	for ( int32_t t = 0; t < times; t++ ) {

		uint64_t wide [ 15 ] = { };

		for ( int32_t i = 0; i < 8; i++ )
			wide [ i * 2 ] = of.bits [ i ];

		aes_reduce ( wide, of );

	}

}

void stock::aes_substitute ( aes_planes& of ) {

	aes_planes second = of;
	aes_planes third;
	aes_planes twelfth;
	aes_planes high;
	aes_planes inverse;

	aes_square ( second, 1 );
	aes_multiply ( second, of, third );
	twelfth = third;
	aes_square ( twelfth, 2 );
	aes_multiply ( twelfth, third, high );
	aes_square ( high, 4 );
	aes_multiply ( high, twelfth, inverse );
	aes_multiply ( inverse, second, inverse );

	for ( int32_t i = 0; i < 8; i++ ) {

		uint64_t flipped = ( 0x63 >> i ) & 1 ? ~0ull : 0ull;

		of.bits [ i ] = inverse.bits [ i ] ^ inverse.bits [ ( i + 4 ) % 8 ] ^ inverse.bits [ ( i + 5 ) % 8 ] ^ inverse.bits [ ( i + 6 ) % 8 ] ^ inverse.bits [ ( i + 7 ) % 8 ] ^ flipped;

	}

}

void stock::aes_shift_rows ( aes_planes& of ) {

	for ( uint64_t& plane : of.bits )
		plane = ( plane & 0x1111111111111111ull )
			| ( ( plane & 0x2220222022202220ull ) >> 4 ) | ( ( plane & 0x0002000200020002ull ) << 12 )
			| ( ( plane & 0x4400440044004400ull ) >> 8 ) | ( ( plane & 0x0044004400440044ull ) << 8 )
			| ( ( plane & 0x8000800080008000ull ) >> 12 ) | ( ( plane & 0x0888088808880888ull ) << 4 );

}

void stock::aes_mix_columns ( aes_planes& of ) {

	uint64_t next [ 8 ];
	uint64_t both [ 8 ];

	for ( int32_t i = 0; i < 8; i++ ) {

		next [ i ] = ( ( of.bits [ i ] >> 1 ) & 0x7777777777777777ull ) | ( ( of.bits [ i ] & 0x1111111111111111ull ) << 3 );
		both [ i ] = of.bits [ i ] ^ next [ i ];

	}

	for ( int32_t i = 0; i < 8; i++ ) {

		uint64_t doubled = i > 0 ? both [ i - 1 ] : 0;
		uint64_t far = ( ( both [ i ] >> 2 ) & 0x3333333333333333ull ) | ( ( both [ i ] & 0x3333333333333333ull ) << 2 );

		if ( i == 0 || i == 1 || i == 3 || i == 4 )
			doubled ^= both [ 7 ];

		of.bits [ i ] = doubled ^ next [ i ] ^ far;

	}

}

void stock::aes_add ( aes_planes& of, const aes_planes& key ) {

	for ( int32_t i = 0; i < 8; i++ )
		of.bits [ i ] ^= key.bits [ i ];

}

void stock::aes128::start ( const uint8_t* key ) {

	uint8_t round [ AES_BATCH_BYTES ];
	uint32_t constant = 1;

	for ( int32_t lane = 0; lane < AES_LANES; lane++ )
		bytes_copy ( round + lane * AES_BLOCK_BYTES, key, AES_KEY_BYTES );

	aes_split ( round, keys [ 0 ] );

	for ( int32_t r = 1; r <= AES_ROUNDS; r++ ) {

		uint8_t mixed [ AES_BATCH_BYTES ];
		aes_planes last = keys [ r - 1 ];

		aes_substitute ( last );
		aes_join ( last, mixed );

		for ( int32_t i = 0; i < 4; i++ )
			round [ i ] ^= mixed [ 12 + ( i + 1 ) % 4 ];

		round [ 0 ] ^= static_cast < uint8_t > ( constant );
		constant = ( ( constant << 1 ) ^ ( constant & 0x80 ? 0x1B : 0 ) ) & 0xFF;

		for ( int32_t i = 4; i < AES_BLOCK_BYTES; i++ )
			round [ i ] ^= round [ i - 4 ];

		for ( int32_t lane = 1; lane < AES_LANES; lane++ )
			bytes_copy ( round + lane * AES_BLOCK_BYTES, round, AES_BLOCK_BYTES );

		aes_split ( round, keys [ r ] );

	}

}

void stock::aes128::blocks ( const uint8_t* from, uint8_t* to ) const {

	aes_planes held;

	aes_split ( from, held );
	aes_add ( held, keys [ 0 ] );

	for ( int32_t r = 1; r <= AES_ROUNDS; r++ ) {

		aes_substitute ( held );
		aes_shift_rows ( held );

		if ( r < AES_ROUNDS )
			aes_mix_columns ( held );

		aes_add ( held, keys [ r ] );

	}

	aes_join ( held, to );

}