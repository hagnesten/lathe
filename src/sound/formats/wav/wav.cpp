#include "sound/formats/wav/wav.h"
#include "sound/formats/mp3/reading/reading.h"
#include "sound/formats/packed/packed.h"
#include "stock/essentials/endian/endian.h"
#include "stock/essentials/basics/basics.h"
#include "stock/math/scalar/scalar.h"

sound::wav_status sound::wav_read ( const uint8_t* bytes, int64_t size, clip& out, wav_facts& facts ) {

	out.clear ( );
	facts = wav_facts ( );

	if ( !wav_is ( bytes, size ) )
		return wav_status::NOT_WAVE;

	uint32_t told = stock::read_le32 ( bytes + 4 );
	bool open = told < WAV_SIZE_LEAST || told == WAV_SIZE_UNKNOWN;
	int64_t end = open ? size : stock::min ( size, static_cast < int64_t > ( told ) + 8 );
	int64_t large = -1;
	int64_t at = 12;
	wav_format format;
	bool have_format = false;
	const uint8_t* data = nullptr;
	int64_t data_size = 0;
	int64_t counted = -1;
	const uint8_t* loop = nullptr;
	uint32_t loop_size = 0;

	while ( at + 8 <= end ) {

		uint32_t name = stock::read_le32 ( bytes + at );
		uint32_t chunk = stock::read_le32 ( bytes + at + 4 );
		int64_t body = at + 8;
		int64_t room = end - body;

		if ( name == 0x20746D66u ) {

			if ( have_format )
				return wav_status::DAMAGED;

			if ( chunk > room )
				return wav_status::DAMAGED;

			wav_status read = wav_read_format ( bytes + body, chunk, format );

			if ( read != wav_status::OK )
				return read;

			have_format = true;

		} else if ( name == 0x61746164u ) {

			if ( !have_format )
				return wav_status::DAMAGED;

			data = bytes + body;
			data_size = static_cast < int64_t > ( chunk );

			if ( chunk == WAV_SIZE_UNKNOWN && large >= 0 )
				data_size = large;

			if ( open && chunk == 0 )
				data_size = room;

			if ( data_size > room ) {

				data_size = room;
				facts.cut = true;

			}

			if ( chunk == WAV_SIZE_UNKNOWN || chunk == 0 ) {

				at = body + data_size + ( data_size & 1 );

				continue;

			}

		} else if ( name == 0x34367364u && chunk >= 24 && chunk <= room ) {

			uint64_t whole = stock::read_le64 ( bytes + body + 8 );

			large = whole > 0 && whole < static_cast < uint64_t > ( size ) ? static_cast < int64_t > ( whole ) : size;

		} else if ( name == 0x74636166u && chunk >= 4 && chunk <= room ) {

			counted = stock::read_le32 ( bytes + body );

		} else if ( name == 0x6C706D73u && chunk <= room ) {

			loop = bytes + body;
			loop_size = chunk;

		}

		at = body + static_cast < int64_t > ( chunk ) + ( chunk & 1u );

	}

	if ( !have_format || !data )
		return wav_status::DAMAGED;

	if ( format.code == WAV_FORMAT_MP3 ) {

		stock::text why;

		if ( !mp3_read ( data, data_size, out, why ) )
			return wav_status::DAMAGED;

		if ( loop )
			wav_read_loop ( loop, loop_size, out );

		facts.channels = out.channels;
		facts.sample_rate = out.sample_rate;
		facts.frames = out.frames;

		return wav_status::OK;

	}

	int64_t frames = data_size / format.block * format.block_frames;

	if ( format.block_frames > 1 && counted >= 0 )
		frames = stock::min ( frames, counted );

	if ( frames > WAV_FRAMES_MOST )
		return wav_status::UNSUPPORTED;

	if ( !out.make ( format.channels, format.sample_rate, static_cast < int32_t > ( frames ) ) )
		return wav_status::UNSUPPORTED;

	if ( !wav_unpack ( data, format, out ) ) {

		out.clear ( );

		return wav_status::DAMAGED;

	}

	if ( loop )
		wav_read_loop ( loop, loop_size, out );

	facts.channels = format.channels;
	facts.sample_rate = format.sample_rate;
	facts.bits = format.bits;
	facts.real = format.code == WAV_FORMAT_FLOAT;
	facts.frames = static_cast < int32_t > ( frames );

	return wav_status::OK;

}

bool sound::wav_is ( const uint8_t* bytes, int64_t size ) {

	if ( !bytes || size < 12 || stock::read_le32 ( bytes + 8 ) != 0x45564157u )
		return false;

	uint32_t name = stock::read_le32 ( bytes );

	return name == 0x46464952u || name == 0x34364652u || name == 0x34365742u;

}

sound::wav_status sound::wav_read_format ( const uint8_t* at, uint32_t size, wav_format& format ) {

	if ( size < 16 )
		return wav_status::DAMAGED;

	format.code = stock::read_le16 ( at );
	format.channels = stock::read_le16 ( at + 2 );
	format.sample_rate = static_cast < int32_t > ( stock::min ( stock::read_le32 ( at + 4 ), 0x7FFFFFFFu ) );
	format.block = stock::read_le16 ( at + 12 );
	format.bits = stock::read_le16 ( at + 14 );

	if ( format.code == WAV_FORMAT_EXTENSIBLE ) {

		if ( size < 40 || stock::read_le16 ( at + 16 ) < 22 )
			return wav_status::DAMAGED;

		int32_t valid = stock::read_le16 ( at + 18 );

		format.code = stock::read_le16 ( at + 24 );

		if ( valid > format.bits )
			return wav_status::DAMAGED;

	}

	if ( format.code == WAV_FORMAT_MICROSOFT || format.code == WAV_FORMAT_IMA )
		return wav_read_packing ( at, size, format );

	if ( format.code == WAV_FORMAT_MP3 )
		return wav_status::OK;

	if ( format.code == WAV_FORMAT_PCM && format.bits > 8 && format.bits < 32 )
		format.bits = ( format.bits + 7 ) / 8 * 8;

	bool companded = format.code == WAV_FORMAT_A_LAW || format.code == WAV_FORMAT_MU_LAW;

	if ( format.code != WAV_FORMAT_PCM && format.code != WAV_FORMAT_FLOAT && !companded )
		return wav_status::UNSUPPORTED;

	if ( format.channels < 1 || format.sample_rate < 1 || format.bits % 8 != 0 || format.block != format.channels * ( format.bits / 8 ) )
		return wav_status::DAMAGED;

	bool known = companded ? format.bits == 8 : format.code == WAV_FORMAT_PCM ? ( format.bits == 8 || format.bits == 16 || format.bits == 24 || format.bits == 32 ) : ( format.bits == 32 || format.bits == 64 );

	if ( !known || format.channels > CLIP_CHANNELS_MOST )
		return wav_status::UNSUPPORTED;

	return wav_status::OK;

}

sound::wav_status sound::wav_read_packing ( const uint8_t* at, uint32_t size, wav_format& format ) {

	bool microsoft = format.code == WAV_FORMAT_MICROSOFT;

	if ( size < ( microsoft ? 22u : 20u ) || format.channels < 1 || format.sample_rate < 1 )
		return wav_status::DAMAGED;

	if ( format.bits != 4 || format.channels > CLIP_CHANNELS_MOST )
		return wav_status::UNSUPPORTED;

	int64_t held = microsoft ? packed_microsoft_frames ( format.channels, format.block ) : packed_ima_frames ( format.channels, format.block );

	format.block_frames = stock::read_le16 ( at + 18 );

	if ( format.block_frames < 1 || format.block_frames > held )
		return wav_status::DAMAGED;

	if ( microsoft ) {

		format.pair_count = stock::read_le16 ( at + 20 );
		format.pairs = at + 22;

		if ( format.pair_count < 1 || format.pair_count > PACKED_PAIRS_MOST || size < 22u + static_cast < uint32_t > ( format.pair_count ) * 4u )
			return wav_status::DAMAGED;

	}

	return wav_status::OK;

}

bool sound::wav_unpack ( const uint8_t* data, const wav_format& format, clip& out ) {

	if ( format.code == WAV_FORMAT_MICROSOFT || format.code == WAV_FORMAT_IMA ) {

		for ( int64_t at = 0; at < out.frames; at += format.block_frames, data += format.block ) {

			int64_t count = stock::min ( static_cast < int64_t > ( format.block_frames ), out.frames - at );

			if ( format.code == WAV_FORMAT_IMA )
				packed_ima_block ( data, at, count, out );
			else if ( !packed_microsoft_block ( data, format.pairs, format.pair_count, at, count, out ) )
				return false;

		}

		return true;

	}

	int32_t width = format.bits / 8;

	for ( int32_t c = 0; c < format.channels; c++ ) {

		float* plane = out.plane ( c );

		for ( int64_t f = 0; f < out.frames; f++ )
			plane [ f ] = wav_sample ( data + f * format.block + c * width, format.bits, format.code );

	}

	return true;

}

float sound::wav_sample ( const uint8_t* at, int32_t bits, uint32_t code ) {

	if ( code == WAV_FORMAT_A_LAW )
		return packed_a_law ( at [ 0 ] );

	if ( code == WAV_FORMAT_MU_LAW )
		return packed_mu_law ( at [ 0 ] );

	if ( code == WAV_FORMAT_FLOAT )
		return bits == 64 ? static_cast < float > ( stock::double_from_bits ( stock::read_le64 ( at ) ) ) : stock::float_from_bits ( stock::read_le32 ( at ) );

	switch ( bits ) {

		case 8: return static_cast < float > ( static_cast < int32_t > ( at [ 0 ] ) - 128 ) / 128.0f;
		case 16: return static_cast < float > ( static_cast < int16_t > ( stock::read_le16 ( at ) ) ) / 32768.0f;

		case 24: {

			int32_t value = static_cast < int32_t > ( static_cast < uint32_t > ( at [ 0 ] ) << 8 | static_cast < uint32_t > ( at [ 1 ] ) << 16 | static_cast < uint32_t > ( at [ 2 ] ) << 24 ) >> 8;

			return static_cast < float > ( value ) / 8388608.0f;

		}

		default: return static_cast < float > ( static_cast < double > ( static_cast < int32_t > ( stock::read_le32 ( at ) ) ) / 2147483648.0 );

	}

}

void sound::wav_read_loop ( const uint8_t* at, uint32_t size, clip& out ) {

	if ( size < 36 + 24 || stock::read_le32 ( at + 28 ) == 0 )
		return;

	uint32_t start = stock::read_le32 ( at + 36 + 8 );
	uint32_t last = stock::read_le32 ( at + 36 + 12 );

	if ( last < 0x7FFFFFFFu )
		out.set_loop ( static_cast < int32_t > ( start ), static_cast < int32_t > ( last ) + 1 );

}

bool sound::wav_write ( const clip& source, wav_kind kind, stock::list < uint8_t >& out ) {

	out.clear ( );

	if ( source.channels < 1 || source.channels > 0xFFFF || source.sample_rate < 1 )
		return false;

	int32_t width = kind == wav_kind::PCM_16 ? 2 : kind == wav_kind::PCM_24 ? 3 : 4;
	int64_t block = static_cast < int64_t > ( source.channels ) * width;
	int64_t data = block * source.frames;
	bool extensible = source.channels > 2 || kind == wav_kind::PCM_24;
	int64_t format_size = extensible ? 40 : 16;
	int64_t loop_size = source.has_loop ( ) ? WAV_LOOP_SIZE : 0;
	int64_t total = 12 + 8 + format_size + 8 + data + ( data & 1 ) + loop_size;

	if ( total > 0x7FFFFFFFll )
		return false;

	out.fill ( static_cast < int32_t > ( total ), 0 );

	uint8_t* at = out.data ( );
	uint16_t code = kind == wav_kind::FLOAT_32 ? WAV_FORMAT_FLOAT : WAV_FORMAT_PCM;

	stock::write_le32 ( at, 0x46464952u );
	stock::write_le32 ( at + 4, static_cast < uint32_t > ( total - 8 ) );
	stock::write_le32 ( at + 8, 0x45564157u );
	stock::write_le32 ( at + 12, 0x20746D66u );
	stock::write_le32 ( at + 16, static_cast < uint32_t > ( format_size ) );
	stock::write_le16 ( at + 20, extensible ? static_cast < uint16_t > ( WAV_FORMAT_EXTENSIBLE ) : code );
	stock::write_le16 ( at + 22, static_cast < uint16_t > ( source.channels ) );
	stock::write_le32 ( at + 24, static_cast < uint32_t > ( source.sample_rate ) );
	stock::write_le32 ( at + 28, static_cast < uint32_t > ( source.sample_rate * block ) );
	stock::write_le16 ( at + 32, static_cast < uint16_t > ( block ) );
	stock::write_le16 ( at + 34, static_cast < uint16_t > ( width * 8 ) );

	if ( extensible ) {

		const uint8_t tail [ 14 ] = { 0x00, 0x00, 0x00, 0x00, 0x10, 0x00, 0x80, 0x00, 0x00, 0xAA, 0x00, 0x38, 0x9B, 0x71 };

		stock::write_le16 ( at + 36, 22 );
		stock::write_le16 ( at + 38, static_cast < uint16_t > ( width * 8 ) );
		stock::write_le32 ( at + 40, 0 );
		stock::write_le16 ( at + 44, code );

		for ( int32_t i = 0; i < 14; i++ )
			at [ 46 + i ] = tail [ i ];

	}

	uint8_t* body = at + 20 + format_size;

	stock::write_le32 ( body, 0x61746164u );
	stock::write_le32 ( body + 4, static_cast < uint32_t > ( data ) );
	body += 8;

	for ( int32_t f = 0; f < source.frames; f++ )
		for ( int32_t c = 0; c < source.channels; c++ )
			wav_put_sample ( body + f * block + c * width, source.plane ( c ) [ f ], kind );

	if ( loop_size )
		wav_put_loop ( body + data + ( data & 1 ), source );

	return true;

}

void sound::wav_put_loop ( uint8_t* at, const clip& source ) {

	stock::write_le32 ( at, 0x6C706D73u );
	stock::write_le32 ( at + 4, WAV_LOOP_SIZE - 8 );
	stock::write_le32 ( at + 8 + 8, static_cast < uint32_t > ( 1000000000ll / source.sample_rate ) );
	stock::write_le32 ( at + 8 + 12, 60 );
	stock::write_le32 ( at + 8 + 28, 1 );
	stock::write_le32 ( at + 8 + 36 + 8, static_cast < uint32_t > ( source.loop_start ) );
	stock::write_le32 ( at + 8 + 36 + 12, static_cast < uint32_t > ( source.loop_end - 1 ) );

}
void sound::wav_put_sample ( uint8_t* at, float value, wav_kind kind ) {

	if ( kind == wav_kind::FLOAT_32 ) {

		stock::write_le32 ( at, stock::float_bits ( value ) );

		return;

	}

	double clamped = stock::clamp ( static_cast < double > ( value ), -1.0, 1.0 );

	if ( kind == wav_kind::PCM_16 ) {

		int32_t whole = static_cast < int32_t > ( stock::clamp ( stock::round ( clamped * 32768.0 ), -32768.0, 32767.0 ) );

		stock::write_le16 ( at, static_cast < uint16_t > ( whole ) );

		return;

	}

	int32_t whole = static_cast < int32_t > ( stock::clamp ( stock::round ( clamped * 8388608.0 ), -8388608.0, 8388607.0 ) );
	uint32_t bits = static_cast < uint32_t > ( whole );

	at [ 0 ] = static_cast < uint8_t > ( bits );
	at [ 1 ] = static_cast < uint8_t > ( bits >> 8 );
	at [ 2 ] = static_cast < uint8_t > ( bits >> 16 );

}

const char* sound::wav_status_name ( wav_status status ) {

	switch ( status ) {

		case wav_status::OK: return "ok";
		case wav_status::NOT_WAVE: return "not a WAVE file";
		case wav_status::DAMAGED: return "damaged";
		case wav_status::UNSUPPORTED: return "unsupported";

	}

	return "unknown";

}