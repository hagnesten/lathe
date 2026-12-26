#include "models/splats/listed/listed.h"
#include "stock/math/scalar/scalar.h"
#include "stock/numbers/parsing/parsing.h"
#include "stock/strings/writer/writer.h"

bool models::listed_gap ( uint8_t letter ) {

	return letter == ' ' || letter == '\t' || letter == ',' || letter == ';';

}

int32_t models::listed_row ( listed_reading& state ) {

	int32_t count = 0;
	bool words = false;

	state.line++;

	while ( state.at < state.size && state.bytes [ state.at ] != '\n' && state.bytes [ state.at ] != '\r' ) {

		if ( listed_gap ( state.bytes [ state.at ] ) ) {

			state.at++;

			continue;

		}

		int64_t from = state.at;
		double value = 0.0;

		while ( state.at < state.size && state.bytes [ state.at ] != '\n' && state.bytes [ state.at ] != '\r' && !listed_gap ( state.bytes [ state.at ] ) )
			state.at++;

		int64_t length = state.at - from;

		if ( length > LISTED_WORD_MOST || stock::scan_real ( reinterpret_cast < const char* > ( state.bytes + from ), static_cast < int32_t > ( length ), value ).used != length )
			words = true;
		else if ( count < LISTED_COLUMNS_MOST )
			state.values [ count++ ] = value;

	}

	if ( state.at < state.size && state.bytes [ state.at ] == '\r' )
		state.at++;

	if ( state.at < state.size && state.bytes [ state.at ] == '\n' )
		state.at++;

	return words ? -1 : count;

}

bool models::listed_next ( listed_reading& state, stock::text& why ) {

	while ( state.at < state.size ) {

		bool noted = state.bytes [ state.at ] == '#' || state.bytes [ state.at ] == '/';
		int32_t count = listed_row ( state );

		if ( noted || count == 0 || count == 1 )
			continue;

		if ( count >= 3 && ( state.columns == 0 || count >= state.columns ) )
			return true;

		if ( count < 0 && state.line == 1 )
			continue;

		why = stock::writer ( ).add ( "line " ).number ( state.line ).add ( " is not a point with x, y and z" ).take ( );
		state.at = state.size;

		return false;

	}

	why = stock::text ( );

	return false;

}

bool models::listed_columns ( listed_reading& state, stock::text& why ) {

	double least [ LISTED_COLUMNS_MOST ] = { };
	double most [ LISTED_COLUMNS_MOST ] = { };
	bool whole [ LISTED_COLUMNS_MOST ] = { };
	listed_reading first = state;
	int32_t rows = 0;
	int32_t columns = 0;

	while ( rows < LISTED_ROWS_LOOK ) {

		int64_t before = first.at;

		if ( !listed_next ( first, why ) )
			break;

		if ( rows == 0 ) {

			listed_reading again = state;

			again.at = before;
			columns = listed_row ( again );

			while ( columns < 3 && again.at < again.size )
				columns = listed_row ( again );

		}

		for ( int32_t c = 3; c < columns; c++ ) {

			double value = first.values [ c ];

			least [ c ] = rows == 0 ? value : stock::min ( least [ c ], value );
			most [ c ] = rows == 0 ? value : stock::max ( most [ c ], value );
			whole [ c ] = ( rows == 0 || whole [ c ] ) && value == stock::floor ( value );

		}

		rows++;

	}

	if ( rows == 0 ) {

		if ( why.empty ( ) )
			why = stock::text ( "it has no points" );

		return false;

	}

	why = stock::text ( );
	state.columns = columns;

	for ( int32_t c = 3; c + 3 <= columns && state.color < 0; c++ ) {

		bool fits = true;
		bool counted = true;

		if ( columns != 6 && c == 3 && columns < 9 )
			continue;

		for ( int32_t k = c; k < c + 3; k++ ) {

			fits = fits && least [ k ] >= 0.0 && most [ k ] <= 255.0;
			counted = counted && whole [ k ];

		}

		if ( !fits || ( !counted && ( most [ c ] > 1.0 || most [ c + 1 ] > 1.0 || most [ c + 2 ] > 1.0 ) ) )
			continue;

		state.color = c;
		state.most = counted && stock::max ( stock::max ( most [ c ], most [ c + 1 ] ), most [ c + 2 ] ) > 1.0 ? 255.0 : 1.0;

	}

	if ( state.color < 0 && columns != 6 && columns > 3 && most [ 3 ] > least [ 3 ] ) {

		state.bright = 3;
		state.least = least [ 3 ];
		state.most = most [ 3 ];

	}

	return true;

}

bool models::listed_read ( const uint8_t* bytes, int64_t size, splat_cloud& out, stock::text& why ) {

	listed_reading state;
	const cloud_frame frame = cloud_frame_make ( { 1.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, -1.0f }, { 0.0f, 1.0f, 0.0f } );

	out = splat_cloud ( );
	out.kind = cloud_kind::POINTS;
	out.moved = true;
	state.bytes = bytes;
	state.size = size;

	if ( !listed_columns ( state, why ) )
		return false;

	int64_t step = 1;

	while ( listed_next ( state, why ) ) {

		cloud_raw raw;

		if ( out.dots.count ( ) >= CLOUD_DOTS_MOST ) {

			for ( int32_t i = 0; i < CLOUD_DOTS_MOST / 2; i++ )
				out.dots [ i ] = out.dots [ i * 2 ];

			out.dots.cut ( CLOUD_DOTS_MOST / 2 );
			out.left_out += CLOUD_DOTS_MOST / 2;
			step *= 2;

		}

		if ( out.told % step != 0 ) {

			out.told++;
			out.left_out++;

			continue;

		}

		for ( int32_t c = 0; c < 3; c++ ) {

			raw.place [ c ] = state.values [ c ];

			if ( out.told == 0 )
				out.origin [ c ] = stock::is_finite ( raw.place [ c ] ) ? raw.place [ c ] : 0.0;

			if ( state.color >= 0 )
				raw.color [ c ] = stock::clamp ( static_cast < float > ( state.values [ state.color + c ] / state.most ), 0.0f, 1.0f );
			else if ( state.bright >= 0 )
				raw.color [ c ] = 0.1f + 0.9f * stock::clamp ( static_cast < float > ( ( state.values [ state.bright ] - state.least ) / ( state.most - state.least ) ), 0.0f, 1.0f );
			else
				raw.color [ c ] = 0.8f;

		}

		cloud_push ( out, frame, raw );

	}

	if ( why.empty ( ) && cloud_finish ( out, why ) )
		return true;

	out = splat_cloud ( );

	return false;

}