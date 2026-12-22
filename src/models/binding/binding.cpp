#include "models/binding/binding.h"

void models::binding_add ( bound_weights& one, int32_t joint, float weight ) {

	if ( one.count < BINDING_KEPT ) {

		one.joints [ one.count ] = joint;
		one.weights [ one.count ] = weight;
		one.count++;

		return;

	}

	int32_t weakest = 0;

	for ( int32_t k = 1; k < BINDING_KEPT; k++ )
		if ( one.weights [ k ] < one.weights [ weakest ] )
			weakest = k;

	if ( weight > one.weights [ weakest ] ) {

		one.joints [ weakest ] = joint;
		one.weights [ weakest ] = weight;

	}

}

void models::binding_apply ( model& out, int32_t base, const stock::list < int32_t >& point_of, const binding& from ) {

	while ( out.binds.count ( ) < base )
		out.binds.push ( model_bind ( ) );

	for ( int32_t v = base; v < out.vertices.count ( ); v++ ) {

		const model_vertex& one = out.vertices [ v ];
		bound_weights held = from.points [ point_of [ v - base ] ];
		model_bind bind;

		model_influences_keep ( held.joints, held.weights, BINDING_KEPT );

		for ( int32_t a = 0; a < 3; a++ ) {

			bind.position [ a ] = one.position [ a ];
			bind.normal [ a ] = one.normal [ a ];

		}

		for ( int32_t a = 0; a < 4; a++ )
			bind.tangent [ a ] = one.tangent [ a ];

		for ( int32_t k = 0; k < MODEL_INFLUENCES; k++ ) {

			bind.joints [ k ] = held.joints [ k ];
			bind.weights [ k ] = held.weights [ k ];

		}

		bind.skin = from.skin;
		out.binds.push ( bind );

	}

}