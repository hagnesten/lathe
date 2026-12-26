#include "sound/formats/mp3/reading/reading.h"
#include "stock/essentials/basics/basics.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/memory/allocator/allocator.h"

bool sound::mp3_is ( const uint8_t* bytes, int64_t size ) {

	mp3_frame frame;

	return bytes && ( ( size >= 10 && stock::bytes_equal ( bytes, "ID3", 3 ) ) || ( mp3_frame_read ( bytes, size, frame ) && mp3_frame_find ( bytes, size, 0, mp3_frame ( ), frame ) == 0 ) );

}

int64_t sound::mp3_skip_tags ( const uint8_t* bytes, int64_t size ) {

	int64_t at = 0;

	while ( size - at >= 10 && stock::bytes_equal ( bytes + at, "ID3", 3 ) ) {

		const uint8_t* tag = bytes + at;
		int64_t length = ( tag [ 6 ] & 127 ) << 21 | ( tag [ 7 ] & 127 ) << 14 | ( tag [ 8 ] & 127 ) << 7 | ( tag [ 9 ] & 127 );

		at += length + ( tag [ 5 ] & 0x10 ? 20 : 10 );

	}

	return stock::min ( at, size );

}

int64_t sound::mp3_frame_find ( const uint8_t* bytes, int64_t size, int64_t from, const mp3_frame& like, mp3_frame& out ) {

	for ( int64_t at = from; at + 4 <= size; at++ ) {

		mp3_frame next;

		if ( !mp3_frame_read ( bytes + at, size - at, out, like.free_bytes ) || at + out.bytes > size )
			continue;

		if ( like.channels > 0 && ( ( like.free_bytes > 0 ) != ( out.free_bytes > 0 ) || like.rate_index != out.rate_index || like.channels != out.channels ) )
			continue;

		if ( like.channels > 0 && at == from )
			return at;

		int64_t after = at + out.bytes;

		if ( size - after < 4 || stock::bytes_equal ( bytes + after, "TAG", 3 ) || ( mp3_frame_read ( bytes + after, size - after, next, out.free_bytes ) && next.rate_index == out.rate_index ) )
			return at;

	}

	return -1;

}

bool sound::mp3_trim_read ( const uint8_t* bytes, const mp3_frame& frame, mp3_trim& out ) {

	int32_t at = 4 + frame.side_bytes;

	if ( frame.bytes < at + 8 || ( !stock::bytes_equal ( bytes + at, "Xing", 4 ) && !stock::bytes_equal ( bytes + at, "Info", 4 ) ) )
		return false;

	int32_t holds = bytes [ at + 7 ];

	at += 8 + ( holds & 1 ? 4 : 0 ) + ( holds & 2 ? 4 : 0 ) + ( holds & 4 ? 100 : 0 ) + ( holds & 8 ? 4 : 0 );

	if ( frame.bytes >= at + 24 && bytes [ at ] != 0 ) {

		const uint8_t* trims = bytes + at + 21;

		out.front = ( trims [ 0 ] << 4 | trims [ 1 ] >> 4 ) + MP3_DELAY;
		out.back = stock::max ( ( ( trims [ 1 ] & 15 ) << 8 | trims [ 2 ] ) - MP3_DELAY, 0 );

	}

	return true;

}

void sound::mp3_frame_decode ( mp3_reader& reader, const uint8_t* bytes, const mp3_frame& frame, float* const* out ) {

	mp3_side side;
	stock::list < uint8_t >& packed = reader.packed;

	if ( packed.count ( ) > MP3_PACKED_MOST ) {

		stock::bytes_copy ( packed.data ( ), packed.data ( ) + packed.count ( ) - MP3_BACK_MOST, MP3_BACK_MOST );
		packed.cut ( MP3_BACK_MOST );

	}

	int32_t before = packed.count ( );
	bool sound = mp3_side_read ( bytes, frame, side ) && side.back <= before;

	packed.add ( bytes + frame.head_bytes + frame.side_bytes, frame.bytes - frame.head_bytes - frame.side_bytes );

	if ( !sound )
		side = mp3_side ( );

	bit_reader from { packed.data ( ), packed.count ( ), static_cast < int64_t > ( before - side.back ) * 8 };

	for ( int32_t c = 0; c < frame.channels; c++ )
		reader.spectra [ c ].scales = mp3_scales ( );

	for ( int32_t g = 0; g < frame.granules; g++ ) {

		mp3_granule_decode ( reader, from, frame, side, g );

		for ( int32_t c = 0; c < frame.channels; c++ )
			mp3_synthesize ( reader.waves, side.parts [ g ] [ c ], reader.spectra [ c ].lines, reader.spectra [ c ].used, reader.voices [ c ], out [ c ] + g * MP3_LINES );

	}

}

void sound::mp3_granule_decode ( mp3_reader& reader, bit_reader& from, const mp3_frame& frame, mp3_side& side, int32_t granule ) {

	mp3_part* parts = side.parts [ granule ];

	for ( int32_t c = 0; c < frame.channels; c++ ) {

		mp3_part& part = parts [ c ];
		mp3_spectrum& spectrum = reader.spectra [ c ];
		int64_t end = from.at + part.bits;

		if ( end > from.size * 8 ) {

			part = mp3_part ( );
			end = from.size * 8;

		}

		if ( frame.halved )
			mp3_scales_read_halved ( from, part, frame.intensity && c == 1, spectrum.scales );
		else
			mp3_scales_read ( from, part, granule > 0 ? side.shared [ c ] : 0, spectrum.scales );

		mp3_lines_read ( reader.tables, from, end, part, spectrum );
		mp3_lines_scale ( frame, part, spectrum );
		from.at = end;

	}

	if ( frame.middle || frame.intensity )
		mp3_lines_join ( frame, parts [ 1 ], reader.spectra [ 0 ], reader.spectra [ 1 ] );

	for ( int32_t c = 0; c < frame.channels; c++ ) {

		mp3_lines_order ( frame, parts [ c ], reader.spectra [ c ] );
		mp3_lines_soften ( reader.tables, parts [ c ], reader.spectra [ c ] );

	}

}

bool sound::mp3_read ( const uint8_t* bytes, int64_t size, clip& out, stock::text& why ) {

	mp3_frame first;
	mp3_frame frame;
	mp3_trim trim;
	stock::list < float > planes [ 2 ];
	int64_t at = mp3_frame_find ( bytes, size, mp3_skip_tags ( bytes, size ), first, frame );

	if ( at < 0 ) {

		why = stock::text ( "the MP3 file holds no layer III sound" );

		return false;

	}

	mp3_reader* reader = stock::create < mp3_reader > ( stock::memory_tag::SOUND );

	mp3_tables_make ( reader->tables );
	mp3_waves_make ( reader->waves );
	first = frame;

	if ( mp3_trim_read ( bytes + at, frame, trim ) )
		at = mp3_frame_find ( bytes, size, at + frame.bytes, first, frame );

	while ( at >= 0 && ( planes [ 0 ].count ( ) + 1152ll ) * first.channels <= MP3_SAMPLES_MOST ) {

		int32_t start = planes [ 0 ].count ( );
		float* parts [ 2 ] = { };

		for ( int32_t c = 0; c < first.channels; c++ ) {

			planes [ c ].resize ( start + frame.granules * MP3_LINES );
			parts [ c ] = planes [ c ].data ( ) + start;

		}

		mp3_frame_decode ( *reader, bytes + at, frame, parts );
		at = mp3_frame_find ( bytes, size, at + frame.bytes, first, frame );

	}

	stock::destroy ( reader );

	if ( at >= 0 ) {

		why = stock::text ( "the sound is too long" );

		return false;

	}

	int32_t frames = planes [ 0 ].count ( ) - trim.front - trim.back;

	if ( frames <= 0 || !out.make ( first.channels, first.sample_rate, frames ) ) {

		why = stock::text ( "the MP3 file holds no sound" );

		return false;

	}

	for ( int32_t c = 0; c < first.channels; c++ )
		stock::bytes_copy ( out.plane ( c ), planes [ c ].data ( ) + trim.front, frames * static_cast < int64_t > ( sizeof ( float ) ) );

	return true;

}