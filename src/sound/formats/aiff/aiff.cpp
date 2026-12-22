#include "sound/formats/aiff/aiff.h"
#include "sound/formats/packed/packed.h"
#include "stock/essentials/basics/basics.h"
#include "stock/essentials/endian/endian.h"
#include "stock/math/scalar/scalar.h"

bool sound::aiff_is ( const uint8_t* bytes, int64_t size ) {

	return bytes && size >= 12 && stock::read_be32 ( bytes ) == aiff_code ( "FORM" ) && ( stock::read_be32 ( bytes + 8 ) == aiff_code ( "AIFF" ) || stock::read_be32 ( bytes + 8 ) == aiff_code ( "AIFC" ) );

}

bool sound::aiff_describe ( const uint8_t* at, int64_t size, bool compressed, aiff_format& out ) {

	if ( size < ( compressed ? 22 : 18 ) )
		return false;

	int32_t bits = stock::read_be16 ( at + 6 );

	out.channels = stock::read_be16 ( at );
	out.frames = stock::read_be32 ( at + 2 );
	out.sample_rate = aiff_rate ( at + 8 );
	out.width = ( bits + 7 ) / 8;
	out.coding = aiff_coding::WHOLE;

	switch ( compressed ? stock::read_be32 ( at + 18 ) : aiff_code ( "NONE" ) ) {

		case aiff_code ( "NONE" ): case aiff_code ( "twos" ):
			break;

		case aiff_code ( "in24" ):
			out.width = 3;
			break;

		case aiff_code ( "in32" ):
			out.width = 4;
			break;

		case aiff_code ( "sowt" ):
			out.coding = aiff_coding::WHOLE_LITTLE;
			break;

		case aiff_code ( "fl32" ): case aiff_code ( "FL32" ):
			out.coding = aiff_coding::FLOAT;
			out.width = 4;
			break;

		case aiff_code ( "fl64" ): case aiff_code ( "FL64" ):
			out.coding = aiff_coding::FLOAT;
			out.width = 8;
			break;

		case aiff_code ( "alaw" ): case aiff_code ( "ALAW" ):
			out.coding = aiff_coding::A_LAW;
			out.width = 1;
			break;

		case aiff_code ( "ulaw" ): case aiff_code ( "ULAW" ):
			out.coding = aiff_coding::MU_LAW;
			out.width = 1;
			break;

		case aiff_code ( "ima4" ):
			out.coding = aiff_coding::APPLE;
			out.width = PACKED_APPLE_BYTES;
			break;

		default:
			return false;

	}

	return out.channels >= 1 && out.channels <= CLIP_CHANNELS_MOST && out.sample_rate >= 1 && out.width >= 1 && ( out.width <= 4 || out.coding == aiff_coding::FLOAT || out.coding == aiff_coding::APPLE );

}

int32_t sound::aiff_rate ( const uint8_t* at ) {

	int32_t shift = 16383 + 63 - stock::read_be16 ( at );

	return shift < 33 || shift > 63 ? 0 : static_cast < int32_t > ( stock::read_be64 ( at + 2 ) >> shift );

}

bool sound::aiff_mark ( const uint8_t* marks, int64_t size, int32_t wanted, int32_t& frame ) {

	int64_t at = 2;

	while ( size - at >= 7 ) {

		if ( stock::read_be16 ( marks + at ) == wanted ) {

			frame = static_cast < int32_t > ( stock::min ( stock::read_be32 ( marks + at + 2 ), 0x7fffffffu ) );

			return true;

		}

		at += 6 + ( marks [ at + 6 ] / 2 + 1 ) * 2;

	}

	return false;

}

void sound::aiff_loop ( const uint8_t* instrument, const uint8_t* marks, int64_t marks_size, clip& out ) {

	int32_t start = 0;
	int32_t end = 0;

	if ( stock::read_be16 ( instrument + 8 ) == AIFF_LOOP_ONWARD && aiff_mark ( marks, marks_size, stock::read_be16 ( instrument + 10 ), start ) && aiff_mark ( marks, marks_size, stock::read_be16 ( instrument + 12 ), end ) )
		out.set_loop ( start, end );

}

float sound::aiff_sample ( const uint8_t* at, const aiff_format& format ) {

	uint32_t bits = 0;

	switch ( format.coding ) {

		case aiff_coding::FLOAT: return format.width == 8 ? static_cast < float > ( stock::double_from_bits ( stock::read_be64 ( at ) ) ) : stock::float_from_bits ( stock::read_be32 ( at ) );
		case aiff_coding::A_LAW: return packed_a_law ( at [ 0 ] );
		case aiff_coding::MU_LAW: return packed_mu_law ( at [ 0 ] );
		default: break;

	}

	for ( int32_t i = 0; i < format.width; i++ )
		bits |= static_cast < uint32_t > ( at [ format.coding == aiff_coding::WHOLE_LITTLE ? format.width - 1 - i : i ] ) << ( 24 - i * 8 );

	return static_cast < float > ( static_cast < int32_t > ( bits ) ) / 2147483648.0f;

}

bool sound::aiff_read ( const uint8_t* bytes, int64_t size, clip& out, stock::text& why ) {

	const uint8_t* data = nullptr;
	const uint8_t* marks = nullptr;
	const uint8_t* instrument = nullptr;
	int64_t data_size = 0;
	int64_t marks_size = 0;
	int64_t at = 12;
	aiff_format format;
	bool compressed = stock::read_be32 ( bytes + 8 ) == aiff_code ( "AIFC" );

	out.clear ( );

	while ( size - at >= 8 ) {

		uint32_t name = stock::read_be32 ( bytes + at );
		int64_t length = stock::read_be32 ( bytes + at + 4 );
		const uint8_t* body = bytes + at + 8;
		int64_t held = stock::min ( length, size - at - 8 );

		if ( name == aiff_code ( "COMM" ) && !aiff_describe ( body, held, compressed, format ) ) {

			why = stock::text ( "the AIFF file holds a kind of sound Lathe does not read" );

			return false;

		}

		if ( name == aiff_code ( "SSND" ) && held >= 8 ) {

			int64_t skipped = 8 + static_cast < int64_t > ( stock::read_be32 ( body ) );

			data = body + stock::min ( skipped, held );
			data_size = held - stock::min ( skipped, held );

		} else if ( name == aiff_code ( "MARK" ) && held >= 2 ) {

			marks = body;
			marks_size = held;

		} else if ( name == aiff_code ( "INST" ) && held >= 20 )
			instrument = body;

		at += 8 + length + ( length & 1 );

	}

	int64_t block = static_cast < int64_t > ( format.channels ) * format.width;
	int64_t frames = data && block > 0 ? stock::min ( format.frames, data_size / block ) : 0;
	bool apple = format.coding == aiff_coding::APPLE;

	if ( apple )
		frames *= PACKED_APPLE_FRAMES;

	if ( frames == 0 || frames > AIFF_FRAMES_MOST || !out.make ( format.channels, format.sample_rate, static_cast < int32_t > ( frames ) ) ) {

		why = stock::text ( "the AIFF file holds no sound or is damaged" );

		return false;

	}

	for ( int32_t c = 0; c < format.channels; c++ ) {

		float* plane = out.plane ( c );
		const uint8_t* from = data + c * format.width;

		for ( int64_t i = 0; apple && i < frames; i += PACKED_APPLE_FRAMES )
			packed_apple_block ( from + i / PACKED_APPLE_FRAMES * block, i, PACKED_APPLE_FRAMES, plane );

		for ( int64_t i = 0; !apple && i < frames; i++ )
			plane [ i ] = aiff_sample ( from + i * block, format );

	}

	if ( marks && instrument )
		aiff_loop ( instrument, marks, marks_size, out );

	return true;

}