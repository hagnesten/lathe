#include "models/dxf/tags/tags.h"
#include "stock/essentials/endian/endian.h"
#include "stock/math/scalar/scalar.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/numbers/parsing/parsing.h"
#include "stock/strings/writer/writer.h"

models::dxf_form models::dxf_form_of ( int32_t code ) {

	if ( ( code >= 10 && code <= 59 ) || ( code >= 110 && code <= 149 ) || ( code >= 210 && code <= 239 ) || ( code >= 460 && code <= 469 ) || ( code >= 1010 && code <= 1059 ) )
		return dxf_form::REAL;

	if ( ( code >= 60 && code <= 79 ) || ( code >= 170 && code <= 179 ) || ( code >= 270 && code <= 289 ) || ( code >= 370 && code <= 389 ) || ( code >= 400 && code <= 409 ) || ( code >= 1060 && code <= 1070 ) )
		return dxf_form::SHORT;

	if ( ( code >= 90 && code <= 99 ) || ( code >= 420 && code <= 429 ) || ( code >= 440 && code <= 459 ) || code == 1071 )
		return dxf_form::WHOLE;

	if ( code >= 160 && code <= 169 )
		return dxf_form::LONG;

	if ( code >= 290 && code <= 299 )
		return dxf_form::SWITCH;

	return ( code >= 310 && code <= 319 ) || code == 1004 ? dxf_form::BYTES : dxf_form::WORDS;

}

bool models::dxf_tags_read ( const uint8_t* bytes, int64_t size, dxf_document& out, stock::text& why ) {

	out = dxf_document ( );
	out.bytes = bytes;

	if ( !bytes || size <= 0 ) {

		why = stock::text ( "the file is empty" );

		return false;

	}

	if ( size > DXF_BINARY_HEAD && stock::bytes_equal ( bytes, DXF_BINARY_MARK, DXF_BINARY_HEAD ) )
		return dxf_binary_read ( bytes, size, out, why );

	return dxf_words_read ( bytes, size, out, why );

}

bool models::dxf_words_read ( const uint8_t* bytes, int64_t size, dxf_document& out, stock::text& why ) {

	const char* letters = reinterpret_cast < const char* > ( bytes );
	int64_t at = size >= 3 && bytes [ 0 ] == 0xEF && bytes [ 1 ] == 0xBB && bytes [ 2 ] == 0xBF ? 3 : 0;
	int32_t line = 1;

	while ( at < size ) {

		dxf_tag made;
		int64_t from [ 2 ] = { 0, 0 };
		int64_t end [ 2 ] = { 0, 0 };

		for ( int32_t k = 0; k < 2; k++ ) {

			from [ k ] = at;

			while ( at < size && letters [ at ] != '\n' && letters [ at ] != '\r' )
				at++;

			end [ k ] = at;

			if ( at < size )
				at += letters [ at ] == '\r' && at + 1 < size && letters [ at + 1 ] == '\n' ? 2 : 1;

			while ( from [ k ] < end [ k ] && ( letters [ from [ k ] ] == ' ' || letters [ from [ k ] ] == '\t' ) )
				from [ k ]++;

			while ( end [ k ] > from [ k ] && ( letters [ end [ k ] - 1 ] == ' ' || letters [ end [ k ] - 1 ] == '\t' ) )
				end [ k ]--;

		}

		if ( from [ 0 ] == end [ 0 ] && at >= size )
			break;

		stock::scanned read = stock::scan_number ( letters + from [ 0 ], static_cast < int32_t > ( end [ 0 ] - from [ 0 ] ), made.code );

		if ( !read.fine || read.used != end [ 0 ] - from [ 0 ] ) {

			why = out.tags.empty ( ) ? stock::text ( "the file is not a DXF file" ) : stock::writer ( ).add ( "line " ).number ( line ).add ( ": a group code is not a number" ).take ( );

			return false;

		}

		made.from = static_cast < int32_t > ( from [ 1 ] );
		made.size = static_cast < int32_t > ( end [ 1 ] - from [ 1 ] );
		line += 2;

		if ( made.code != 999 )
			out.tags.push ( made );

		if ( dxf_is ( out, out.tags.count ( ) - 1, 0, "EOF" ) )
			break;

	}

	return true;

}

bool models::dxf_binary_read ( const uint8_t* bytes, int64_t size, dxf_document& out, stock::text& why ) {

	int64_t at = DXF_BINARY_HEAD;
	bool early = at + 1 < size && bytes [ at + 1 ] != 0;

	out.binary = true;

	while ( at < size ) {

		dxf_tag made;

		if ( early && bytes [ at ] != 255 ) {

			made.code = bytes [ at++ ];

		} else {

			at += early ? 1 : 0;

			if ( at + 2 > size )
				break;

			made.code = stock::read_le16 ( bytes + at );
			at += 2;

		}

		made.form = dxf_form_of ( made.code );

		int64_t length = made.form == dxf_form::REAL || made.form == dxf_form::LONG ? 8 : made.form == dxf_form::WHOLE ? 4 : made.form == dxf_form::SHORT ? 2 : 1;

		if ( made.form == dxf_form::SWITCH && early )
			length = 2;

		if ( made.form == dxf_form::BYTES ) {

			length = at < size ? bytes [ at ] : 0;
			at++;

		} else if ( made.form == dxf_form::WORDS ) {

			length = 0;

			while ( at + length < size && bytes [ at + length ] != 0 )
				length++;

		}

		if ( at + length > size ) {

			why = stock::text ( "the file is cut short" );

			return false;

		}

		made.from = static_cast < int32_t > ( at );
		made.size = static_cast < int32_t > ( length );
		at += length + ( made.form == dxf_form::WORDS ? 1 : 0 );

		if ( made.code != 999 )
			out.tags.push ( made );

		if ( dxf_is ( out, out.tags.count ( ) - 1, 0, "EOF" ) )
			break;

	}

	return true;

}

bool models::dxf_is ( const dxf_document& from, int32_t tag, int32_t code, const char* words ) {

	if ( tag < 0 || tag >= from.tags.count ( ) || from.tags [ tag ].code != code || from.tags [ tag ].form != dxf_form::WORDS )
		return false;

	int32_t length = stock::length ( words );

	return from.tags [ tag ].size == length && stock::bytes_equal ( from.bytes + from.tags [ tag ].from, words, length );

}

stock::text models::dxf_words ( const dxf_document& from, int32_t tag ) {

	return stock::text ( reinterpret_cast < const char* > ( from.bytes + from.tags [ tag ].from ), from.tags [ tag ].size );

}

double models::dxf_real ( const dxf_document& from, int32_t tag ) {

	const dxf_tag& one = from.tags [ tag ];
	double value = 0.0;

	if ( from.binary && one.form == dxf_form::REAL )
		stock::bytes_copy ( &value, from.bytes + one.from, 8 );
	else if ( from.binary )
		return dxf_whole ( from, tag );
	else
		stock::scan_real ( reinterpret_cast < const char* > ( from.bytes + one.from ), one.size, value );

	return stock::is_finite ( value ) && stock::abs ( value ) < 1.0e18 ? value : 0.0;

}

int32_t models::dxf_whole ( const dxf_document& from, int32_t tag ) {

	const dxf_tag& one = from.tags [ tag ];
	const uint8_t* at = from.bytes + one.from;
	int32_t value = 0;

	if ( !from.binary ) {

		stock::scan_number ( reinterpret_cast < const char* > ( at ), one.size, value );

		return value;

	}

	if ( one.form == dxf_form::SHORT )
		return static_cast < int16_t > ( stock::read_le16 ( at ) );

	return one.form == dxf_form::WHOLE || one.form == dxf_form::LONG ? static_cast < int32_t > ( stock::read_le32 ( at ) ) : one.form == dxf_form::SWITCH ? at [ 0 ] : 0;

}