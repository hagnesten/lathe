#include "world/curves/curves.h"
#include "sdk/lathe/lathe.h"
#include "stock/math/scalar/scalar.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/numbers/parsing/parsing.h"
#include "stock/strings/writer/writer.h"

static_assert ( sizeof ( world::curve ) == sizeof ( lathe::curve ) && __builtin_offsetof ( world::curve, at ) == __builtin_offsetof ( lathe::curve, at ) && __builtin_offsetof ( world::curve, level ) == __builtin_offsetof ( lathe::curve, level ), "a curve is laid out like the SDK's" );

void world::curve_read ( const uint8_t* bytes, curve& out ) {

	stock::bytes_copy ( &out, bytes, sizeof ( curve ) );

}

void world::curve_write ( const curve& from, uint8_t* bytes ) {

	stock::bytes_copy ( bytes, &from, sizeof ( curve ) );

}

int32_t world::curve_count ( const curve& from ) {

	return from.keys > TYPES_CURVE_KEYS ? TYPES_CURVE_KEYS : static_cast < int32_t > ( from.keys );

}

float world::curve_sample ( const curve& from, float at ) {

	lathe::curve given;

	stock::bytes_copy ( &given, &from, sizeof ( given ) );

	return lathe::curve_level ( given, at );

}

bool world::curve_scan ( const stock::text& words, curve& out, stock::text& why ) {

	curve made;
	int32_t size = words.size ( );

	for ( int32_t i = 0; i < size; ) {

		if ( words [ i ] == ' ' ) {

			i++;

			continue;

		}

		int32_t from = i;

		while ( i < size && words [ i ] != ' ' )
			i++;

		stock::text key = words.part ( from, i - from );
		int32_t middle = key.find ( ":" );
		float at = 0.0f;
		float level = 0.0f;
		stock::scanned first = stock::scan_real ( key.get ( ), stock::max ( middle, 0 ), at );
		stock::scanned second = stock::scan_real ( key.get ( ) + middle + 1, key.size ( ) - middle - 1, level );

		if ( middle <= 0 || !first.fine || first.used != middle || !second.fine || second.used != key.size ( ) - middle - 1 ) {

			why = stock::writer ( ).add ( "a key of a curve is a place and a level such as 0.5:1, not " ).add ( key ).take ( );

			return false;

		}

		if ( at < 0.0f || at > 1.0f ) {

			why = stock::writer ( ).add ( "a key of a curve is at a place from 0 to 1, not " ).add ( key.part ( 0, middle ) ).take ( );

			return false;

		}

		if ( made.keys == TYPES_CURVE_KEYS ) {

			why = stock::text ( "a curve holds at most eight keys" );

			return false;

		}

		made.at [ made.keys ] = at;
		made.level [ made.keys ] = level;
		made.keys++;

	}

	out = made;

	return true;

}

int32_t world::curve_sort ( curve& made, int32_t followed ) {

	for ( int32_t i = 1; i < curve_count ( made ); i++ ) {

		for ( int32_t k = i; k > 0 && made.at [ k ] < made.at [ k - 1 ]; k-- ) {

			stock::swap ( made.at [ k ], made.at [ k - 1 ] );
			stock::swap ( made.level [ k ], made.level [ k - 1 ] );

			if ( followed == k )
				followed = k - 1;
			else if ( followed == k - 1 )
				followed = k;

		}

	}

	return followed;

}

stock::text world::curve_words ( const curve& from ) {

	stock::writer out;

	for ( int32_t i = 0; i < curve_count ( from ) * 2; i++ ) {

		double value = stock::round ( static_cast < double > ( i % 2 == 0 ? from.at [ i / 2 ] : from.level [ i / 2 ] ) * 10000.0 ) / 10000.0;
		bool whole = value == stock::round ( value ) && stock::abs ( value ) < 1000000.0;

		if ( i > 0 )
			out.letter ( i % 2 == 0 ? ' ' : ':' );

		if ( whole )
			out.number ( static_cast < int64_t > ( value ) );
		else
			out.real ( value );

	}

	return out.take ( );

}