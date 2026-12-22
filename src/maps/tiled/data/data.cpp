#include "maps/tiled/data/data.h"
#include "maps/map/map.h"
#include "stock/codecs/base64/base64.h"
#include "stock/codecs/inflate/inflate.h"
#include "stock/codecs/zstd/unpacking/unpacking.h"
#include "stock/essentials/endian/endian.h"
#include "stock/strings/writer/writer.h"

bool maps::data_blank ( char letter ) {

	return letter == ' ' || letter == '\t' || letter == '\n' || letter == '\r';

}

bool maps::data_csv ( const char* letters, int32_t size, int64_t count, stock::list < uint32_t >& out, stock::text& why ) {

	int32_t at = 0;

	out.clear ( );

	while ( at < size ) {

		while ( at < size && ( data_blank ( letters [ at ] ) || letters [ at ] == ',' ) )
			at++;

		if ( at >= size )
			break;

		uint64_t value = 0;
		int32_t digits = 0;

		while ( at < size && letters [ at ] >= '0' && letters [ at ] <= '9' && digits < 11 ) {

			value = value * 10 + static_cast < uint64_t > ( letters [ at ] - '0' );
			at++;
			digits++;

		}

		if ( digits == 0 || value > 0xFFFFFFFFull || ( at < size && !data_blank ( letters [ at ] ) && letters [ at ] != ',' ) )
			return map_fail ( "a tile layer's CSV holds something that is not a tile number", why );

		if ( out.count ( ) >= count )
			return map_fail ( "a tile layer's CSV holds more tiles than the layer has cells", why );

		out.push ( static_cast < uint32_t > ( value ) );

	}

	if ( out.count ( ) != count ) {

		why = stock::text ( stock::writer ( ).add ( "a tile layer's CSV holds " ).number ( out.count ( ) ).add ( " tiles for " ).number ( count ).add ( " cells" ).get ( ) );

		return false;

	}

	return true;

}

bool maps::data_base64 ( const char* letters, int32_t size, const char* compression, int64_t count, stock::list < uint32_t >& out, stock::text& why ) {

	stock::list < char > packed;
	stock::list < uint8_t > bytes;
	stock::list < uint8_t > opened;
	stock::text squeeze ( compression ? compression : "" );

	for ( int32_t i = 0; i < size; i++ )
		if ( !data_blank ( letters [ i ] ) )
			packed.push ( letters [ i ] );

	if ( !stock::base64_read ( packed.data ( ), packed.count ( ), bytes ) && !stock::base64_read ( packed.data ( ), packed.count ( ), bytes, stock::base64_form::STANDARD_BARE ) )
		return map_fail ( "a tile layer's base64 does not decode", why );

	if ( squeeze.empty ( ) )
		return data_bytes ( bytes, count, out, why );

	if ( squeeze == "zstd" )
		return stock::zstd_unpack ( bytes.data ( ), bytes.count ( ), count * 4, opened ) ? data_bytes ( opened, count, out, why ) : map_fail ( "a tile layer's zstd data is damaged or larger than the layer", why );

	if ( !( squeeze == "zlib" ) && !( squeeze == "gzip" ) ) {

		why = stock::text ( stock::writer ( ).add ( "a tile layer is compressed with " ).add ( squeeze ).add ( ", which Lathe does not know" ).get ( ) );

		return false;

	}

	stock::inflate_error failed = squeeze == "zlib" ? stock::inflate_zlib ( bytes.data ( ), bytes.count ( ), opened, count * 4 ) : stock::inflate_gzip ( bytes.data ( ), bytes.count ( ), opened, count * 4 );

	if ( failed != stock::inflate_error::NONE ) {

		why = stock::text ( stock::writer ( ).add ( "a tile layer's " ).add ( squeeze ).add ( " data does not inflate: " ).add ( stock::inflate_error_name ( failed ) ).get ( ) );

		return false;

	}

	return data_bytes ( opened, count, out, why );

}

bool maps::data_bytes ( const stock::list < uint8_t >& bytes, int64_t count, stock::list < uint32_t >& out, stock::text& why ) {

	out.clear ( );

	if ( bytes.count ( ) != count * 4 ) {

		why = stock::text ( stock::writer ( ).add ( "a tile layer's data holds " ).number ( bytes.count ( ) ).add ( " bytes for " ).number ( count ).add ( " cells of 4 bytes" ).get ( ) );

		return false;

	}

	for ( int64_t i = 0; i < count; i++ )
		out.push ( stock::read_le32 ( bytes.data ( ) + i * 4 ) );

	return true;

}