#include "models/lands/measures/measures.h"
#include "image/picture/picture.h"
#include "image/png/png.h"
#include "stock/essentials/basics/basics.h"
#include "stock/essentials/endian/endian.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/trigonometry/trigonometry.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/numbers/parsing/parsing.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

models::measure_kind models::measures_kind ( const stock::text& path ) {

	const char* endings [ MEASURES_ENDINGS ] = { "r8", "r16", "r32", "raw", "hgt", "asc" };
	stock::text ending = stock::path_extension ( path );

	for ( int32_t i = 0; i < MEASURES_ENDINGS; i++ )
		if ( stock::equal_folded ( ending.get ( ), endings [ i ] ) )
			return static_cast < measure_kind > ( i + 1 );

	return measure_kind::NONE;

}

bool models::measures_read ( const stock::text& path, const stock::list < uint8_t >& bytes, land_survey& out, stock::text& why ) {

	measure_kind kind = measures_kind ( path );
	stock::list < float > heights;
	stock::list < uint8_t > clear;
	int32_t sides [ 2 ] = { };
	int32_t deep = 0;

	if ( kind == measure_kind::GRID ) {

		if ( !measures_grid ( bytes, heights, clear, out, sides, why ) )
			return false;

	} else {

		if ( !measures_sides ( stock::path_stem ( path ), kind, bytes.count ( ), sides, deep ) ) {

			why = stock::writer ( ).add ( "a file of " ).number ( bytes.count ( ) ).add ( " bytes is no square of heights; write its size into its name, as in hills_1025x513" ).add ( stock::path_extension ( path ).empty ( ) ? "" : "." ).add ( stock::path_extension ( path ) ).take ( );

			return false;

		}

	}

	if ( sides [ 0 ] < 2 || sides [ 1 ] < 2 || sides [ 0 ] > SURVEY_CELLS_MOST + 1 || sides [ 1 ] > SURVEY_CELLS_MOST + 1 ) {

		why = stock::writer ( ).add ( "ground is 2 to " ).number ( SURVEY_CELLS_MOST + 1 ).add ( " heights each way, and this file has " ).number ( sides [ 0 ] ).add ( " by " ).number ( sides [ 1 ] ).take ( );

		return false;

	}

	int32_t count = sides [ 0 ] * sides [ 1 ];
	bool survey = kind == measure_kind::SURVEY;
	bool swapped = deep == 2 && ( survey || measures_swapped ( bytes, sides [ 0 ] ) );

	if ( kind != measure_kind::GRID )
		heights.reserve ( count );

	for ( int32_t i = 0; kind != measure_kind::GRID && i < count; i++ ) {

		const uint8_t* at = bytes.data ( ) + static_cast < int64_t > ( i ) * deep;

		if ( deep == 1 ) {

			heights.push ( static_cast < float > ( at [ 0 ] ) / 255.0f );

		} else if ( deep == 2 ) {

			uint16_t raw = swapped ? stock::read_be16 ( at ) : stock::read_le16 ( at );

			heights.push ( survey ? static_cast < float > ( static_cast < int16_t > ( raw ) ) : static_cast < float > ( raw ) / 65535.0f );

		} else {

			uint32_t raw = stock::read_le32 ( at );
			float height;

			stock::bytes_copy ( &height, &raw, 4 );
			heights.push ( height );

		}

		if ( survey )
			clear.push ( heights [ i ] == static_cast < float > ( MEASURES_VOID ) ? 1 : 0 );
		else if ( deep == 4 )
			clear.push ( stock::is_finite ( heights [ i ] ) ? 0 : 1 );

	}

	if ( ( survey || deep == 4 || kind == measure_kind::GRID ) && !measures_level ( heights, clear, survey || kind == measure_kind::GRID, out ) ) {

		why = stock::text ( "it holds no height at all" );

		return false;

	}

	if ( survey )
		measures_cells ( stock::path_stem ( path ), out, sides );

	surveys_take ( out, sides, heights, clear );

	return true;

}

bool models::measures_sides ( const stock::text& name, measure_kind kind, int64_t size, int32_t ( &sides ) [ 2 ], int32_t& deep ) {

	int32_t from = kind == measure_kind::PLAIN ? 1 : kind == measure_kind::SMALL ? 1 : kind == measure_kind::REAL ? 4 : 2;
	int32_t to = kind == measure_kind::PLAIN ? 4 : from;

	for ( int32_t x = 1; x < name.size ( ) - 1; x++ ) {

		int32_t start = x;

		if ( name [ x ] != 'x' && name [ x ] != 'X' )
			continue;

		while ( start > 0 && name [ start - 1 ] >= '0' && name [ start - 1 ] <= '9' )
			start--;

		if ( !stock::scan_number ( name.get ( ) + start, x - start, sides [ 0 ] ).fine || !stock::scan_number ( name.get ( ) + x + 1, name.size ( ) - x - 1, sides [ 1 ] ).fine )
			continue;

		for ( deep = from; deep <= to; deep *= 2 )
			if ( static_cast < int64_t > ( sides [ 0 ] ) * sides [ 1 ] * deep == size )
				return true;

	}

	for ( deep = from; deep <= to; deep *= 2 ) {

		int64_t side = static_cast < int64_t > ( stock::sqrt ( static_cast < double > ( size / deep ) ) + 0.5 );

		if ( side * side * deep != size || side > LATHE_INT32_MOST )
			continue;

		sides [ 0 ] = sides [ 1 ] = static_cast < int32_t > ( side );

		return true;

	}

	return false;

}

void models::measures_cells ( const stock::text& name, land_survey& out, const int32_t ( &sides ) [ 2 ] ) {

	int32_t north = 0;
	bool told = name.size ( ) >= 3 && ( name [ 0 ] == 'N' || name [ 0 ] == 'n' || name [ 0 ] == 'S' || name [ 0 ] == 's' ) && stock::scan_number ( name.get ( ) + 1, 2, north ).fine;
	float turn = told ? ( static_cast < float > ( north ) + ( name [ 0 ] == 'S' || name [ 0 ] == 's' ? -0.5f : 0.5f ) ) * stock::radians_per_degree_float : 0.0f;

	out.cell [ 0 ] = MEASURES_DEGREE * stock::cos ( turn ) / static_cast < float > ( sides [ 0 ] - 1 );
	out.cell [ 1 ] = MEASURES_DEGREE / static_cast < float > ( sides [ 1 ] - 1 );

}

bool models::measures_swapped ( const stock::list < uint8_t >& bytes, int32_t across ) {

	int64_t steps [ 2 ] = { };
	int32_t count = bytes.count ( ) / 2;

	for ( int32_t i = 1; i < count; i++ ) {

		const uint8_t* at = bytes.data ( ) + static_cast < int64_t > ( i ) * 2;

		if ( i % across == 0 )
			continue;

		steps [ 0 ] += stock::abs ( static_cast < int32_t > ( stock::read_le16 ( at ) ) - stock::read_le16 ( at - 2 ) );
		steps [ 1 ] += stock::abs ( static_cast < int32_t > ( stock::read_be16 ( at ) ) - stock::read_be16 ( at - 2 ) );

	}

	return steps [ 1 ] < steps [ 0 ];

}

bool models::measures_grid ( const stock::list < uint8_t >& bytes, stock::list < float >& heights, stock::list < uint8_t >& clear, land_survey& out, int32_t ( &sides ) [ 2 ], stock::text& why ) {

	const char* words [ MEASURES_GRID_WORDS ] = { "ncols", "nrows", "cellsize", "nodata_value", "dx", "dy" };
	double told [ MEASURES_GRID_WORDS ] = { 0.0, 0.0, 0.0, MEASURES_GRID_VOID, 0.0, 0.0 };
	const char* letters = reinterpret_cast < const char* > ( bytes.data ( ) );
	int32_t size = bytes.count ( );
	int32_t at = 0;
	int64_t wanted = -1;

	auto next = [ & ] ( ) {

		while ( at < size && ( letters [ at ] == ' ' || letters [ at ] == '\t' || letters [ at ] == '\r' || letters [ at ] == '\n' ) )
			at++;

		return at < size;

	};

	auto number = [ & ] ( double& value ) {

		stock::scanned read = stock::scan_real ( letters + at, size - at, value );

		at += read.used;

		return read.fine && stock::is_finite ( value );

	};

	while ( next ( ) ) {

		bool word = ( letters [ at ] >= 'a' && letters [ at ] <= 'z' ) || ( letters [ at ] >= 'A' && letters [ at ] <= 'Z' );
		double value = 0.0;

		if ( word && wanted < 0 ) {

			int32_t start = at;

			while ( at < size && static_cast < uint8_t > ( letters [ at ] ) > ' ' )
				at++;

			stock::text named ( letters + start, at - start );

			if ( !next ( ) || !number ( value ) ) {

				why = stock::text ( "a grid of heights needs a number after each word at its start" );

				return false;

			}

			for ( int32_t i = 0; i < MEASURES_GRID_WORDS; i++ )
				if ( stock::equal_folded ( named.get ( ), words [ i ] ) )
					told [ i ] = value;

			continue;

		}

		if ( wanted < 0 ) {

			for ( int32_t i = 0; i < 2; i++ )
				sides [ i ] = static_cast < int32_t > ( stock::clamp ( told [ i ], 0.0, static_cast < double > ( SURVEY_CELLS_MOST + 2 ) ) );

			wanted = static_cast < int64_t > ( sides [ 0 ] ) * sides [ 1 ];

			if ( wanted > size ) {

				why = stock::writer ( ).add ( "the grid says it holds " ).number ( wanted ).add ( " heights, and the file is too short for them" ).take ( );

				return false;

			}

		}

		if ( !number ( value ) || heights.count ( ) >= wanted ) {

			why = stock::writer ( ).add ( "the grid should hold " ).number ( wanted ).add ( " heights and nothing else" ).take ( );

			return false;

		}

		clear.push ( value == told [ 3 ] ? 1 : 0 );
		heights.push ( static_cast < float > ( value ) );

	}

	if ( wanted < 0 || heights.count ( ) != wanted ) {

		why = stock::writer ( ).add ( "the grid ends after " ).number ( heights.count ( ) ).add ( " heights" ).take ( );

		return false;

	}

	out.cell [ 0 ] = static_cast < float > ( stock::max ( told [ 4 ] > 0.0 ? told [ 4 ] : told [ 2 ], 0.0 ) );
	out.cell [ 1 ] = static_cast < float > ( stock::max ( told [ 5 ] > 0.0 ? told [ 5 ] : told [ 2 ], 0.0 ) );

	return true;

}

bool models::measures_level ( stock::list < float >& heights, const stock::list < uint8_t >& clear, bool always, land_survey& out ) {

	bool any = false;

	for ( int32_t i = 0; i < heights.count ( ); i++ ) {

		if ( clear [ i ] )
			continue;

		out.low = any ? stock::min ( out.low, heights [ i ] ) : heights [ i ];
		out.high = any ? stock::max ( out.high, heights [ i ] ) : heights [ i ];
		any = true;

	}

	if ( !any )
		return false;

	bool level = always || out.low < 0.0f || out.high > 1.0f;
	float tall = out.high - out.low;

	for ( int32_t i = 0; i < heights.count ( ); i++ )
		heights [ i ] = clear [ i ] ? 0.0f : level ? tall > 0.0f ? ( heights [ i ] - out.low ) / tall : 0.0f : heights [ i ];

	if ( !level )
		out.low = out.high = 0.0f;

	return true;

}

bool models::measures_write ( const land_survey& from, const stock::text& path, stock::list < uint8_t >& out, stock::text& why ) {

	measure_kind kind = measures_kind ( path );
	bool drawn = stock::equal_folded ( stock::path_extension ( path ).get ( ), "png" );

	out.clear ( );

	if ( drawn ) {

		image::picture made;

		if ( !made.create ( from.columns + 1, from.rows + 1, from.holes.empty ( ) ? image::layout::GRAY16 : image::layout::GRAY_ALPHA16 ) ) {

			why = stock::text ( "there is no memory for the picture" );

			return false;

		}

		for ( int32_t y = 0; y <= from.rows; y++ ) {

			for ( int32_t x = 0; x <= from.columns; x++ ) {

				float height = from.heights [ y * ( from.columns + 1 ) + x ];
				bool open = !from.holes.empty ( );

				for ( int32_t k = 0; open && k < 4; k++ )
					open = surveys_open ( from, stock::clamp ( x - ( k & 1 ), 0, from.columns - 1 ), stock::clamp ( y - ( k >> 1 ), 0, from.rows - 1 ) );

				const float shown [ 4 ] = { height, height, height, open ? 0.0f : 1.0f };

				made.write ( x, y, shown );

			}

		}

		if ( image::png_write ( made, out ) )
			return true;

		why = stock::text ( "the picture cannot be written" );

		return false;

	}

	if ( kind != measure_kind::WHOLE && kind != measure_kind::PLAIN && kind != measure_kind::REAL ) {

		why = stock::text ( "heights are written as .png, .r16, .raw or .r32" );

		return false;

	}

	for ( float height : from.heights ) {

		uint8_t held [ 4 ];

		if ( kind == measure_kind::REAL )
			stock::write_le32 ( held, stock::float_bits ( height ) );
		else
			stock::write_le16 ( held, static_cast < uint16_t > ( stock::clamp ( height, 0.0f, 1.0f ) * 65535.0f + 0.5f ) );

		out.add ( held, kind == measure_kind::REAL ? 4 : 2 );

	}

	return true;

}