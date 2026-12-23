#include "animation/flesh/learning/learning.h"
#include "models/flesh/flesh.h"
#include "stock/math/scalar/scalar.h"
#include "stock/numbers/random/random.h"

void animation::learning_start ( learning_net& of, int32_t hidden, int32_t outputs, uint64_t seed ) {

	stock::random_state random = stock::random_seeded ( seed );

	of.hidden = hidden;
	of.outputs = outputs;
	of.values.clear ( );

	for ( int32_t h = 0; h < hidden; h++ ) {

		for ( int32_t i = 0; i <= FLESH_INPUTS; i++ )
			of.values.push ( stock::random_between ( random, -1.0f, 1.0f ) );

		for ( int32_t o = 0; o < outputs; o++ )
			of.values.push ( stock::random_between ( random, -0.1f, 0.1f ) );

	}

}

float animation::learning_slopes ( const learning_net& of, const stock::list < float >& inputs, const stock::list < float >& wanted, int32_t count, stock::list < float >& out ) {

	int32_t stride = FLESH_INPUTS + 1 + of.outputs;
	stock::list < float > answer;
	float share = 2.0f / static_cast < float > ( stock::max ( count * of.outputs, 1 ) );
	float total = 0.0f;

	answer.fill ( of.outputs, 0.0f );
	out.fill ( of.values.count ( ), 0.0f );

	for ( int32_t s = 0; s < count; s++ ) {

		const float* given = inputs.data ( ) + s * FLESH_INPUTS;

		models::flesh_answer ( of.values.data ( ), of.hidden, of.outputs, given, answer.data ( ) );

		for ( int32_t o = 0; o < of.outputs; o++ ) {

			answer [ o ] -= wanted [ s * of.outputs + o ];
			total += answer [ o ] * answer [ o ];

		}

		for ( int32_t h = 0; h < of.hidden; h++ ) {

			const float* one = of.values.data ( ) + h * stride;
			float* into = out.data ( ) + h * stride;
			float start = one [ FLESH_INPUTS ];
			float sum = start;
			float back = 0.0f;

			for ( int32_t i = 0; i < FLESH_INPUTS; i++ )
				sum += one [ i ] * given [ i ];

			float lit = models::flesh_bend ( sum ) - models::flesh_bend ( start );
			float wide = 1.0f + stock::abs ( sum );
			float wide_start = 1.0f + stock::abs ( start );
			float slope = 1.0f / ( wide * wide );

			for ( int32_t o = 0; o < of.outputs; o++ ) {

				into [ FLESH_INPUTS + 1 + o ] += answer [ o ] * lit * share;
				back += answer [ o ] * one [ FLESH_INPUTS + 1 + o ] * share;

			}

			for ( int32_t i = 0; i < FLESH_INPUTS; i++ )
				into [ i ] += back * slope * given [ i ];

			into [ FLESH_INPUTS ] += back * ( slope - 1.0f / ( wide_start * wide_start ) );

		}

	}

	return total * share * 0.5f;

}

float animation::learning_run ( learning_net& of, const stock::list < float >& inputs, const stock::list < float >& wanted, int32_t count, int32_t rounds ) {

	stock::list < float > slopes;
	stock::list < float > along;
	stock::list < float > sizes;
	float kept_slope = 1.0f;
	float kept_size = 1.0f;

	along.fill ( of.values.count ( ), 0.0f );
	sizes.fill ( of.values.count ( ), 0.0f );

	for ( int32_t round = 0; round < rounds; round++ ) {

		float step = LEARNING_STEP * ( 1.0f - 0.95f * static_cast < float > ( round ) / static_cast < float > ( rounds ) );

		learning_slopes ( of, inputs, wanted, count, slopes );
		kept_slope *= LEARNING_KEEP_SLOPE;
		kept_size *= LEARNING_KEEP_SIZE;

		for ( int32_t v = 0; v < of.values.count ( ); v++ ) {

			along [ v ] = along [ v ] * LEARNING_KEEP_SLOPE + slopes [ v ] * ( 1.0f - LEARNING_KEEP_SLOPE );
			sizes [ v ] = sizes [ v ] * LEARNING_KEEP_SIZE + slopes [ v ] * slopes [ v ] * ( 1.0f - LEARNING_KEEP_SIZE );
			of.values [ v ] -= step * ( along [ v ] / ( 1.0f - kept_slope ) ) / ( stock::sqrt ( sizes [ v ] / ( 1.0f - kept_size ) ) + LEARNING_SMALL );

		}

	}

	return learning_slopes ( of, inputs, wanted, count, slopes );

}