#include "stock/formats/zip/zip.h"
#include "stock/codecs/crc/crc.h"
#include "stock/codecs/inflate/inflate.h"
#include "stock/essentials/basics/basics.h"
#include "stock/essentials/endian/endian.h"

bool stock::zip_is ( const uint8_t* bytes, int64_t size ) {

	return bytes && size >= ZIP_END_BYTES && ( read_le32 ( bytes ) == ZIP_LOCAL || read_le32 ( bytes ) == ZIP_END );

}

bool stock::zip_open ( const uint8_t* bytes, int64_t size, list < zip_entry >& out ) {

	out.clear ( );

	if ( !zip_is ( bytes, size ) )
		return false;

	int64_t end = size - ZIP_END_BYTES;
	int64_t least = max < int64_t > ( end - ZIP_WORDS_MOST, 0 );

	while ( end >= least && read_le32 ( bytes + end ) != ZIP_END )
		end--;

	if ( end < least )
		return false;

	int32_t count = read_le16 ( bytes + end + 10 );
	int64_t at = read_le32 ( bytes + end + 16 );

	for ( int32_t i = 0; i < count; i++ ) {

		if ( at > end - ZIP_LISTED_BYTES || read_le32 ( bytes + at ) != ZIP_LISTED )
			return false;

		zip_entry one;
		int64_t name = read_le16 ( bytes + at + 28 );
		int64_t after = at + ZIP_LISTED_BYTES + name + read_le16 ( bytes + at + 30 ) + read_le16 ( bytes + at + 32 );

		if ( after > end )
			return false;

		one.locked = ( read_le16 ( bytes + at + 8 ) & 1 ) != 0;
		one.how = read_le16 ( bytes + at + 10 );
		one.check = read_le32 ( bytes + at + 16 );
		one.packed = read_le32 ( bytes + at + 20 );
		one.size = read_le32 ( bytes + at + 24 );
		one.at = read_le32 ( bytes + at + 42 );
		one.name = text ( reinterpret_cast < const char* > ( bytes + at + ZIP_LISTED_BYTES ), static_cast < int32_t > ( name ) );
		out.push ( move ( one ) );
		at = after;

	}

	return true;

}

const stock::zip_entry* stock::zip_find ( const list < zip_entry >& entries, const char* name ) {

	for ( const zip_entry& one : entries )
		if ( one.name == name )
			return &one;

	return nullptr;

}

bool stock::zip_take ( const uint8_t* bytes, int64_t size, const zip_entry& one, int64_t most, list < uint8_t >& out ) {

	out.clear ( );

	if ( one.locked || one.size > most || one.at > size - ZIP_LOCAL_BYTES || read_le32 ( bytes + one.at ) != ZIP_LOCAL )
		return false;

	int64_t start = one.at + ZIP_LOCAL_BYTES + read_le16 ( bytes + one.at + 26 ) + read_le16 ( bytes + one.at + 28 );

	if ( start > size || one.packed > size - start )
		return false;

	if ( one.how == ZIP_KEPT && one.packed == one.size )
		out.add ( bytes + start, static_cast < int32_t > ( one.size ) );
	else if ( one.how != ZIP_DEFLATED || inflate ( bytes + start, one.packed, out, one.size ) != inflate_error::NONE )
		return false;

	return out.count ( ) == one.size && crc32 ( out.data ( ), out.count ( ) ) == one.check;

}