#include "image/cube/cube.h"
#include "stock/math/scalar/scalar.h"
#include "stock/numbers/parsing/parsing.h"
#include "stock/strings/writer/writer.h"

bool image::cube_fail ( cube_table& out, int32_t line, const char* why ) {

	out.size = 0;
	out.colors.clear ( );
	out.problem = stock::text ( stock::writer ( ).add ( "line " ).number ( line ).add ( ": " ).add ( why ).get ( ) );

	return false;

}

int32_t image::cube_numbers ( const char* letters, int32_t size, float* into, int32_t most ) {

	int32_t got = 0;
	int32_t at = 0;

	while ( true ) {

		while ( at < size && ( letters [ at ] == ' ' || letters [ at ] == '\t' ) )
			at++;

		if ( at >= size )
			return got;

		float value = 0.0f;
		stock::scanned read = stock::scan_real ( letters + at, size - at, value );

		if ( !read.fine || got == most )
			return -1;

		into [ got++ ] = value;
		at += read.used;

		if ( at < size && letters [ at ] != ' ' && letters [ at ] != '\t' )
			return -1;

	}

}

bool image::cube_read ( const char* letters, int32_t size, cube_table& out ) {

	int32_t line = 0;
	int32_t from = 0;
	int32_t curve = 0;

	out = cube_table ( );

	while ( from < size ) {

		int32_t until = from;

		while ( until < size && letters [ until ] != '\n' )
			until++;

		int32_t next = until + 1;

		while ( until > from && ( letters [ until - 1 ] == '\r' || letters [ until - 1 ] == ' ' || letters [ until - 1 ] == '\t' ) )
			until--;

		while ( from < until && ( letters [ from ] == ' ' || letters [ from ] == '\t' ) )
			from++;

		stock::text words ( letters + from, until - from );
		int32_t gap = words.find ( " " );
		stock::text head = gap < 0 ? words : words.part ( 0, gap );
		const char* rest = letters + from + head.size ( );
		int32_t rest_size = until - from - head.size ( );
		float numbers [ 3 ] = { };

		from = next;
		line++;

		if ( words.empty ( ) || words [ 0 ] == '#' || head == "TITLE" )
			continue;

		if ( head == "LUT_3D_SIZE" || head == "LUT_1D_SIZE" ) {

			bool curved = head == "LUT_1D_SIZE";

			if ( out.size > 0 || curve > 0 )
				return cube_fail ( out, line, "the size is given twice" );

			if ( cube_numbers ( rest, rest_size, numbers, 1 ) != 1 || numbers [ 0 ] < CUBE_LEAST || numbers [ 0 ] > ( curved ? CUBE_CURVE_MOST : CUBE_MOST ) )
				return cube_fail ( out, line, curved ? "a curve has 2 to 65536 points" : "a cube has 2 to 65 colors a side" );

			( curved ? curve : out.size ) = static_cast < int32_t > ( numbers [ 0 ] );

		} else if ( head == "DOMAIN_MIN" || head == "DOMAIN_MAX" ) {

			if ( cube_numbers ( rest, rest_size, head == "DOMAIN_MIN" ? out.least : out.most, 3 ) != 3 )
				return cube_fail ( out, line, "the range needs three numbers" );

		} else if ( head == "LUT_3D_INPUT_RANGE" || head == "LUT_1D_INPUT_RANGE" ) {

			if ( cube_numbers ( rest, rest_size, numbers, 2 ) != 2 )
				return cube_fail ( out, line, "the range needs two numbers" );

			for ( int32_t i = 0; i < 3; i++ ) {

				out.least [ i ] = numbers [ 0 ];
				out.most [ i ] = numbers [ 1 ];

			}

		} else {

			int32_t wanted = curve > 0 ? curve : out.size * out.size * out.size;

			if ( cube_numbers ( words.get ( ), words.size ( ), numbers, 3 ) != 3 )
				return cube_fail ( out, line, "a color is three numbers" );

			if ( out.colors.count ( ) >= wanted * 3 )
				return cube_fail ( out, line, wanted == 0 ? "the colors come before the size" : "there are more colors than the size says" );

			for ( float number : numbers )
				out.colors.push ( number );

		}

	}

	if ( out.size == 0 && curve == 0 )
		return cube_fail ( out, line, "no size is given" );

	if ( out.colors.count ( ) != ( curve > 0 ? curve : out.size * out.size * out.size ) * 3 )
		return cube_fail ( out, line, "there are fewer colors than the size says" );

	for ( int32_t i = 0; i < 3; i++ )
		if ( !( out.most [ i ] > out.least [ i ] ) )
			return cube_fail ( out, line, "the range is empty" );

	if ( curve > 0 )
		cube_from_curve ( out, curve );

	return true;

}

void image::cube_from_curve ( cube_table& out, int32_t points ) {

	stock::list < float > curve = stock::move ( out.colors );

	out.size = CUBE_FROM_CURVE;
	out.colors.clear ( );
	out.colors.reserve ( CUBE_FROM_CURVE * CUBE_FROM_CURVE * CUBE_FROM_CURVE * 3 );

	for ( int32_t i = 0; i < CUBE_FROM_CURVE * CUBE_FROM_CURVE * CUBE_FROM_CURVE; i++ ) {

		const int32_t at [ 3 ] = { i % CUBE_FROM_CURVE, i / CUBE_FROM_CURVE % CUBE_FROM_CURVE, i / CUBE_FROM_CURVE / CUBE_FROM_CURVE };

		for ( int32_t c = 0; c < 3; c++ ) {

			float along = static_cast < float > ( at [ c ] ) / ( CUBE_FROM_CURVE - 1 ) * static_cast < float > ( points - 1 );
			int32_t first = stock::min ( static_cast < int32_t > ( along ), points - 2 );
			float part = along - static_cast < float > ( first );

			out.colors.push ( curve [ first * 3 + c ] * ( 1.0f - part ) + curve [ first * 3 + 3 + c ] * part );

		}

	}

}