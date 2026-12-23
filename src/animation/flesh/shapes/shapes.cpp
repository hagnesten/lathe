#include "animation/flesh/shapes/shapes.h"
#include "stock/math/scalar/scalar.h"

void animation::shapes_spread ( stock::list < double >& square, int32_t size, stock::list < double >& vectors ) {

	vectors.fill ( size * size, 0.0 );

	for ( int32_t i = 0; i < size; i++ )
		vectors [ i * size + i ] = 1.0;

	for ( int32_t sweep = 0; sweep < SHAPES_SWEEPS_MOST; sweep++ ) {

		double beside = 0.0;
		double across = 0.0;

		for ( int32_t p = 0; p < size; p++ ) {

			across += square [ p * size + p ] * square [ p * size + p ];

			for ( int32_t q = p + 1; q < size; q++ )
				beside += square [ p * size + q ] * square [ p * size + q ];

		}

		if ( beside <= across * SHAPES_DONE )
			return;

		for ( int32_t p = 0; p < size; p++ )
			for ( int32_t q = p + 1; q < size; q++ )
				shapes_spread_pair ( square, size, vectors, p, q );

	}

}

void animation::shapes_spread_pair ( stock::list < double >& square, int32_t size, stock::list < double >& vectors, int32_t p, int32_t q ) {

	double beside = square [ p * size + q ];

	if ( beside == 0.0 )
		return;

	double lean = ( square [ q * size + q ] - square [ p * size + p ] ) / ( 2.0 * beside );
	double slope = ( lean >= 0.0 ? 1.0 : -1.0 ) / ( stock::abs ( lean ) + stock::sqrt ( lean * lean + 1.0 ) );
	double along = 1.0 / stock::sqrt ( slope * slope + 1.0 );
	double over = slope * along;

	for ( int32_t i = 0; i < size; i++ ) {

		double first = square [ i * size + p ];
		double second = square [ i * size + q ];

		square [ i * size + p ] = along * first - over * second;
		square [ i * size + q ] = over * first + along * second;

	}

	for ( int32_t i = 0; i < size; i++ ) {

		double first = square [ p * size + i ];
		double second = square [ q * size + i ];

		square [ p * size + i ] = along * first - over * second;
		square [ q * size + i ] = over * first + along * second;
		first = vectors [ i * size + p ];
		second = vectors [ i * size + q ];
		vectors [ i * size + p ] = along * first - over * second;
		vectors [ i * size + q ] = over * first + along * second;

	}

}

void animation::shapes_find ( const stock::list < stock::list < float > >& moves, const stock::list < stock::list < float > >& turns, int32_t most, shapes_found& out ) {

	int32_t count = moves.count ( );
	int32_t size = count > 0 ? moves [ 0 ].count ( ) : 0;
	stock::list < double > square;
	stock::list < double > vectors;
	double whole = 0.0;

	out = shapes_found ( );
	square.fill ( count * count, 0.0 );

	for ( int32_t a = 0; a < count; a++ ) {

		for ( int32_t b = a; b < count; b++ ) {

			double sum = 0.0;

			for ( int32_t i = 0; i < size; i++ )
				sum += static_cast < double > ( moves [ a ] [ i ] ) * static_cast < double > ( moves [ b ] [ i ] );

			square [ a * count + b ] = sum;
			square [ b * count + a ] = sum;

		}

		whole += square [ a * count + a ];

	}

	shapes_spread ( square, count, vectors );

	for ( int32_t k = 0; k < most; k++ ) {

		int32_t best = -1;

		for ( int32_t i = 0; i < count; i++ )
			if ( square [ i * count + i ] > whole * SHAPES_LEAST_PART && ( best < 0 || square [ i * count + i ] > square [ best * count + best ] ) )
				best = i;

		if ( best < 0 )
			return;

		double strength = stock::sqrt ( square [ best * count + best ] );
		double furthest = 0.0;

		square [ best * count + best ] = 0.0;

		for ( int32_t i = 0; i < count; i++ )
			furthest = stock::max ( furthest, stock::abs ( vectors [ i * count + best ] ) * strength );

		stock::list < double > move;
		stock::list < double > turn;
		stock::list < float > amounts;

		move.fill ( size, 0.0 );
		turn.fill ( size, 0.0 );

		for ( int32_t i = 0; i < count; i++ ) {

			double share = vectors [ i * count + best ] / strength * furthest;

			amounts.push ( static_cast < float > ( vectors [ i * count + best ] * strength / furthest ) );

			for ( int32_t c = 0; c < size; c++ ) {

				move [ c ] += static_cast < double > ( moves [ i ] [ c ] ) * share;
				turn [ c ] += static_cast < double > ( turns [ i ] [ c ] ) * share;

			}

		}

		stock::list < float > moved;
		stock::list < float > turned;

		for ( int32_t c = 0; c < size; c++ ) {

			moved.push ( static_cast < float > ( move [ c ] ) );
			turned.push ( static_cast < float > ( turn [ c ] ) );

		}

		out.moves.push ( stock::move ( moved ) );
		out.turns.push ( stock::move ( turned ) );
		out.amounts.push ( stock::move ( amounts ) );

	}

}

void animation::shapes_fit ( const shapes_found& of, const stock::list < float >& moves, float* out ) {

	for ( int32_t k = 0; k < of.moves.count ( ); k++ ) {

		double over = 0.0;
		double own = 0.0;

		for ( int32_t i = 0; i < moves.count ( ); i++ ) {

			over += static_cast < double > ( moves [ i ] ) * static_cast < double > ( of.moves [ k ] [ i ] );
			own += static_cast < double > ( of.moves [ k ] [ i ] ) * static_cast < double > ( of.moves [ k ] [ i ] );

		}

		out [ k ] = own > 0.0 ? static_cast < float > ( over / own ) : 0.0f;

	}

}