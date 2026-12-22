#include "sound/formats/packed/packed.h"
#include "stock/essentials/basics/basics.h"
#include "stock/essentials/endian/endian.h"
#include "stock/math/scalar/scalar.h"

float sound::packed_a_law ( uint8_t from ) {

	int32_t bits = from ^ 0x55;
	int32_t power = bits >> 4 & 7;
	int32_t value = ( bits & 15 ) << 4 | 8;

	if ( power > 0 )
		value = ( value | 0x100 ) << ( power - 1 );

	return static_cast < float > ( bits & 0x80 ? value : -value ) / 32768.0f;

}

float sound::packed_mu_law ( uint8_t from ) {

	int32_t bits = ~from & 0xff;
	int32_t value = ( ( ( bits & 15 ) << 3 | 0x84 ) << ( bits >> 4 & 7 ) ) - 0x84;

	return static_cast < float > ( bits & 0x80 ? -value : value ) / 32768.0f;

}

float sound::packed_ima_next ( packed_ima& state, uint32_t nibble ) {

	constexpr int16_t steps [ PACKED_IMA_STEPS ] = { 7, 8, 9, 10, 11, 12, 13, 14, 16, 17, 19, 21, 23, 25, 28, 31, 34, 37, 41, 45, 50, 55, 60, 66, 73, 80, 88, 97, 107, 118, 130, 143, 157, 173, 190, 209, 230, 253, 279, 307, 337, 371, 408, 449, 494, 544, 598, 658, 724, 796, 876, 963, 1060, 1166, 1282, 1411, 1552, 1707, 1878, 2066, 2272, 2499, 2749, 3024, 3327, 3660, 4026, 4428, 4871, 5358, 5894, 6484, 7132, 7845, 8630, 9493, 10442, 11487, 12635, 13899, 15289, 16818, 18500, 20350, 22385, 24623, 27086, 29794, 32767 };
	constexpr int8_t moves [ 8 ] = { -1, -1, -1, -1, 2, 4, 6, 8 };
	int32_t step = steps [ state.step ];
	int32_t change = step >> 3;

	if ( nibble & 4 )
		change += step;

	if ( nibble & 2 )
		change += step >> 1;

	if ( nibble & 1 )
		change += step >> 2;

	state.value = stock::clamp ( state.value + ( nibble & 8 ? -change : change ), -32768, 32767 );
	state.step = stock::clamp ( state.step + moves [ nibble & 7 ], 0, PACKED_IMA_STEPS - 1 );

	return static_cast < float > ( state.value ) / 32768.0f;

}

float sound::packed_microsoft_next ( packed_microsoft& state, uint32_t nibble ) {

	constexpr int32_t spreads [ 16 ] = { 230, 230, 230, 230, 307, 409, 512, 614, 768, 614, 512, 409, 307, 230, 230, 230 };
	int32_t change = nibble < 8 ? static_cast < int32_t > ( nibble ) : static_cast < int32_t > ( nibble ) - 16;
	int64_t guess = ( static_cast < int64_t > ( state.first ) * state.weights [ 0 ] + static_cast < int64_t > ( state.second ) * state.weights [ 1 ] ) / 256;

	state.second = state.first;
	state.first = static_cast < int32_t > ( stock::clamp ( guess + static_cast < int64_t > ( change ) * state.spread, static_cast < int64_t > ( -32768 ), static_cast < int64_t > ( 32767 ) ) );
	state.spread = static_cast < int32_t > ( stock::clamp ( static_cast < int64_t > ( spreads [ nibble ] ) * state.spread / 256, static_cast < int64_t > ( PACKED_SPREAD_LEAST ), static_cast < int64_t > ( PACKED_SPREAD_MOST ) ) );

	return static_cast < float > ( state.first ) / 32768.0f;

}

int64_t sound::packed_ima_frames ( int32_t channels, int32_t block ) {

	int32_t groups = ( block / channels - 4 ) / 4;

	return block / channels >= 4 ? groups * 8 + 1 : 0;

}

int64_t sound::packed_microsoft_frames ( int32_t channels, int32_t block ) {

	return block >= channels * 7 ? ( block - channels * 7 ) * 2 / channels + 2 : 0;

}

void sound::packed_ima_block ( const uint8_t* block, int64_t at, int64_t count, clip& out ) {

	for ( int32_t c = 0; c < out.channels; c++ ) {

		const uint8_t* head = block + c * 4;
		const uint8_t* body = block + out.channels * 4 + c * 4;
		float* plane = out.plane ( c ) + at;
		packed_ima state { static_cast < int16_t > ( stock::read_le16 ( head ) ), stock::min < int32_t > ( head [ 2 ], PACKED_IMA_STEPS - 1 ) };

		if ( count > 0 )
			plane [ 0 ] = static_cast < float > ( state.value ) / 32768.0f;

		for ( int64_t i = 0; i + 1 < count; i++ ) {

			uint32_t pair = body [ i / 8 * 4 * out.channels + i % 8 / 2 ];

			plane [ i + 1 ] = packed_ima_next ( state, i & 1 ? pair >> 4 : pair & 15 );

		}

	}

}

bool sound::packed_microsoft_block ( const uint8_t* block, const uint8_t* pairs, int32_t pair_count, int64_t at, int64_t count, clip& out ) {

	const uint8_t* body = block + out.channels * 7;

	for ( int32_t c = 0; c < out.channels; c++ ) {

		const uint8_t* head = block + out.channels + c * 2;
		float* plane = out.plane ( c ) + at;
		packed_microsoft state;

		if ( block [ c ] >= pair_count )
			return false;

		state.weights [ 0 ] = static_cast < int16_t > ( stock::read_le16 ( pairs + block [ c ] * 4 ) );
		state.weights [ 1 ] = static_cast < int16_t > ( stock::read_le16 ( pairs + block [ c ] * 4 + 2 ) );
		state.spread = static_cast < int16_t > ( stock::read_le16 ( head ) );
		state.first = static_cast < int16_t > ( stock::read_le16 ( head + out.channels * 2 ) );
		state.second = static_cast < int16_t > ( stock::read_le16 ( head + out.channels * 4 ) );

		if ( count > 0 )
			plane [ 0 ] = static_cast < float > ( state.second ) / 32768.0f;

		if ( count > 1 )
			plane [ 1 ] = static_cast < float > ( state.first ) / 32768.0f;

		for ( int64_t i = 2; i < count; i++ ) {

			int64_t nibble = ( i - 2 ) * out.channels + c;
			uint32_t pair = body [ nibble / 2 ];

			plane [ i ] = packed_microsoft_next ( state, nibble & 1 ? pair & 15 : pair >> 4 );

		}

	}

	return true;

}

void sound::packed_apple_block ( const uint8_t* packet, int64_t at, int64_t count, float* out ) {

	uint32_t head = stock::read_be16 ( packet );
	packed_ima state { static_cast < int16_t > ( head & 0xff80 ), stock::min ( static_cast < int32_t > ( head & 0x7f ), PACKED_IMA_STEPS - 1 ) };

	for ( int64_t i = 0; i < count; i++ ) {

		uint32_t pair = packet [ 2 + i / 2 ];

		out [ at + i ] = packed_ima_next ( state, i & 1 ? pair >> 4 : pair & 15 );

	}

}