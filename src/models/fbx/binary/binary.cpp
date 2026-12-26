#include "models/fbx/binary/binary.h"
#include "stock/codecs/inflate/inflate.h"
#include "stock/essentials/endian/endian.h"
#include "stock/math/scalar/scalar.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/writer/writer.h"

bool models::fbx_binary_is ( const uint8_t* bytes, int64_t size ) {

	return bytes && size >= FBX_BINARY_HEAD && stock::bytes_equal ( bytes, "Kaydara FBX Binary  ", FBX_BINARY_MAGIC );

}

bool models::fbx_binary_fail ( int64_t at, const char* what, stock::text& why ) {

	why = stock::writer ( ).add ( "at byte " ).number ( at ).add ( ": " ).add ( what ).take ( );

	return false;

}

bool models::fbx_binary_read ( const uint8_t* bytes, int64_t size, fbx_document& out, stock::text& why ) {

	fbx_binary_run run;

	fbx_document_start ( out );
	out.binary = true;

	if ( !fbx_binary_is ( bytes, size ) ) {

		why = stock::text ( "the file is not binary FBX" );

		return false;

	}

	out.version = static_cast < int32_t > ( stock::read_le32 ( bytes + 23 ) );

	if ( out.version < FBX_VERSION_LEAST || out.version > FBX_VERSION_MOST ) {

		why = stock::writer ( ).add ( "the file is FBX version " ).number ( out.version ).add ( "; Lathe reads versions " ).number ( FBX_VERSION_LEAST ).add ( " to " ).number ( FBX_VERSION_MOST ).take ( );

		return false;

	}

	run.bytes = bytes;
	run.size = size;
	run.wide = out.version >= FBX_WIDE_VERSION;
	run.out = &out;

	return fbx_binary_list ( run, FBX_BINARY_HEAD, size, 0, 0, true, why );

}

bool models::fbx_binary_list ( fbx_binary_run& run, int64_t at, int64_t end, int32_t parent, int32_t depth, bool top, stock::text& why ) {

	int64_t head = run.wide ? FBX_WIDE_RECORD : FBX_NARROW_RECORD;

	while ( at < end ) {

		if ( end - at < head )
			return top ? true : fbx_binary_fail ( at, "a record is cut short", why );

		const uint8_t* here = run.bytes + at;
		uint64_t finish = run.wide ? stock::read_le64 ( here ) : stock::read_le32 ( here );
		uint64_t count = run.wide ? stock::read_le64 ( here + 8 ) : stock::read_le32 ( here + 4 );
		uint64_t length = run.wide ? stock::read_le64 ( here + 16 ) : stock::read_le32 ( here + 8 );
		int32_t name_size = here [ head - 1 ];

		if ( finish == 0 )
			return true;

		int64_t values = at + head + name_size;

		if ( finish > static_cast < uint64_t > ( end ) || length > static_cast < uint64_t > ( end ) || values + static_cast < int64_t > ( length ) > static_cast < int64_t > ( finish ) )
			return fbx_binary_fail ( at, "a record claims more bytes than the file gives it", why );

		if ( count > length )
			return fbx_binary_fail ( at, "a record claims more values than its bytes hold", why );

		int32_t element = -1;

		if ( !fbx_element_add ( *run.out, parent, reinterpret_cast < const char* > ( here + head ), name_size, element ) )
			return fbx_binary_fail ( at, "the file has more records than Lathe takes", why );

		int64_t cursor = values;
		int64_t values_end = values + static_cast < int64_t > ( length );

		for ( uint64_t k = 0; k < count; k++ )
			if ( !fbx_binary_value ( run, element, cursor, values_end, why ) )
				return false;

		if ( cursor != values_end )
			return fbx_binary_fail ( at, "a record's values do not fill the bytes it claims", why );

		if ( cursor < static_cast < int64_t > ( finish ) ) {

			if ( depth + 1 > FBX_DEPTH_MOST )
				return fbx_binary_fail ( at, "records nest too deep", why );

			if ( !fbx_binary_list ( run, cursor, static_cast < int64_t > ( finish ), element, depth + 1, false, why ) )
				return false;

		}

		at = static_cast < int64_t > ( finish );

	}

	return true;

}

bool models::fbx_binary_value ( fbx_binary_run& run, int32_t element, int64_t& at, int64_t end, stock::text& why ) {

	if ( at >= end )
		return fbx_binary_fail ( at, "a value runs past its record", why );

	char kind = static_cast < char > ( run.bytes [ at ] );
	const uint8_t* here = run.bytes + at + 1;
	int64_t left = end - at - 1;
	fbx_value one;

	if ( kind == 'f' || kind == 'd' || kind == 'l' || kind == 'i' || kind == 'b' || kind == 'c' ) {

		at++;

		return fbx_binary_array ( run, element, kind, at, end, why );

	}

	int64_t used = kind == 'C' || kind == 'B' || kind == 'Z' ? 1 : kind == 'Y' ? 2 : kind == 'I' || kind == 'F' || kind == 'S' || kind == 'R' ? 4 : kind == 'L' || kind == 'D' ? 8 : -1;

	if ( used < 0 )
		return fbx_binary_fail ( at, "a value has a type Lathe does not know", why );

	if ( left < used )
		return fbx_binary_fail ( at, "a value runs past its record", why );

	if ( kind == 'C' && run.out->version < FBX_VERSION_NUMBERED ) {

		one.kind = fbx_kind::TEXT;
		one.count = 1;

		if ( !fbx_letters_add ( *run.out, here, 1, one.from ) )
			return fbx_binary_fail ( at, "the file holds more text than Lathe takes", why );

	} else if ( kind == 'C' || kind == 'B' || kind == 'Z' ) {

		one.kind = fbx_kind::WHOLE;
		one.whole = kind == 'Z' ? static_cast < int8_t > ( here [ 0 ] ) : here [ 0 ];

	} else if ( kind == 'Y' ) {

		one.kind = fbx_kind::WHOLE;
		one.whole = static_cast < int16_t > ( stock::read_le16 ( here ) );

	} else if ( kind == 'I' ) {

		one.kind = fbx_kind::WHOLE;
		one.whole = static_cast < int32_t > ( stock::read_le32 ( here ) );

	} else if ( kind == 'L' ) {

		one.kind = fbx_kind::WHOLE;
		one.whole = static_cast < int64_t > ( stock::read_le64 ( here ) );

	} else if ( kind == 'F' ) {

		one.kind = fbx_kind::REAL;
		one.real = static_cast < double > ( stock::float_from_bits ( stock::read_le32 ( here ) ) );

	} else if ( kind == 'D' ) {

		one.kind = fbx_kind::REAL;
		one.real = stock::double_from_bits ( stock::read_le64 ( here ) );

	} else {

		int64_t size = stock::read_le32 ( here );

		if ( left - 4 < size )
			return fbx_binary_fail ( at, "a text or byte value runs past its record", why );

		one.kind = kind == 'S' ? fbx_kind::TEXT : fbx_kind::BYTES;
		one.count = static_cast < int32_t > ( size );

		if ( !fbx_letters_add ( *run.out, here + 4, size, one.from ) )
			return fbx_binary_fail ( at, "the file holds more text than Lathe takes", why );

		used += size;

	}

	at += 1 + used;
	fbx_value_add ( *run.out, element, one );

	return true;

}

bool models::fbx_binary_array ( fbx_binary_run& run, int32_t element, char kind, int64_t& at, int64_t end, stock::text& why ) {

	if ( end - at < 12 )
		return fbx_binary_fail ( at, "an array's header is cut short", why );

	int64_t count = stock::read_le32 ( run.bytes + at );
	uint32_t encoding = stock::read_le32 ( run.bytes + at + 4 );
	int64_t packed = stock::read_le32 ( run.bytes + at + 8 );
	int64_t width = kind == 'd' || kind == 'l' ? 8 : kind == 'b' || kind == 'c' ? 1 : 4;
	int64_t raw = count * width;
	bool reals = kind == 'f' || kind == 'd';
	fbx_document& out = *run.out;
	int64_t pool = reals ? out.reals.count ( ) : out.wholes.count ( );

	if ( packed > end - at - 12 )
		return fbx_binary_fail ( at, "an array claims more bytes than its record holds", why );

	if ( raw > FBX_FILE_MOST || pool + count > FBX_POOL_MOST )
		return fbx_binary_fail ( at, "an array is larger than Lathe takes", why );

	const uint8_t* data = run.bytes + at + 12;

	if ( encoding == 0 ) {

		if ( packed != raw )
			return fbx_binary_fail ( at, "an array's byte length does not match its values", why );

	} else if ( encoding == 1 ) {

		stock::inflate_error failed = stock::inflate_zlib ( data, packed, run.unpacked, raw );

		if ( failed != stock::inflate_error::NONE ) {

			why = stock::writer ( ).add ( "at byte " ).number ( at ).add ( ": an array's packed values cannot be unpacked (" ).add ( stock::inflate_error_name ( failed ) ).add ( ")" ).take ( );

			return false;

		}

		if ( run.unpacked.count ( ) != raw )
			return fbx_binary_fail ( at, "an array unpacks to fewer bytes than its values need", why );

		data = run.unpacked.data ( );

	} else {

		return fbx_binary_fail ( at, "an array has an encoding Lathe does not know", why );

	}

	fbx_value one;
	int32_t amount = static_cast < int32_t > ( count );

	one.kind = reals ? fbx_kind::REALS : fbx_kind::WHOLES;
	one.from = static_cast < int32_t > ( pool );
	one.count = amount;

	if ( reals )
		out.reals.reserve ( out.reals.count ( ) + amount );
	else
		out.wholes.reserve ( out.wholes.count ( ) + amount );

	for ( int32_t i = 0; i < amount; i++ ) {

		const uint8_t* item = data + i * width;

		if ( kind == 'f' )
			out.reals.push ( static_cast < double > ( stock::float_from_bits ( stock::read_le32 ( item ) ) ) );
		else if ( kind == 'd' )
			out.reals.push ( stock::double_from_bits ( stock::read_le64 ( item ) ) );
		else if ( kind == 'l' )
			out.wholes.push ( static_cast < int64_t > ( stock::read_le64 ( item ) ) );
		else if ( kind == 'i' )
			out.wholes.push ( static_cast < int32_t > ( stock::read_le32 ( item ) ) );
		else
			out.wholes.push ( item [ 0 ] );

	}

	at += 12 + packed;
	fbx_value_add ( out, element, one );

	return true;

}