#include "models/fbx/nodes/nodes.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/trigonometry/trigonometry.h"
#include "stock/math/vectors/vectors.h"

bool models::fbx_nodes ( fbx_file& file, model& out, stock::text& why ) {

	file.models.clear ( );
	file.placings.clear ( );
	file.worlds.clear ( );

	for ( int32_t o = 0; o < file.objects.count ( ); o++ ) {

		if ( file.objects [ o ].kind != fbx_class::MODEL )
			continue;

		if ( out.nodes.count ( ) >= FBX_NODES_MOST ) {

			why = stock::text ( "the file has more nodes than Lathe takes" );

			return false;

		}

		model_node made;
		fbx_placing placing;

		fbx_placing_read ( file, o, placing );

		stock::matrix4 local = fbx_local ( placing, placing.move, placing.turn, placing.size );

		file.objects [ o ].node = out.nodes.count ( );
		made.name = fbx_object_name ( file, o );
		made.matrix = fbx_to_lathe ( file, local );
		made.rest = fbx_split ( made.matrix );
		file.models.push ( o );
		file.placings.push ( placing );
		file.worlds.push ( local );
		out.nodes.push ( made );

	}

	for ( int32_t n = 0; n < out.nodes.count ( ); n++ ) {

		int32_t parent = fbx_up ( file, file.models [ n ], fbx_class::MODEL );

		out.nodes [ n ].parent = parent >= 0 ? file.objects [ parent ].node : -1;

	}

	return fbx_worlds ( file, out, why );

}

bool models::fbx_worlds ( fbx_file& file, model& out, stock::text& why ) {

	stock::list < stock::matrix4 > locals = file.worlds;
	stock::list < stock::transform > rests;

	for ( const model_node& one : out.nodes )
		rests.push ( one.rest );

	for ( int32_t n = 0; n < out.nodes.count ( ); n++ ) {

		stock::matrix4 world = locals [ n ];
		int32_t depth = 0;

		for ( int32_t up = out.nodes [ n ].parent; up >= 0; up = out.nodes [ up ].parent ) {

			if ( ++depth > MODEL_DEPTH_MOST ) {

				why = stock::text ( "the nodes nest deeper than 64 or loop" );

				return false;

			}

			world = locals [ up ] * world;

		}

		model_node& one = out.nodes [ n ];

		file.worlds [ n ] = world;
		one.rest_world = model_world ( out.nodes, rests, n, 0 );

		if ( !stock::invert ( one.rest_world, one.rest_inverse ) )
			one.rest_inverse = stock::matrix4 ( );

	}

	return true;

}

void models::fbx_placing_read ( const fbx_file& file, int32_t object, fbx_placing& out ) {

	fbx_object_vector ( file, object, "Lcl Translation", out.move, false );
	fbx_object_vector ( file, object, "Lcl Rotation", out.turn, false );
	fbx_object_vector ( file, object, "Lcl Scaling", out.size, false );
	fbx_object_vector ( file, object, "RotationOffset", out.turn_offset, false );
	fbx_object_vector ( file, object, "RotationPivot", out.turn_pivot, false );
	fbx_object_vector ( file, object, "ScalingOffset", out.size_offset, false );
	fbx_object_vector ( file, object, "ScalingPivot", out.size_pivot, false );
	fbx_object_vector ( file, object, "GeometricTranslation", out.shape_move, false );
	fbx_object_vector ( file, object, "GeometricRotation", out.shape_turn, false );
	fbx_object_vector ( file, object, "GeometricScaling", out.shape_size, false );

	if ( fbx_object_whole ( file, object, "RotationActive", 0 ) == 0 )
		return;

	int64_t order = fbx_object_whole ( file, object, "RotationOrder", 0 );

	fbx_object_vector ( file, object, "PreRotation", out.pre, false );
	fbx_object_vector ( file, object, "PostRotation", out.post, false );
	out.order = order >= 0 && order <= 5 ? static_cast < int32_t > ( order ) : 0;

}

stock::matrix4 models::fbx_axis_turn ( int32_t axis, double degrees ) {

	stock::matrix4 made;
	double sine = 0.0;
	double cosine = 1.0;

	stock::sin_cos ( degrees * stock::radians_per_degree, sine, cosine );

	float s = static_cast < float > ( sine );
	float c = static_cast < float > ( cosine );

	if ( axis == 0 ) {

		made.columns [ 1 ] = { 0.0f, c, s, 0.0f };
		made.columns [ 2 ] = { 0.0f, -s, c, 0.0f };

	} else if ( axis == 1 ) {

		made.columns [ 0 ] = { c, 0.0f, -s, 0.0f };
		made.columns [ 2 ] = { s, 0.0f, c, 0.0f };

	} else {

		made.columns [ 0 ] = { c, s, 0.0f, 0.0f };
		made.columns [ 1 ] = { -s, c, 0.0f, 0.0f };

	}

	return made;

}

stock::matrix4 models::fbx_euler ( const double* degrees, int32_t order ) {

	const int32_t orders [ 6 ] [ 3 ] = { { 0, 1, 2 }, { 0, 2, 1 }, { 1, 2, 0 }, { 1, 0, 2 }, { 2, 0, 1 }, { 2, 1, 0 } };
	int32_t pick = order >= 0 && order < 6 ? order : 0;
	stock::matrix4 made;

	for ( int32_t k = 0; k < 3; k++ ) {

		int32_t axis = orders [ pick ] [ k ];

		if ( degrees [ axis ] != 0.0 )
			made = fbx_axis_turn ( axis, degrees [ axis ] ) * made;

	}

	return made;

}

stock::matrix4 models::fbx_offset ( const double* by, double sign ) {

	return stock::translation ( { static_cast < float > ( by [ 0 ] * sign ), static_cast < float > ( by [ 1 ] * sign ), static_cast < float > ( by [ 2 ] * sign ) } );

}

stock::matrix4 models::fbx_local ( const fbx_placing& placing, const double* move, const double* turn, const double* size ) {

	stock::matrix4 sizing = stock::scaling ( { static_cast < float > ( size [ 0 ] ), static_cast < float > ( size [ 1 ] ), static_cast < float > ( size [ 2 ] ) } );
	stock::matrix4 turning = fbx_offset ( placing.turn_offset, 1.0 ) * fbx_offset ( placing.turn_pivot, 1.0 ) * fbx_euler ( placing.pre, 0 ) * fbx_euler ( turn, placing.order ) * stock::transpose ( fbx_euler ( placing.post, 0 ) ) * fbx_offset ( placing.turn_pivot, -1.0 );
	stock::matrix4 scaled = fbx_offset ( placing.size_offset, 1.0 ) * fbx_offset ( placing.size_pivot, 1.0 ) * sizing * fbx_offset ( placing.size_pivot, -1.0 );

	return fbx_offset ( move, 1.0 ) * turning * scaled;

}

stock::matrix4 models::fbx_shape ( const fbx_placing& placing ) {

	stock::matrix4 sizing = stock::scaling ( { static_cast < float > ( placing.shape_size [ 0 ] ), static_cast < float > ( placing.shape_size [ 1 ] ), static_cast < float > ( placing.shape_size [ 2 ] ) } );

	return fbx_offset ( placing.shape_move, 1.0 ) * fbx_euler ( placing.shape_turn, 0 ) * sizing;

}

stock::matrix4 models::fbx_matrix_read ( const fbx_document& from, const fbx_value* array ) {

	stock::matrix4 made;

	if ( fbx_array_count ( array ) < 16 )
		return made;

	for ( int32_t c = 0; c < 4; c++ ) {

		float parts [ 4 ] = { 0.0f, 0.0f, 0.0f, 0.0f };

		for ( int32_t r = 0; r < 4; r++ ) {

			double value = fbx_real_at ( from, array, c * 4 + r );

			parts [ r ] = stock::is_finite ( value ) ? static_cast < float > ( value ) : 0.0f;

		}

		made.columns [ c ] = { parts [ 0 ], parts [ 1 ], parts [ 2 ], parts [ 3 ] };

	}

	return made;

}

stock::matrix4 models::fbx_to_lathe ( const fbx_file& file, const stock::matrix4& local ) {

	return file.turn * local * file.turn_back;

}

stock::transform models::fbx_split ( const stock::matrix4& local ) {

	stock::transform made;

	if ( stock::transform_from_matrix ( local, made ) )
		return made;

	made = stock::transform ( );
	made.position = { local.columns [ 3 ].x, local.columns [ 3 ].y, local.columns [ 3 ].z };

	for ( int32_t c = 0; c < 3; c++ ) {

		stock::vector3 axis = { local.columns [ c ].x, local.columns [ c ].y, local.columns [ c ].z };
		float length = stock::length ( axis );

		if ( c == 0 )
			made.scale.x = length;
		else if ( c == 1 )
			made.scale.y = length;
		else
			made.scale.z = length;

	}

	return made;

}