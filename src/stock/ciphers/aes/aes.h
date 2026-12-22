#pragma once

#include "stock/essentials/integers/integers.h"

#define AES_KEY_BYTES 16
#define AES_BLOCK_BYTES 16
#define AES_ROUNDS 10
#define AES_LANES 4
#define AES_BATCH_BYTES ( AES_BLOCK_BYTES * AES_LANES )

namespace stock {

	struct aes_planes {

		uint64_t bits [ 8 ] = { };

	};

	struct aes128 {

		aes_planes keys [ AES_ROUNDS + 1 ];

		void start ( const uint8_t* key );

		void blocks ( const uint8_t* from, uint8_t* to ) const;

	};

	uint64_t aes_turn ( uint64_t bits );

	void aes_split ( const uint8_t* from, aes_planes& out );

	void aes_join ( const aes_planes& from, uint8_t* to );

	void aes_reduce ( uint64_t* wide, aes_planes& out );

	void aes_multiply ( const aes_planes& a, const aes_planes& b, aes_planes& out );

	void aes_square ( aes_planes& of, int32_t times );

	void aes_substitute ( aes_planes& of );

	void aes_shift_rows ( aes_planes& of );

	void aes_mix_columns ( aes_planes& of );

	void aes_add ( aes_planes& of, const aes_planes& key );

}