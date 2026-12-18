#include "image/arrange/arrange.h"
#include "stock/essentials/basics/basics.h"

void image::flip_rows ( picture& changed ) {

	int64_t size = changed.row_bytes ( );

	for ( int32_t y = 0; y < changed.height / 2; y++ ) {

		uint8_t* upper = changed.row ( y );
		uint8_t* lower = changed.row ( changed.height - 1 - y );

		for ( int64_t i = 0; i < size; i++ )
			stock::swap ( upper [ i ], lower [ i ] );

	}

}

void image::flip_columns ( picture& changed ) {

	int32_t step = changed.pixel_bytes ( );

	for ( int32_t y = 0; y < changed.height; y++ ) {

		uint8_t* line = changed.row ( y );

		for ( int32_t x = 0; x < changed.width / 2; x++ ) {

			uint8_t* first = line + static_cast < int64_t > ( x ) * step;
			uint8_t* last = line + static_cast < int64_t > ( changed.width - 1 - x ) * step;

			for ( int32_t i = 0; i < step; i++ )
				stock::swap ( first [ i ], last [ i ] );

		}

	}

}

bool image::rotate ( const picture& from, int32_t quarter_turns, picture& into ) {

	if ( from.empty ( ) || &from == &into )
		return false;

	int32_t turns = ( ( quarter_turns % 4 ) + 4 ) % 4;
	bool sideways = ( turns & 1 ) != 0;
	int32_t step = from.pixel_bytes ( );

	if ( !into.create ( sideways ? from.height : from.width, sideways ? from.width : from.height, from.form ) )
		return false;

	into.flags_from ( from );

	for ( int32_t y = 0; y < into.height; y++ ) {

		uint8_t* out = into.row ( y );

		for ( int32_t x = 0; x < into.width; x++ ) {

			int32_t source_x = turns == 0 ? x : turns == 1 ? from.width - 1 - y : turns == 2 ? from.width - 1 - x : y;
			int32_t source_y = turns == 0 ? y : turns == 1 ? x : turns == 2 ? from.height - 1 - y : from.height - 1 - x;

			stock::bytes_copy ( out + static_cast < int64_t > ( x ) * step, from.row ( source_y ) + static_cast < int64_t > ( source_x ) * step, step );

		}

	}

	return true;

}

bool image::crop ( const picture& from, int32_t x, int32_t y, int32_t wide, int32_t high, picture& into ) {

	if ( from.empty ( ) || &from == &into || x < 0 || y < 0 || wide <= 0 || high <= 0 )
		return false;

	if ( x > from.width - wide || y > from.height - high )
		return false;

	if ( !into.create ( wide, high, from.form ) )
		return false;

	into.flags_from ( from );

	int32_t step = from.pixel_bytes ( );

	for ( int32_t row = 0; row < high; row++ )
		stock::bytes_copy ( into.row ( row ), from.row ( y + row ) + static_cast < int64_t > ( x ) * step, into.row_bytes ( ) );

	return true;

}

bool image::paste ( picture& onto, const picture& from, int32_t x, int32_t y ) {

	if ( onto.empty ( ) || from.empty ( ) || &onto == &from || onto.form != from.form )
		return false;

	int64_t first_x = stock::max < int64_t > ( x, 0 );
	int64_t first_y = stock::max < int64_t > ( y, 0 );
	int64_t last_x = stock::min < int64_t > ( static_cast < int64_t > ( x ) + from.width, onto.width );
	int64_t last_y = stock::min < int64_t > ( static_cast < int64_t > ( y ) + from.height, onto.height );
	int32_t step = from.pixel_bytes ( );

	if ( first_x >= last_x || first_y >= last_y )
		return true;

	for ( int64_t row = first_y; row < last_y; row++ )
		stock::bytes_copy ( onto.row ( static_cast < int32_t > ( row ) ) + first_x * step, from.row ( static_cast < int32_t > ( row - y ) ) + ( first_x - x ) * step, ( last_x - first_x ) * step );

	return true;

}

int32_t image::edge_index ( int32_t at, int32_t size, edge how ) {

	if ( at >= 0 && at < size )
		return at;

	if ( how == edge::CLAMP )
		return at < 0 ? 0 : size - 1;

	if ( how == edge::WRAP )
		return ( ( at % size ) + size ) % size;

	if ( how == edge::MIRROR ) {

		int32_t span = size * 2;
		int32_t folded = ( ( at % span ) + span ) % span;

		return folded < size ? folded : span - 1 - folded;

	}

	return -1;

}

bool image::pad ( const picture& from, int32_t left, int32_t top, int32_t right, int32_t bottom, edge how, picture& into ) {

	if ( from.empty ( ) || &from == &into || left < 0 || top < 0 || right < 0 || bottom < 0 )
		return false;

	int64_t wide = static_cast < int64_t > ( from.width ) + left + right;
	int64_t high = static_cast < int64_t > ( from.height ) + top + bottom;

	if ( wide > PICTURE_MOST_SIDE || high > PICTURE_MOST_SIDE )
		return false;

	if ( !into.create ( static_cast < int32_t > ( wide ), static_cast < int32_t > ( high ), from.form ) )
		return false;

	into.flags_from ( from );

	int32_t step = from.pixel_bytes ( );

	for ( int32_t y = 0; y < into.height; y++ ) {

		int32_t source_y = edge_index ( y - top, from.height, how );
		uint8_t* out = into.row ( y );

		if ( source_y < 0 )
			continue;

		const uint8_t* line = from.row ( source_y );

		for ( int32_t x = 0; x < into.width; x++ ) {

			int32_t source_x = edge_index ( x - left, from.width, how );

			if ( source_x >= 0 )
				stock::bytes_copy ( out + static_cast < int64_t > ( x ) * step, line + static_cast < int64_t > ( source_x ) * step, step );

		}

	}

	return true;

}