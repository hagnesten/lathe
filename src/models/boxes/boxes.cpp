#include "models/boxes/boxes.h"
#include "stock/math/scalar/scalar.h"

void models::boxes_reach ( const model& from, stock::list < stock::vector3 >& least, stock::list < stock::vector3 >& most ) {

	least.fill ( from.vertices.count ( ), stock::vector3 ( ) );
	most.fill ( from.vertices.count ( ), stock::vector3 ( ) );

	for ( const model_morph& morph : from.morphs ) {

		for ( int32_t i = 0; i < morph.count; i++ ) {

			const float* by = morph.positions.data ( ) + i * 3;
			stock::vector3& low = least [ morph.first_vertex + i ];
			stock::vector3& high = most [ morph.first_vertex + i ];

			low = low + stock::vector3 { stock::min ( by [ 0 ], 0.0f ), stock::min ( by [ 1 ], 0.0f ), stock::min ( by [ 2 ], 0.0f ) };
			high = high + stock::vector3 { stock::max ( by [ 0 ], 0.0f ), stock::max ( by [ 1 ], 0.0f ), stock::max ( by [ 2 ], 0.0f ) };

		}

	}

}

void models::boxes_grow ( stock::list < model_box >& boxes, int32_t& slot, const model_box& by ) {

	if ( slot < 0 ) {

		slot = boxes.count ( );
		boxes.push ( by );

		return;

	}

	model_box& kept = boxes [ slot ];

	kept.low = { stock::min ( kept.low.x, by.low.x ), stock::min ( kept.low.y, by.low.y ), stock::min ( kept.low.z, by.low.z ) };
	kept.high = { stock::max ( kept.high.x, by.high.x ), stock::max ( kept.high.y, by.high.y ), stock::max ( kept.high.z, by.high.z ) };

}

void models::boxes_fill ( const model& from, stock::list < model_box >& out ) {

	stock::list < stock::vector3 > least;
	stock::list < stock::vector3 > most;
	stock::list < int32_t > slots;
	stock::list < int32_t > firsts;
	bool bound = from.binds.count ( ) == from.vertices.count ( );
	int32_t places = from.nodes.count ( ) + 1;

	for ( const model_skin& skin : from.skins ) {

		firsts.push ( places );
		places += skin.joints.count ( );

	}

	out.clear ( );
	slots.fill ( places, -1 );
	boxes_reach ( from, least, most );

	for ( const model_part& part : from.parts ) {

		bool skinned = bound && part.skin >= 0 && part.skin < from.skins.count ( );

		for ( int32_t i = part.first_index; i < part.first_index + part.index_count; i++ ) {

			int32_t v = static_cast < int32_t > ( from.indices [ i ] );
			const float* at = skinned ? from.binds [ v ].position : from.vertices [ v ].position;
			model_box one;

			one.node = skinned ? -1 : part.node;
			one.low = stock::vector3 { at [ 0 ], at [ 1 ], at [ 2 ] } + least [ v ];
			one.high = stock::vector3 { at [ 0 ], at [ 1 ], at [ 2 ] } + most [ v ];

			if ( !skinned ) {

				boxes_grow ( out, slots [ part.node + 1 ], one );

				continue;

			}

			one.skin = part.skin;

			for ( int32_t k = 0; k < MODEL_INFLUENCES; k++ ) {

				one.joint = from.binds [ v ].joints [ k ];

				if ( from.binds [ v ].weights [ k ] > 0.0f && one.joint >= 0 && one.joint < from.skins [ part.skin ].joints.count ( ) )
					boxes_grow ( out, slots [ firsts [ part.skin ] + one.joint ], one );

			}

		}

	}

}

void models::boxes_pose ( const stock::list < model_box >& boxes, const stock::list < model_node >& nodes, const stock::list < model_skin >& skins, const stock::list < stock::matrix4 >& deltas, stock::list < stock::matrix4 >& out ) {

	stock::list < stock::matrix4 > joints;
	int32_t joints_of = -1;

	out.clear ( );

	for ( const model_box& box : boxes ) {

		if ( box.skin < 0 ) {

			out.push ( box.node >= 0 && box.node < deltas.count ( ) ? deltas [ box.node ] : stock::matrix4 ( ) );

			continue;

		}

		if ( joints_of != box.skin )
			model_skin_matrices ( skins [ box.skin ], nodes, deltas, joints );

		joints_of = box.skin;
		out.push ( joints [ box.joint ] );

	}

}