#include "models/fbx/records/records.h"
#include "models/fbx/binary/binary.h"
#include "stock/codecs/deflate/deflate.h"
#include "stock/essentials/endian/endian.h"
#include "stock/math/scalar/scalar.h"

void models::fbx_records_start ( fbx_records& out ) {

	uint8_t head [ FBX_BINARY_HEAD ] = { 'K', 'a', 'y', 'd', 'a', 'r', 'a', ' ', 'F', 'B', 'X', ' ', 'B', 'i', 'n', 'a', 'r', 'y', ' ', ' ', 0, 0x1A, 0 };

	out = fbx_records ( );
	stock::write_le32 ( head + 23, FBX_RECORDS_VERSION );
	fbx_bytes_add ( out, head, FBX_BINARY_HEAD );

}

void models::fbx_records_mark ( fbx_records& out, const char* name ) {

	const uint8_t mark [ FBX_RECORDS_ALIGN ] = { 0x28, 0xB3, 0x2A, 0xEB, 0xB6, 0x24, 0xCC, 0xC2, 0xBF, 0xC8, 0xB0, 0x2A, 0xA9, 0x2B, 0xFC, 0xF1 };

	fbx_begin ( out, name );
	fbx_value_add ( out, 'R', mark, FBX_RECORDS_ALIGN );
	fbx_end ( out );

}

void models::fbx_records_finish ( fbx_records& out ) {

	const uint8_t before [ FBX_RECORDS_ALIGN ] = { 0xFA, 0xBC, 0xAB, 0x09, 0xD0, 0xC8, 0xD4, 0x66, 0xB1, 0x76, 0xFB, 0x83, 0x1C, 0xF7, 0x26, 0x7E };
	const uint8_t after [ FBX_RECORDS_ALIGN ] = { 0xF8, 0x5A, 0x8C, 0x6A, 0xDE, 0xF5, 0xD9, 0x7E, 0xEC, 0xE9, 0x0C, 0xE3, 0x75, 0x8F, 0x29, 0x0B };
	const uint8_t none [ FBX_RECORDS_GAP ] = { };
	uint8_t version [ 4 ] = { };

	stock::write_le32 ( version, FBX_RECORDS_VERSION );
	fbx_bytes_add ( out, none, FBX_NARROW_RECORD );
	fbx_bytes_add ( out, before, FBX_RECORDS_ALIGN );
	fbx_bytes_add ( out, none, 4 );
	fbx_bytes_add ( out, none, FBX_RECORDS_ALIGN - out.bytes.count ( ) % FBX_RECORDS_ALIGN );
	fbx_bytes_add ( out, version, 4 );
	fbx_bytes_add ( out, none, FBX_RECORDS_GAP );
	fbx_bytes_add ( out, after, FBX_RECORDS_ALIGN );

}

void models::fbx_bytes_add ( fbx_records& out, const void* bytes, int64_t count ) {

	if ( out.full || out.bytes.count ( ) + count > FBX_RECORDS_MOST ) {

		out.full = true;

		return;

	}

	if ( count > 0 )
		out.bytes.add ( static_cast < const uint8_t* > ( bytes ), static_cast < int32_t > ( count ) );

}

void models::fbx_begin ( fbx_records& out, const char* name ) {

	const uint8_t none [ FBX_NARROW_RECORD - 1 ] = { };
	uint8_t length = static_cast < uint8_t > ( stock::length ( name ) );
	fbx_record_open made;

	fbx_settle ( out );

	if ( !out.open.empty ( ) )
		out.open.back ( ).filled = true;

	made.at = out.bytes.count ( );
	fbx_bytes_add ( out, none, FBX_NARROW_RECORD - 1 );
	fbx_bytes_add ( out, &length, 1 );
	fbx_bytes_add ( out, name, length );
	made.values = out.bytes.count ( );
	out.open.push ( made );

}

void models::fbx_settle ( fbx_records& out ) {

	if ( out.full || out.open.empty ( ) || out.open.back ( ).filled )
		return;

	const fbx_record_open& one = out.open.back ( );
	uint8_t* head = out.bytes.data ( ) + one.at;

	stock::write_le32 ( head + 4, static_cast < uint32_t > ( one.count ) );
	stock::write_le32 ( head + 8, static_cast < uint32_t > ( out.bytes.count ( ) - one.values ) );

}

void models::fbx_end ( fbx_records& out ) {

	const uint8_t none [ FBX_NARROW_RECORD ] = { };

	fbx_settle ( out );

	fbx_record_open one = out.open.back ( );

	out.open.pop ( );

	if ( one.filled || one.count == 0 )
		fbx_bytes_add ( out, none, FBX_NARROW_RECORD );

	if ( !out.full )
		stock::write_le32 ( out.bytes.data ( ) + one.at, static_cast < uint32_t > ( out.bytes.count ( ) ) );

}

void models::fbx_value_add ( fbx_records& out, char kind, const void* bytes, int32_t count ) {

	uint8_t size [ 4 ] = { };

	fbx_bytes_add ( out, &kind, 1 );
	out.open.back ( ).count++;

	if ( kind == 'S' || kind == 'R' ) {

		stock::write_le32 ( size, static_cast < uint32_t > ( count ) );
		fbx_bytes_add ( out, size, 4 );

	}

	if ( bytes )
		fbx_bytes_add ( out, bytes, count );

}

void models::fbx_put ( fbx_records& out, int32_t value ) {

	uint8_t bytes [ 4 ] = { };

	stock::write_le32 ( bytes, static_cast < uint32_t > ( value ) );
	fbx_value_add ( out, 'I', bytes, 4 );

}

void models::fbx_put ( fbx_records& out, int64_t value ) {

	uint8_t bytes [ 8 ] = { };

	stock::write_le64 ( bytes, static_cast < uint64_t > ( value ) );
	fbx_value_add ( out, 'L', bytes, 8 );

}

void models::fbx_put ( fbx_records& out, double value ) {

	double sound = stock::is_finite ( value ) ? value : 0.0;

	fbx_value_add ( out, 'D', &sound, 8 );

}

void models::fbx_put ( fbx_records& out, const char* value ) {

	fbx_put_letters ( out, value, static_cast < int32_t > ( stock::length ( value ) ) );

}

void models::fbx_put_letters ( fbx_records& out, const char* letters, int32_t count ) {

	fbx_value_add ( out, 'S', letters, count );

}

void models::fbx_put_raw ( fbx_records& out, const stock::list < uint8_t >& bytes ) {

	fbx_value_add ( out, 'R', bytes.data ( ), bytes.count ( ) );

}

void models::fbx_put_array ( fbx_records& out, char kind, const void* values, int32_t count, int32_t width ) {

	int64_t size = static_cast < int64_t > ( count ) * width;
	stock::list < uint8_t > packed;
	uint8_t head [ 12 ] = { };

	if ( out.full || size > FBX_RECORDS_MOST ) {

		out.full = true;

		return;

	}

	bool smaller = size >= FBX_RECORDS_PACKED && stock::deflate_zlib ( values, size, packed, stock::deflate_level::FAST ) && packed.count ( ) < size;

	stock::write_le32 ( head, static_cast < uint32_t > ( count ) );
	stock::write_le32 ( head + 4, smaller ? 1 : 0 );
	stock::write_le32 ( head + 8, static_cast < uint32_t > ( smaller ? packed.count ( ) : size ) );
	fbx_value_add ( out, kind, head, 12 );
	fbx_bytes_add ( out, smaller ? packed.data ( ) : values, smaller ? packed.count ( ) : size );

}

void models::fbx_put_list ( fbx_records& out, const stock::list < double >& values ) {

	fbx_put_array ( out, 'd', values.data ( ), values.count ( ), 8 );

}

void models::fbx_put_list ( fbx_records& out, const stock::list < float >& values ) {

	fbx_put_array ( out, 'f', values.data ( ), values.count ( ), 4 );

}

void models::fbx_put_list ( fbx_records& out, const stock::list < int32_t >& values ) {

	fbx_put_array ( out, 'i', values.data ( ), values.count ( ), 4 );

}

void models::fbx_put_list ( fbx_records& out, const stock::list < int64_t >& values ) {

	fbx_put_array ( out, 'l', values.data ( ), values.count ( ), 8 );

}

void models::fbx_say ( fbx_records& out, const char* name, int32_t value ) {

	fbx_begin ( out, name );
	fbx_put ( out, value );
	fbx_end ( out );

}

void models::fbx_say ( fbx_records& out, const char* name, double value ) {

	fbx_begin ( out, name );
	fbx_put ( out, value );
	fbx_end ( out );

}

void models::fbx_say ( fbx_records& out, const char* name, const char* value ) {

	fbx_begin ( out, name );
	fbx_put ( out, value );
	fbx_end ( out );

}

void models::fbx_say_list ( fbx_records& out, const char* name, const stock::list < double >& values ) {

	fbx_begin ( out, name );
	fbx_put_list ( out, values );
	fbx_end ( out );

}

void models::fbx_say_list ( fbx_records& out, const char* name, const stock::list < float >& values ) {

	fbx_begin ( out, name );
	fbx_put_list ( out, values );
	fbx_end ( out );

}

void models::fbx_say_list ( fbx_records& out, const char* name, const stock::list < int32_t >& values ) {

	fbx_begin ( out, name );
	fbx_put_list ( out, values );
	fbx_end ( out );

}

void models::fbx_say_list ( fbx_records& out, const char* name, const stock::list < int64_t >& values ) {

	fbx_begin ( out, name );
	fbx_put_list ( out, values );
	fbx_end ( out );

}

void models::fbx_property ( fbx_records& out, const char* name, const char* kind, const char* label, const char* flags ) {

	fbx_begin ( out, "P" );
	fbx_put ( out, name );
	fbx_put ( out, kind );
	fbx_put ( out, label );
	fbx_put ( out, flags );

}

void models::fbx_property_whole ( fbx_records& out, const char* name, const char* kind, const char* label, int32_t value ) {

	fbx_property ( out, name, kind, label, "" );
	fbx_put ( out, value );
	fbx_end ( out );

}

void models::fbx_property_time ( fbx_records& out, const char* name, int64_t value ) {

	fbx_property ( out, name, "KTime", "Time", "" );
	fbx_put ( out, value );
	fbx_end ( out );

}

void models::fbx_property_real ( fbx_records& out, const char* name, const char* kind, const char* label, const char* flags, double value ) {

	fbx_property ( out, name, kind, label, flags );
	fbx_put ( out, value );
	fbx_end ( out );

}

void models::fbx_property_vector ( fbx_records& out, const char* name, const char* kind, const char* label, const char* flags, double x, double y, double z ) {

	fbx_property ( out, name, kind, label, flags );
	fbx_put ( out, x );
	fbx_put ( out, y );
	fbx_put ( out, z );
	fbx_end ( out );

}

void models::fbx_property_text ( fbx_records& out, const char* name, const char* kind, const char* label, const char* value ) {

	fbx_property ( out, name, kind, label, "" );
	fbx_put ( out, value );
	fbx_end ( out );

}