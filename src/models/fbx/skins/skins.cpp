#include "models/fbx/skins/skins.h"
#include "models/fbx/nodes/nodes.h"
#include "stock/math/scalar/scalar.h"
#include "stock/strings/writer/writer.h"

int32_t models::fbx_skin_of ( const fbx_file& file, int32_t geometry ) {

	return fbx_down ( file, geometry, fbx_class::SKIN );

}

bool models::fbx_skin_read ( fbx_file& file, int32_t skin_object, int32_t points, int32_t mesh_node, const stock::matrix4& shape, model& out, fbx_skinning& made, stock::text& why ) {

	const fbx_document& from = file.document;
	stock::matrix4 mesh_world = mesh_node >= 0 && mesh_node < file.worlds.count ( ) ? file.worlds [ mesh_node ] : stock::matrix4 ( );
	model_skin skin;
	bool bound = false;

	made.skin = -1;
	made.points.fill ( points, fbx_weights ( ) );
	skin.name = fbx_object_name ( file, skin_object );

	for ( int32_t at = file.objects [ skin_object ].first_down; at >= 0; at = file.links [ at ].next_down ) {

		int32_t cluster = file.links [ at ].child;
		int32_t bone = fbx_down ( file, cluster, fbx_class::MODEL );

		if ( file.objects [ cluster ].kind != fbx_class::CLUSTER || bone < 0 || file.objects [ bone ].node < 0 )
			continue;

		if ( skin.joints.count ( ) >= MODEL_JOINTS_MOST ) {

			why = stock::text ( "a skin has more joints than Lathe takes" );

			return false;

		}

		int32_t element = file.objects [ cluster ].element;
		const fbx_value* indexes = fbx_array_of ( from, element, "Indexes" );
		const fbx_value* weights = fbx_array_of ( from, element, "Weights" );
		const fbx_value* placed = fbx_array_of ( from, element, "Transform" );
		const fbx_value* linked = fbx_array_of ( from, element, "TransformLink" );
		int32_t count = fbx_array_count ( indexes );
		int32_t node = file.objects [ bone ].node;

		if ( count != fbx_array_count ( weights ) ) {

			why = stock::text ( stock::writer ( ).add ( "the skin cluster for " ).add ( fbx_object_name ( file, bone ) ).add ( " has a different number of indexes and weights" ).get ( ) );

			return false;

		}

		stock::matrix4 link = fbx_array_count ( linked ) >= 16 ? fbx_matrix_read ( from, linked ) : file.worlds [ node ];
		stock::matrix4 inverse;

		if ( fbx_array_count ( placed ) >= 16 ) {

			inverse = fbx_matrix_read ( from, placed );

		} else {

			stock::matrix4 link_back;

			if ( !stock::invert ( link, link_back ) )
				link_back = stock::matrix4 ( );

			inverse = link_back * mesh_world;

		}

		if ( !bound ) {

			made.bind = link * inverse * shape;
			bound = true;

		}

		int32_t joint = skin.joints.count ( );

		skin.joints.push ( node );
		skin.inverse_binds.push ( fbx_to_lathe ( file, inverse * shape ) );

		for ( int32_t i = 0; i < count; i++ ) {

			int64_t point = fbx_whole_at ( from, indexes, i );
			double weight = fbx_real_at ( from, weights, i );

			if ( point < 0 || point >= points ) {

				why = stock::text ( stock::writer ( ).add ( "the skin cluster for " ).add ( fbx_object_name ( file, bone ) ).add ( " names point " ).number ( point ).add ( " of " ).number ( points ).get ( ) );

				return false;

			}

			if ( weight > 0.0 && stock::is_finite ( weight ) )
				fbx_weight_add ( made.points [ static_cast < int32_t > ( point ) ], joint, static_cast < float > ( weight ) );

		}

	}

	if ( skin.joints.empty ( ) )
		return true;

	bool loose = false;

	for ( const fbx_weights& one : made.points )
		loose = loose || one.count == 0;

	if ( loose && mesh_node >= 0 ) {

		if ( skin.joints.count ( ) >= MODEL_JOINTS_MOST ) {

			why = stock::text ( "a skin has more joints than Lathe takes" );

			return false;

		}

		int32_t joint = skin.joints.count ( );

		skin.joints.push ( mesh_node );
		skin.inverse_binds.push ( fbx_to_lathe ( file, shape ) );

		for ( fbx_weights& one : made.points )
			if ( one.count == 0 )
				fbx_weight_add ( one, joint, 1.0f );

	}

	made.skin = out.skins.count ( );
	out.skins.push ( stock::move ( skin ) );

	return true;

}

void models::fbx_weight_add ( fbx_weights& one, int32_t joint, float weight ) {

	if ( one.count < FBX_KEPT ) {

		one.joints [ one.count ] = joint;
		one.weights [ one.count ] = weight;
		one.count++;

		return;

	}

	int32_t weakest = 0;

	for ( int32_t k = 1; k < FBX_KEPT; k++ )
		if ( one.weights [ k ] < one.weights [ weakest ] )
			weakest = k;

	if ( weight > one.weights [ weakest ] ) {

		one.joints [ weakest ] = joint;
		one.weights [ weakest ] = weight;

	}

}

void models::fbx_binds ( model& out, int32_t base, const stock::list < int32_t >& point_of, const fbx_skinning& skinning ) {

	while ( out.binds.count ( ) < base )
		out.binds.push ( model_bind ( ) );

	for ( int32_t v = base; v < out.vertices.count ( ); v++ ) {

		const model_vertex& one = out.vertices [ v ];
		fbx_weights held = skinning.points [ point_of [ v - base ] ];
		model_bind bind;

		model_influences_keep ( held.joints, held.weights, FBX_KEPT );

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

		bind.skin = skinning.skin;
		out.binds.push ( bind );

	}

}