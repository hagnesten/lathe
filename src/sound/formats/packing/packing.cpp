#include "sound/formats/packing/packing.h"
#include "sound/formats/wav/wav.h"
#include "stock/essentials/basics/basics.h"
#include "stock/essentials/endian/endian.h"
#include "stock/math/scalar/scalar.h"

int32_t sound::packing_whole ( float sample ) {

	return stock::clamp ( stock::round_to_int32 ( static_cast < double > ( stock::clamp ( sample, -1.0f, 1.0f ) ) * 32768.0 ), -32768, 32767 );

}

uint32_t sound::packing_nibble ( packed_ima& state, int32_t wanted ) {

	uint32_t sign = wanted < state.value ? 8 : 0;
	uint32_t best = sign;
	packed_ima reached = state;
	int32_t least = 0x7fffffff;

	for ( uint32_t size = 0; size < 8; size++ ) {

		packed_ima tried = state;

		packed_ima_next ( tried, sign | size );

		int32_t off = stock::abs ( tried.value - wanted );

		if ( off >= least )
			continue;

		least = off;
		best = sign | size;
		reached = tried;

	}

	state = reached;

	return best;

}

int32_t sound::packing_step ( const float* samples, int32_t count ) {

	int64_t least = 0x7fffffffffffffffll;
	int32_t best = 0;

	for ( int32_t step = 0; step < PACKED_IMA_STEPS; step++ ) {

		packed_ima state { packing_whole ( samples [ 0 ] ), step };
		int64_t off = 0;

		for ( int32_t i = 1; i < stock::min ( count, PACKING_TRIED ); i++ ) {

			int32_t wanted = packing_whole ( samples [ i ] );

			packing_nibble ( state, wanted );
			off += static_cast < int64_t > ( state.value - wanted ) * ( state.value - wanted );

		}

		if ( off >= least )
			continue;

		least = off;
		best = step;

	}

	return best;

}

void sound::packing_block ( const float* samples, int32_t count, int32_t stride, packed_ima& state, uint8_t* head, uint8_t* body ) {

	int32_t frames = ( PACKING_BLOCK - 4 ) * 2;

	state.value = count > 0 ? packing_whole ( samples [ 0 ] ) : 0;
	stock::write_le16 ( head, static_cast < uint16_t > ( state.value ) );
	head [ 2 ] = static_cast < uint8_t > ( state.step );
	head [ 3 ] = 0;

	for ( int32_t i = 0; i < frames; i++ ) {

		uint32_t nibble = packing_nibble ( state, i + 1 < count ? packing_whole ( samples [ i + 1 ] ) : 0 );
		uint8_t& pair = body [ i / 8 * stride + i % 8 / 2 ];

		pair = static_cast < uint8_t > ( i & 1 ? pair | nibble << 4 : nibble );

	}

}

bool sound::packing_wav ( const clip& from, stock::list < uint8_t >& out ) {

	out.clear ( );

	if ( from.frames < 1 || from.channels < 1 || from.channels > PACKING_CHANNELS_MOST || from.sample_rate < 1 )
		return false;

	int32_t block = PACKING_BLOCK * from.channels;
	int32_t each = static_cast < int32_t > ( packed_ima_frames ( from.channels, block ) );
	int32_t blocks = static_cast < int32_t > ( ( static_cast < int64_t > ( from.frames ) + each - 1 ) / each );
	int64_t data = static_cast < int64_t > ( blocks ) * block;
	int64_t total = PACKING_HEAD + data + ( from.has_loop ( ) ? WAV_LOOP_SIZE : 0 );

	if ( total > 0x7fffffff )
		return false;

	out.resize ( static_cast < int32_t > ( total ) );

	uint8_t* at = out.data ( );

	stock::write_le32 ( at, 0x46464952u );
	stock::write_le32 ( at + 4, static_cast < uint32_t > ( total - 8 ) );
	stock::write_le32 ( at + 8, 0x45564157u );
	stock::write_le32 ( at + 12, 0x20746D66u );
	stock::write_le32 ( at + 16, 20 );
	stock::write_le16 ( at + 20, WAV_FORMAT_IMA );
	stock::write_le16 ( at + 22, static_cast < uint16_t > ( from.channels ) );
	stock::write_le32 ( at + 24, static_cast < uint32_t > ( from.sample_rate ) );
	stock::write_le32 ( at + 28, static_cast < uint32_t > ( static_cast < int64_t > ( from.sample_rate ) * block / each ) );
	stock::write_le16 ( at + 32, static_cast < uint16_t > ( block ) );
	stock::write_le16 ( at + 34, 4 );
	stock::write_le16 ( at + 36, 2 );
	stock::write_le16 ( at + 38, static_cast < uint16_t > ( each ) );
	stock::write_le32 ( at + 40, 0x74636166u );
	stock::write_le32 ( at + 44, 4 );
	stock::write_le32 ( at + 48, static_cast < uint32_t > ( from.frames ) );
	stock::write_le32 ( at + 52, 0x61746164u );
	stock::write_le32 ( at + 56, static_cast < uint32_t > ( data ) );

	for ( int32_t c = 0; c < from.channels; c++ ) {

		packed_ima state;

		state.step = packing_step ( from.plane ( c ), from.frames );

		for ( int32_t b = 0; b < blocks; b++ ) {

			uint8_t* to = at + PACKING_HEAD + static_cast < int64_t > ( b ) * block;

			packing_block ( from.plane ( c ) + b * each, from.frames - b * each, from.channels * 4, state, to + c * 4, to + from.channels * 4 + c * 4 );

		}

	}

	if ( from.has_loop ( ) )
		wav_put_loop ( at + PACKING_HEAD + data, from );

	return true;

}