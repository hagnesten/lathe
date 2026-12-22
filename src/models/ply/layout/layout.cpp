#include "models/ply/layout/layout.h"
#include "stock/essentials/endian/endian.h"
#include "stock/math/scalar/scalar.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/numbers/parsing/parsing.h"
#include "stock/strings/writer/writer.h"

const models::ply_type models::ply_types [ PLY_TYPES ] = {

	{ "char", "int8", 1, false, true },
	{ "uchar", "uint8", 1, false, false },
	{ "short", "int16", 2, false, true },
	{ "ushort", "uint16", 2, false, false },
	{ "int", "int32", 4, false, true },
	{ "uint", "uint32", 4, false, false },
	{ "float", "float32", 4, true, true },
	{ "double", "float64", 8, true, true }

};

bool models::ply_is ( const uint8_t* bytes, int64_t size ) {

	return bytes && size >= 4 && stock::bytes_equal ( bytes, "ply", 3 ) && ( bytes [ 3 ] == '\n' || bytes [ 3 ] == '\r' || bytes [ 3 ] == ' ' );

}

bool models::ply_line ( ply_file& file, stock::text& out ) {

	int64_t from = file.at;

	while ( file.at < file.size && file.at - from <= PLY_LINE_MOST && file.bytes [ file.at ] != '\n' && file.bytes [ file.at ] != '\r' )
		file.at++;

	if ( file.at >= file.size || file.at - from > PLY_LINE_MOST )
		return false;

	out = stock::text ( reinterpret_cast < const char* > ( file.bytes + from ), static_cast < int32_t > ( file.at - from ) );

	bool returned = file.bytes [ file.at ] == '\r';

	file.at++;

	if ( returned && file.at < file.size && file.bytes [ file.at ] == '\n' )
		file.at++;

	return true;

}

stock::text models::ply_part ( const stock::text& line, int32_t& at ) {

	while ( at < line.size ( ) && ( line [ at ] == ' ' || line [ at ] == '\t' ) )
		at++;

	int32_t from = at;

	while ( at < line.size ( ) && line [ at ] != ' ' && line [ at ] != '\t' )
		at++;

	return line.part ( from, at - from );

}

int32_t models::ply_type_named ( const stock::text& name ) {

	for ( int32_t i = 0; i < PLY_TYPES; i++ )
		if ( name == ply_types [ i ].name || name == ply_types [ i ].other )
			return i;

	return -1;

}

int32_t models::ply_find ( const ply_element& one, const char* name ) {

	for ( int32_t i = 0; i < one.properties.count ( ); i++ )
		if ( one.properties [ i ].name == name )
			return i;

	return -1;

}

bool models::ply_open ( ply_file& file, const uint8_t* bytes, int64_t size, stock::text& why ) {

	stock::text line;
	bool formed = false;

	file = ply_file ( );
	file.bytes = bytes;
	file.size = size;

	if ( !ply_is ( bytes, size ) || !ply_line ( file, line ) ) {

		why = stock::text ( "it is not a PLY file" );

		return false;

	}

	for ( int32_t number = 2; number < PLY_LINES_MOST; number++ ) {

		int32_t at = 0;
		bool fine = ply_line ( file, line );
		stock::text word = ply_part ( line, at );

		if ( fine && word == "end_header" ) {

			if ( formed )
				return true;

			fine = false;

		} else if ( fine && word == "format" ) {

			stock::text form = ply_part ( line, at );

			formed = form == "ascii" || form == "binary_little_endian" || form == "binary_big_endian";
			file.form = form == "ascii" ? ply_form::TEXT : form == "binary_little_endian" ? ply_form::LITTLE : ply_form::BIG;
			fine = formed;

		} else if ( fine && word == "comment" ) {

			file.comments.push ( line.part ( at, line.size ( ) - at ) );

		} else if ( fine && word == "element" ) {

			ply_element one;

			one.name = ply_part ( line, at );

			stock::text count = ply_part ( line, at );

			fine = !one.name.empty ( ) && !count.empty ( ) && stock::scan_number ( count.get ( ), count.size ( ), one.count ).used == count.size ( ) && one.count >= 0;
			file.elements.push ( stock::move ( one ) );

		} else if ( fine && word == "property" && !file.elements.empty ( ) ) {

			ply_property one;
			stock::text type = ply_part ( line, at );

			if ( type == "list" ) {

				one.counted = ply_type_named ( ply_part ( line, at ) );
				fine = one.counted >= 0 && !ply_types [ one.counted ].real;
				type = ply_part ( line, at );

			}

			one.type = ply_type_named ( type );
			one.name = ply_part ( line, at );
			fine = fine && one.type >= 0 && !one.name.empty ( );

			if ( fine ) {

				ply_element& into = file.elements.back ( );

				into.least += file.form == ply_form::TEXT ? 1 : ply_types [ one.counted >= 0 ? one.counted : one.type ].size;
				into.properties.push ( stock::move ( one ) );

			}

		} else if ( fine && word != "obj_info" && !word.empty ( ) ) {

			fine = false;

		}

		if ( !fine ) {

			why = stock::writer ( ).add ( "line " ).number ( number ).add ( " of the PLY header does not read" ).take ( );

			return false;

		}

	}

	why = stock::text ( "the PLY header does not end" );

	return false;

}

double models::ply_most ( int32_t type ) {

	const ply_type& one = ply_types [ type ];

	if ( one.real )
		return 1.0;

	return static_cast < double > ( ( 1ll << ( one.size * 8 - ( one.below ? 1 : 0 ) ) ) - 1 );

}

bool models::ply_value ( ply_file& file, int32_t type, double& out ) {

	const ply_type& one = ply_types [ type ];

	if ( file.form == ply_form::TEXT ) {

		while ( file.at < file.size && file.bytes [ file.at ] <= ' ' )
			file.at++;

		int64_t from = file.at;

		while ( file.at < file.size && file.bytes [ file.at ] > ' ' )
			file.at++;

		int64_t length = file.at - from;

		return length > 0 && length <= PLY_WORD_MOST && stock::scan_real ( reinterpret_cast < const char* > ( file.bytes + from ), static_cast < int32_t > ( length ), out ).used == length && stock::is_finite ( out );

	}

	if ( file.size - file.at < one.size )
		return false;

	const uint8_t* at = file.bytes + file.at;
	bool big = file.form == ply_form::BIG;

	file.at += one.size;

	if ( one.size == 8 ) {

		uint64_t bits = big ? stock::read_be64 ( at ) : stock::read_le64 ( at );

		stock::bytes_copy ( &out, &bits, 8 );

		return stock::is_finite ( out );

	}

	uint32_t bits = one.size == 1 ? at [ 0 ] : one.size == 2 ? ( big ? stock::read_be16 ( at ) : stock::read_le16 ( at ) ) : big ? stock::read_be32 ( at ) : stock::read_le32 ( at );

	if ( one.real ) {

		float value = 0.0f;

		stock::bytes_copy ( &value, &bits, 4 );
		out = static_cast < double > ( value );

		return stock::is_finite ( value );

	}

	int32_t unused = 32 - one.size * 8;

	out = one.below ? static_cast < double > ( static_cast < int32_t > ( bits << unused ) >> unused ) : static_cast < double > ( bits );

	return true;

}

bool models::ply_whole ( ply_file& file, int32_t type, int64_t& out ) {

	double value = 0.0;

	if ( !ply_value ( file, type, value ) || value < -4294967296.0 || value > 4294967296.0 )
		return false;

	out = static_cast < int64_t > ( value );

	return static_cast < double > ( out ) == value;

}

bool models::ply_skip ( ply_file& file, const ply_element& one ) {

	double value = 0.0;

	if ( one.properties.empty ( ) )
		return true;

	for ( int64_t i = 0; i < one.count; i++ )
		for ( const ply_property& property : one.properties ) {

			int64_t many = 1;

			if ( property.counted >= 0 && ( !ply_whole ( file, property.counted, many ) || many < 0 ) )
				return false;

			for ( int64_t k = 0; k < many; k++ )
				if ( !ply_value ( file, property.type, value ) )
					return false;

		}

	return true;

}