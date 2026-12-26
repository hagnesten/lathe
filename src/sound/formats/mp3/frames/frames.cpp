#include "sound/formats/mp3/frames/frames.h"
#include "stock/essentials/basics/basics.h"

constexpr int16_t mp3_long_edges [ 5 ] [ 23 ] = {

	{ 0, 4, 8, 12, 16, 20, 24, 30, 36, 44, 52, 62, 74, 90, 110, 134, 162, 196, 238, 288, 342, 418, 576 },
	{ 0, 4, 8, 12, 16, 20, 24, 30, 36, 42, 50, 60, 72, 88, 106, 128, 156, 190, 230, 276, 330, 384, 576 },
	{ 0, 4, 8, 12, 16, 20, 24, 30, 36, 44, 54, 66, 82, 102, 126, 156, 194, 240, 296, 364, 448, 550, 576 },
	{ 0, 6, 12, 18, 24, 30, 36, 44, 54, 66, 80, 96, 116, 140, 168, 200, 238, 284, 336, 396, 464, 522, 576 },
	{ 0, 12, 24, 36, 48, 60, 72, 88, 108, 132, 160, 192, 232, 280, 336, 400, 476, 566, 568, 570, 572, 574, 576 }

};

constexpr int16_t mp3_long_24000 [ 23 ] = { 0, 6, 12, 18, 24, 30, 36, 44, 54, 66, 80, 96, 114, 136, 162, 194, 232, 278, 332, 394, 464, 540, 576 };

constexpr int16_t mp3_short_edges [ 7 ] [ 14 ] = {

	{ 0, 4, 8, 12, 16, 22, 30, 40, 52, 66, 84, 106, 136, 192 },
	{ 0, 4, 8, 12, 16, 22, 28, 38, 50, 64, 80, 100, 126, 192 },
	{ 0, 4, 8, 12, 16, 22, 30, 42, 58, 78, 104, 138, 180, 192 },
	{ 0, 4, 8, 12, 18, 24, 32, 42, 56, 74, 100, 132, 174, 192 },
	{ 0, 4, 8, 12, 18, 26, 36, 48, 62, 80, 104, 136, 180, 192 },
	{ 0, 4, 8, 12, 18, 26, 36, 48, 62, 80, 104, 134, 174, 192 },
	{ 0, 8, 16, 24, 36, 52, 72, 96, 124, 160, 162, 164, 166, 192 }

};

int32_t sound::mp3_free_bytes ( const uint8_t* bytes, int64_t size, int32_t from ) {

	int64_t last = stock::min ( size - 4, static_cast < int64_t > ( MP3_FREE_MOST ) );

	for ( int64_t at = from; at <= last; at++ ) {

		const uint8_t* next = bytes + at;

		if ( next [ 0 ] != 0xff || next [ 1 ] != bytes [ 1 ] || ( ( next [ 2 ] ^ bytes [ 2 ] ) & 0xfc ) != 0 || ( next [ 3 ] >> 6 == MP3_MONO ) != ( bytes [ 3 ] >> 6 == MP3_MONO ) )
			continue;

		int32_t made = static_cast < int32_t > ( at ) - ( bytes [ 2 ] >> 1 & 1 );
		int64_t after = at + made + ( next [ 2 ] >> 1 & 1 );

		if ( after + 4 > size || ( bytes [ after ] == 0xff && bytes [ after + 1 ] == bytes [ 1 ] && ( ( bytes [ after + 2 ] ^ bytes [ 2 ] ) & 0xfc ) == 0 ) )
			return made;

	}

	return 0;

}

bool sound::mp3_frame_read ( const uint8_t* bytes, int64_t size, mp3_frame& out, int32_t free_bytes ) {

	constexpr int32_t rates [ 3 ] = { 44100, 48000, 32000 };
	constexpr int32_t speeds [ 2 ] [ 15 ] = { { 0, 32, 40, 48, 56, 64, 80, 96, 112, 128, 160, 192, 224, 256, 320 }, { 0, 8, 16, 24, 32, 40, 48, 56, 64, 80, 96, 112, 128, 144, 160 } };

	if ( size < 4 || bytes [ 0 ] != 0xff || ( bytes [ 1 ] & 0xe6 ) != 0xe2 )
		return false;

	int32_t version = bytes [ 1 ] >> 3 & 3;
	int32_t speed = bytes [ 2 ] >> 4;
	int32_t rate = bytes [ 2 ] >> 2 & 3;
	int32_t mode = bytes [ 3 ] >> 6;

	if ( version == 1 || speed == 15 || rate == 3 )
		return false;

	int32_t lowered = version == 3 ? 0 : version == 2 ? 1 : 2;

	out.halved = lowered > 0;
	out.rate_index = lowered * 3 + rate;
	out.sample_rate = rates [ rate ] >> lowered;
	out.channels = mode == MP3_MONO ? 1 : 2;
	out.granules = out.halved ? 1 : 2;
	out.head_bytes = bytes [ 1 ] & 1 ? 4 : 6;
	out.side_bytes = out.halved ? ( mode == MP3_MONO ? 9 : 17 ) : ( mode == MP3_MONO ? 17 : 32 );
	out.bytes = ( out.halved ? 72000 : 144000 ) * speeds [ out.halved ] [ speed ] / out.sample_rate + ( bytes [ 2 ] >> 1 & 1 );
	out.free_bytes = speed == 0 ? free_bytes > 0 ? free_bytes : mp3_free_bytes ( bytes, size, out.head_bytes + out.side_bytes ) : 0;
	out.bytes += out.free_bytes;
	out.middle = mode == MP3_JOINT && ( bytes [ 3 ] & 0x20 ) != 0;
	out.intensity = mode == MP3_JOINT && ( bytes [ 3 ] & 0x10 ) != 0;

	return out.bytes >= out.head_bytes + out.side_bytes;

}

bool sound::mp3_side_read ( const uint8_t* bytes, const mp3_frame& frame, mp3_side& out ) {

	bit_reader from { bytes + frame.head_bytes, frame.side_bytes, 0 };

	out = mp3_side ( );
	out.back = static_cast < int32_t > ( bits_take ( from, frame.halved ? 8 : 9 ) );
	bits_take ( from, frame.halved ? frame.channels : frame.channels == 1 ? 5 : 3 );

	for ( int32_t c = 0; !frame.halved && c < frame.channels; c++ )
		out.shared [ c ] = bits_take ( from, 4 );

	for ( int32_t g = 0; g < frame.granules; g++ ) {

		for ( int32_t c = 0; c < frame.channels; c++ ) {

			mp3_part& part = out.parts [ g ] [ c ];

			mp3_part_read ( from, frame, part );

			if ( part.big_values * 2 > MP3_LINES )
				return false;

			for ( int32_t select : part.selects )
				if ( select == 4 || select == 14 )
					return false;

		}

	}

	return true;

}

void sound::mp3_part_read ( bit_reader& from, const mp3_frame& frame, mp3_part& out ) {

	out.bits = static_cast < int32_t > ( bits_take ( from, 12 ) );
	out.big_values = static_cast < int32_t > ( bits_take ( from, 9 ) );
	out.gain = static_cast < int32_t > ( bits_take ( from, 8 ) );
	out.packing = static_cast < int32_t > ( bits_take ( from, frame.halved ? 9 : 4 ) );

	const int16_t* bands = mp3_long_bands ( frame.rate_index );

	if ( bits_take ( from, 1 ) != 0 ) {

		out.block = static_cast < int32_t > ( bits_take ( from, 2 ) );
		out.mixed = bits_take ( from, 1 ) != 0;

		for ( int32_t i = 0; i < 2; i++ )
			out.selects [ i ] = static_cast < int32_t > ( bits_take ( from, 5 ) );

		for ( int32_t& gain : out.window_gains )
			gain = static_cast < int32_t > ( bits_take ( from, 3 ) );

		out.regions [ 0 ] = out.block == MP3_BLOCK_SHORT ? mp3_short_bands ( frame.rate_index ) [ 3 ] * 3 : bands [ 8 ];
		out.regions [ 1 ] = MP3_LINES;

	} else {

		for ( int32_t& select : out.selects )
			select = static_cast < int32_t > ( bits_take ( from, 5 ) );

		int32_t first = static_cast < int32_t > ( bits_take ( from, 4 ) ) + 1;
		int32_t second = first + static_cast < int32_t > ( bits_take ( from, 3 ) ) + 1;

		out.regions [ 0 ] = bands [ first ];
		out.regions [ 1 ] = bands [ stock::min ( second, 22 ) ];

	}

	out.raised = !frame.halved && bits_take ( from, 1 ) != 0;
	out.coarse = bits_take ( from, 1 ) != 0;
	out.flat_quads = bits_take ( from, 1 ) != 0;

}

const int16_t* sound::mp3_long_bands ( int32_t rate_index ) {

	return rate_index == 4 ? mp3_long_24000 : mp3_long_edges [ rate_index < 3 ? rate_index : rate_index == 8 ? 4 : 3 ];

}

const int16_t* sound::mp3_short_bands ( int32_t rate_index ) {

	return mp3_short_edges [ rate_index < 5 ? rate_index : rate_index == 8 ? 6 : 5 ];

}