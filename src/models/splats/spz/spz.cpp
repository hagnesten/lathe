#include "models/splats/spz/spz.h"
#include "stock/codecs/inflate/inflate.h"
#include "stock/codecs/zstd/unpacking/unpacking.h"
#include "stock/essentials/endian/endian.h"
#include "stock/math/exponential/exponential.h"
#include "stock/math/half/half.h"
#include "stock/math/scalar/scalar.h"
#include "stock/strings/writer/writer.h"

bool models::spz_is ( const uint8_t* bytes, int64_t size ) {

	return bytes && size >= 4 && ( stock::read_le32 ( bytes ) == SPZ_MAGIC || ( bytes [ 0 ] == 0x1f && bytes [ 1 ] == 0x8b ) );

}

bool models::spz_read ( const uint8_t* bytes, int64_t size, splat_cloud& out, stock::text& why ) {

	spz_reading state;

	out = splat_cloud ( );

	if ( !spz_is ( bytes, size ) ) {

		why = stock::text ( "it is not an SPZ file" );

		return false;

	}

	if ( stock::read_le32 ( bytes ) == SPZ_MAGIC ? !spz_parts ( state, bytes, size, why ) : !spz_whole ( state, bytes, size, why ) )
		return false;

	spz_open ( state, out );

	if ( cloud_finish ( out, why ) )
		return true;

	out = splat_cloud ( );

	return false;

}

int64_t models::spz_stream_bytes ( const spz_reading& state, int32_t stream ) {

	const int64_t widths [ SPZ_STREAMS ] = { state.version == 1 ? 6 : 9, 1, 3, 3, state.version >= 3 ? 4 : 3, ( ( state.degree + 1 ) * ( state.degree + 1 ) - 1 ) * 3 };

	return widths [ stream ] * state.count;

}

bool models::spz_head ( spz_reading& state, const uint8_t* bytes, stock::text& why ) {

	int64_t whole = 0;

	state.version = stock::read_le32 ( bytes + 4 );
	state.count = stock::read_le32 ( bytes + 8 );
	state.degree = bytes [ 12 ];
	state.fraction = bytes [ 13 ];

	if ( state.version < 1 || state.version > 4 ) {

		why = stock::writer ( ).add ( "Lathe reads versions 1 to 4 of SPZ, and this file is version " ).natural ( state.version ).take ( );

		return false;

	}

	if ( state.degree > 4 || state.fraction > 23 ) {

		why = stock::text ( "the head of the SPZ file does not read" );

		return false;

	}

	for ( int32_t i = 0; i < SPZ_STREAMS; i++ )
		whole += spz_stream_bytes ( state, i );

	if ( state.count <= CLOUD_DOTS_MOST && whole <= SPZ_BYTES_MOST )
		return true;

	why = stock::text ( "the file has too many splats" );

	return false;

}

bool models::spz_whole ( spz_reading& state, const uint8_t* bytes, int64_t size, stock::text& why ) {

	stock::inflate_error opened = stock::inflate_gzip ( bytes, size, state.bytes, SPZ_BYTES_MOST );

	if ( opened != stock::inflate_error::NONE ) {

		why = stock::writer ( ).add ( "the SPZ file does not unpack: " ).add ( stock::inflate_error_name ( opened ) ).take ( );

		return false;

	}

	if ( state.bytes.count ( ) < SPZ_OLD_HEAD || stock::read_le32 ( state.bytes.data ( ) ) != SPZ_MAGIC ) {

		why = stock::text ( "it is not an SPZ file" );

		return false;

	}

	if ( !spz_head ( state, state.bytes.data ( ), why ) )
		return false;

	int64_t at = SPZ_OLD_HEAD;

	for ( int32_t i = 0; i < SPZ_STREAMS; i++ ) {

		state.firsts [ i ] = at;
		at += spz_stream_bytes ( state, i );

	}

	if ( at > state.bytes.count ( ) || state.version > 3 ) {

		why = stock::writer ( ).add ( "the file ends before the last of its " ).number ( state.count ).add ( " splats" ).take ( );

		return false;

	}

	if ( state.bytes [ 14 ] & SPZ_NOTED )
		spz_notes ( state, state.bytes.data ( ) + at, state.bytes.count ( ) - at );

	return true;

}

bool models::spz_parts ( spz_reading& state, const uint8_t* bytes, int64_t size, stock::text& why ) {

	if ( size < SPZ_HEAD ) {

		why = stock::text ( "the SPZ file ends inside its head" );

		return false;

	}

	if ( !spz_head ( state, bytes, why ) )
		return false;

	int32_t streams = bytes [ 15 ];
	int64_t table = stock::read_le32 ( bytes + 16 );
	int64_t at = table + static_cast < int64_t > ( streams ) * SPZ_ENTRY;
	int32_t next = 0;

	if ( state.version != 4 || table < SPZ_HEAD || streams > SPZ_STREAMS_MOST || at > size ) {

		why = stock::text ( "the head of the SPZ file does not read" );

		return false;

	}

	if ( bytes [ 14 ] & SPZ_NOTED )
		spz_notes ( state, bytes + SPZ_HEAD, table - SPZ_HEAD );

	for ( int32_t i = 0; i < SPZ_STREAMS; i++ ) {

		int64_t wanted = spz_stream_bytes ( state, i );
		stock::list < uint8_t > part;

		state.firsts [ i ] = state.bytes.count ( );

		if ( wanted == 0 )
			continue;

		uint64_t packed = next < streams ? stock::read_le64 ( bytes + table + next * SPZ_ENTRY ) : 0;

		if ( packed == 0 || packed > static_cast < uint64_t > ( size - at ) || !stock::zstd_unpack ( bytes + at, static_cast < int64_t > ( packed ), wanted, part ) || part.count ( ) != wanted ) {

			why = stock::writer ( ).add ( "part " ).number ( i + 1 ).add ( " of the SPZ file does not unpack" ).take ( );

			return false;

		}

		state.bytes.add ( part.data ( ), part.count ( ) );
		at += static_cast < int64_t > ( packed );
		next++;

	}

	return true;

}

void models::spz_notes ( spz_reading& state, const uint8_t* bytes, int64_t size ) {

	int64_t at = 0;

	while ( size - at >= 8 ) {

		uint32_t kind = stock::read_le32 ( bytes + at );
		int64_t length = stock::read_le32 ( bytes + at + 4 );

		at += 8;

		if ( length > size - at )
			return;

		if ( kind == SPZ_AXES && length >= 4 ) {

			uint32_t axes = stock::read_le32 ( bytes + at );

			if ( axes >= 1 && axes <= SPZ_AXES_MOST )
				state.axes = axes;

		}

		at += length;

	}

}

models::cloud_frame models::spz_frame ( uint32_t axes ) {

	const char* const names [ SPZ_AXES_MOST ] = { "LDB", "RDB", "LUB", "RUB", "LDF", "RDF", "LUF", "RUF", "LFD", "RFD", "LFU", "RFU", "LBD", "RBD", "LBU", "RBU" };
	const char* letters = names [ axes - 1 ];
	stock::vector3 sides [ 3 ];

	for ( int32_t i = 0; i < 3; i++ ) {

		sides [ i ].x = letters [ i ] == 'R' ? 1.0f : letters [ i ] == 'L' ? -1.0f : 0.0f;
		sides [ i ].y = letters [ i ] == 'U' ? 1.0f : letters [ i ] == 'D' ? -1.0f : 0.0f;
		sides [ i ].z = letters [ i ] == 'B' ? 1.0f : letters [ i ] == 'F' ? -1.0f : 0.0f;

	}

	return cloud_frame_make ( sides [ 0 ], sides [ 1 ], sides [ 2 ] );

}

stock::quaternion models::spz_turn ( const uint8_t* at, uint32_t version ) {

	float parts [ 4 ] = { };
	float left = 1.0f;
	int32_t most = 3;

	if ( version < 3 ) {

		for ( int32_t i = 0; i < 3; i++ )
			parts [ i ] = ( static_cast < float > ( at [ i ] ) - 127.5f ) / 127.5f;

	} else {

		uint32_t bits = stock::read_le32 ( at );
		int32_t shift = 20;

		most = static_cast < int32_t > ( bits >> 30 );

		for ( int32_t i = 0; i < 4; i++ ) {

			if ( i == most )
				continue;

			float value = static_cast < float > ( ( bits >> shift ) & 511u ) / 511.0f * stock::sqrt_two_float * 0.5f;

			parts [ i ] = ( ( bits >> shift ) & 512u ) ? -value : value;
			shift -= 10;

		}

	}

	for ( int32_t i = 0; i < 4; i++ )
		if ( i != most )
			left -= parts [ i ] * parts [ i ];

	parts [ most ] = stock::sqrt ( stock::max ( left, 0.0f ) );

	return { parts [ 0 ], parts [ 1 ], parts [ 2 ], parts [ 3 ] };

}

void models::spz_open ( const spz_reading& state, splat_cloud& out ) {

	const cloud_frame frame = spz_frame ( state.axes );
	const uint8_t* streams [ SPZ_STREAMS ] = { };
	double unit = 1.0 / static_cast < double > ( 1 << state.fraction );
	int32_t turn_bytes = state.version >= 3 ? 4 : 3;
	int64_t term_bytes = ( ( state.degree + 1 ) * ( state.degree + 1 ) - 1 ) * 3;

	for ( int32_t i = 0; i < SPZ_STREAMS; i++ )
		streams [ i ] = state.bytes.data ( ) + state.firsts [ i ];

	out.bands = stock::min ( state.degree, CLOUD_BANDS_MOST );
	out.terms_most = cloud_reach ( frame );

	int32_t used = cloud_terms ( out.bands ) * 3;

	for ( int64_t i = 0; i < state.count; i++ ) {

		cloud_raw raw;

		for ( int32_t c = 0; c < 3; c++ ) {

			if ( state.version == 1 ) {

				raw.place [ c ] = static_cast < double > ( stock::half_to_float ( stock::read_le16 ( streams [ 0 ] + i * 6 + c * 2 ) ) );

			} else {

				const uint8_t* at = streams [ 0 ] + i * 9 + c * 3;
				uint32_t bits = static_cast < uint32_t > ( at [ 0 ] ) << 8 | static_cast < uint32_t > ( at [ 1 ] ) << 16 | static_cast < uint32_t > ( at [ 2 ] ) << 24;

				raw.place [ c ] = static_cast < double > ( static_cast < int32_t > ( bits ) >> 8 ) * unit;

			}

			raw.color [ c ] = 0.5f + CLOUD_BASE * ( static_cast < float > ( streams [ 2 ] [ i * 3 + c ] ) / 255.0f - 0.5f ) / SPZ_COLOR;
			raw.size [ c ] = stock::exp ( static_cast < float > ( streams [ 3 ] [ i * 3 + c ] ) / 16.0f - 10.0f );

		}

		raw.alpha = static_cast < float > ( streams [ 1 ] [ i ] ) / 255.0f;
		raw.turn = spz_turn ( streams [ 4 ] + i * turn_bytes, state.version );

		for ( int32_t k = 0; k < used; k++ )
			raw.terms [ k ] = ( static_cast < float > ( streams [ 5 ] [ i * term_bytes + k ] ) - 128.0f ) / 128.0f;

		cloud_push ( out, frame, raw );

	}

}