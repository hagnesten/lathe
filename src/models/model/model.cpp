#include "models/model/model.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/vectors/vectors.h"
#include "stock/strings/writer/writer.h"

void models::model_bounds ( model& made ) {

	for ( int32_t a = 0; a < 3; a++ ) {

		made.low [ a ] = made.vertices.empty ( ) ? 0.0f : made.vertices [ 0 ].position [ a ];
		made.high [ a ] = made.low [ a ];

	}

	for ( const model_vertex& one : made.vertices ) {

		for ( int32_t a = 0; a < 3; a++ ) {

			made.low [ a ] = stock::min ( made.low [ a ], one.position [ a ] );
			made.high [ a ] = stock::max ( made.high [ a ], one.position [ a ] );

		}

	}

}

void models::model_normals ( model& made, int32_t first_vertex, int32_t first_index ) {

	for ( int32_t v = first_vertex; v < made.vertices.count ( ); v++ )
		for ( int32_t a = 0; a < 3; a++ )
			made.vertices [ v ].normal [ a ] = 0.0f;

	for ( int32_t i = first_index; i + 2 < made.indices.count ( ); i += 3 ) {

		uint32_t corner [ 3 ] = { made.indices [ i ], made.indices [ i + 1 ], made.indices [ i + 2 ] };

		if ( corner [ 0 ] >= static_cast < uint32_t > ( made.vertices.count ( ) ) || corner [ 1 ] >= static_cast < uint32_t > ( made.vertices.count ( ) ) || corner [ 2 ] >= static_cast < uint32_t > ( made.vertices.count ( ) ) )
			continue;

		const float* a = made.vertices [ static_cast < int32_t > ( corner [ 0 ] ) ].position;
		const float* b = made.vertices [ static_cast < int32_t > ( corner [ 1 ] ) ].position;
		const float* c = made.vertices [ static_cast < int32_t > ( corner [ 2 ] ) ].position;
		stock::vector3 side_one = { b [ 0 ] - a [ 0 ], b [ 1 ] - a [ 1 ], b [ 2 ] - a [ 2 ] };
		stock::vector3 side_two = { c [ 0 ] - a [ 0 ], c [ 1 ] - a [ 1 ], c [ 2 ] - a [ 2 ] };
		stock::vector3 facing = stock::cross ( side_one, side_two );

		for ( int32_t k = 0; k < 3; k++ ) {

			model_vertex& one = made.vertices [ static_cast < int32_t > ( corner [ k ] ) ];

			one.normal [ 0 ] += facing.x;
			one.normal [ 1 ] += facing.y;
			one.normal [ 2 ] += facing.z;

		}

	}

	for ( int32_t v = first_vertex; v < made.vertices.count ( ); v++ ) {

		model_vertex& one = made.vertices [ v ];
		float length = stock::sqrt ( one.normal [ 0 ] * one.normal [ 0 ] + one.normal [ 1 ] * one.normal [ 1 ] + one.normal [ 2 ] * one.normal [ 2 ] );

		if ( length < MODEL_FLAT_NORMAL ) {

			one.normal [ 0 ] = 0.0f;
			one.normal [ 1 ] = 1.0f;
			one.normal [ 2 ] = 0.0f;

			continue;

		}

		for ( int32_t a = 0; a < 3; a++ )
			one.normal [ a ] /= length;

	}

}

void models::model_tangents ( model& made, int32_t first_vertex, int32_t first_index ) {

	stock::list < float > along;
	stock::list < float > across;
	int32_t count = made.vertices.count ( ) - first_vertex;

	if ( count <= 0 )
		return;

	along.fill ( count * 3, 0.0f );
	across.fill ( count * 3, 0.0f );

	for ( int32_t i = first_index; i + 2 < made.indices.count ( ); i += 3 ) {

		int32_t corner [ 3 ] = { static_cast < int32_t > ( made.indices [ i ] ), static_cast < int32_t > ( made.indices [ i + 1 ] ), static_cast < int32_t > ( made.indices [ i + 2 ] ) };

		if ( corner [ 0 ] < first_vertex || corner [ 1 ] < first_vertex || corner [ 2 ] < first_vertex || corner [ 0 ] >= made.vertices.count ( ) || corner [ 1 ] >= made.vertices.count ( ) || corner [ 2 ] >= made.vertices.count ( ) )
			continue;

		const model_vertex& a = made.vertices [ corner [ 0 ] ];
		const model_vertex& b = made.vertices [ corner [ 1 ] ];
		const model_vertex& c = made.vertices [ corner [ 2 ] ];
		float e1 [ 3 ] = { b.position [ 0 ] - a.position [ 0 ], b.position [ 1 ] - a.position [ 1 ], b.position [ 2 ] - a.position [ 2 ] };
		float e2 [ 3 ] = { c.position [ 0 ] - a.position [ 0 ], c.position [ 1 ] - a.position [ 1 ], c.position [ 2 ] - a.position [ 2 ] };
		float du1 = b.uv [ 0 ] - a.uv [ 0 ];
		float dv1 = b.uv [ 1 ] - a.uv [ 1 ];
		float du2 = c.uv [ 0 ] - a.uv [ 0 ];
		float dv2 = c.uv [ 1 ] - a.uv [ 1 ];
		float area = du1 * dv2 - du2 * dv1;

		if ( stock::abs ( area ) < MODEL_FLAT_NORMAL )
			continue;

		float r = 1.0f / area;

		for ( int32_t k = 0; k < 3; k++ ) {

			int32_t at = ( corner [ k ] - first_vertex ) * 3;

			for ( int32_t axis = 0; axis < 3; axis++ ) {

				along [ at + axis ] += ( e1 [ axis ] * dv2 - e2 [ axis ] * dv1 ) * r;
				across [ at + axis ] += ( e2 [ axis ] * du1 - e1 [ axis ] * du2 ) * r;

			}

		}

	}

	for ( int32_t v = 0; v < count; v++ ) {

		model_vertex& one = made.vertices [ first_vertex + v ];
		stock::vector3 n = { one.normal [ 0 ], one.normal [ 1 ], one.normal [ 2 ] };
		stock::vector3 t = { along [ v * 3 ], along [ v * 3 + 1 ], along [ v * 3 + 2 ] };
		stock::vector3 b = { across [ v * 3 ], across [ v * 3 + 1 ], across [ v * 3 + 2 ] };
		stock::vector3 flat = t - n * stock::dot ( n, t );

		if ( stock::length ( flat ) < MODEL_FLAT_NORMAL ) {

			flat = stock::abs ( n.x ) < 0.9f ? stock::cross ( { 1.0f, 0.0f, 0.0f }, n ) : stock::cross ( { 0.0f, 1.0f, 0.0f }, n );
			flat = stock::cross ( n, flat );

		}

		flat = stock::normalize ( flat );
		one.tangent [ 0 ] = flat.x;
		one.tangent [ 1 ] = flat.y;
		one.tangent [ 2 ] = flat.z;
		one.tangent [ 3 ] = stock::dot ( stock::cross ( n, flat ), b ) < 0.0f ? -1.0f : 1.0f;

	}

}

void models::model_place ( model& made, int32_t first_vertex, const stock::matrix4& world ) {

	stock::matrix3 turning;
	stock::matrix3 bending = stock::upper ( world );
	float mirrored = stock::determinant ( bending ) < 0.0f ? -1.0f : 1.0f;

	if ( !stock::normal_matrix ( world, turning ) )
		turning = bending;

	for ( int32_t v = first_vertex; v < made.vertices.count ( ); v++ ) {

		model_vertex& one = made.vertices [ v ];
		stock::vector3 placed = stock::transform_point ( world, { one.position [ 0 ], one.position [ 1 ], one.position [ 2 ] } );
		stock::vector3 facing = stock::normalize ( turning * stock::vector3 { one.normal [ 0 ], one.normal [ 1 ], one.normal [ 2 ] } );
		stock::vector3 along = stock::normalize ( bending * stock::vector3 { one.tangent [ 0 ], one.tangent [ 1 ], one.tangent [ 2 ] } );

		one.position [ 0 ] = placed.x;
		one.position [ 1 ] = placed.y;
		one.position [ 2 ] = placed.z;
		one.normal [ 0 ] = facing.x;
		one.normal [ 1 ] = facing.y;
		one.normal [ 2 ] = facing.z;
		one.tangent [ 0 ] = along.x;
		one.tangent [ 1 ] = along.y;
		one.tangent [ 2 ] = along.z;
		one.tangent [ 3 ] *= mirrored;

	}

}

stock::vector3 models::model_bend ( const stock::matrix3& turning, stock::vector3 normal, stock::vector3 bend ) {

	float length = stock::length ( turning * normal );

	return length > 0.0f ? turning * bend / length : turning * bend;

}

int32_t models::model_clip_find ( const model& made, const stock::text& name ) {

	if ( name.empty ( ) )
		return made.clips.empty ( ) ? -1 : 0;

	for ( int32_t i = 0; i < made.clips.count ( ); i++ )
		if ( made.clips [ i ].name == name )
			return i;

	return -1;

}

int32_t models::model_channel_parts ( const model_channel& channel ) {

	if ( channel.parts > 0 )
		return channel.parts;

	return channel.path == MODEL_TURN ? 4 : channel.path == MODEL_WEIGHTS ? 1 : 3;

}

void models::model_sample ( const model_channel& channel, float time, float* out ) {

	int32_t parts = model_channel_parts ( channel );
	bool turning = channel.path == MODEL_TURN;
	int32_t keys = channel.times.count ( );
	int32_t stride = channel.blend == MODEL_CUBIC ? parts * 3 : parts;
	int32_t middle = channel.blend == MODEL_CUBIC ? parts : 0;

	if ( keys == 0 || channel.values.count ( ) < keys * stride )
		return;

	if ( keys == 1 || time <= channel.times [ 0 ] ) {

		for ( int32_t c = 0; c < parts; c++ )
			out [ c ] = channel.values [ middle + c ];

		return;

	}

	if ( time >= channel.times [ keys - 1 ] ) {

		for ( int32_t c = 0; c < parts; c++ )
			out [ c ] = channel.values [ ( keys - 1 ) * stride + middle + c ];

		return;

	}

	int32_t low = 0;
	int32_t high = keys - 1;

	while ( high - low > 1 ) {

		int32_t half = ( low + high ) / 2;

		if ( channel.times [ half ] <= time )
			low = half;
		else
			high = half;

	}

	float gap = channel.times [ high ] - channel.times [ low ];
	float s = gap > 0.0f ? ( time - channel.times [ low ] ) / gap : 0.0f;
	const float* from = channel.values.data ( ) + low * stride + middle;
	const float* to = channel.values.data ( ) + high * stride + middle;

	if ( channel.blend == MODEL_STEP ) {

		for ( int32_t c = 0; c < parts; c++ )
			out [ c ] = from [ c ];

		return;

	}

	if ( channel.blend == MODEL_CUBIC ) {

		const float* leaving = channel.values.data ( ) + low * stride + parts * 2;
		const float* arriving = channel.values.data ( ) + high * stride;
		float s2 = s * s;
		float s3 = s2 * s;

		for ( int32_t c = 0; c < parts; c++ )
			out [ c ] = ( 2.0f * s3 - 3.0f * s2 + 1.0f ) * from [ c ] + ( s3 - 2.0f * s2 + s ) * gap * leaving [ c ] + ( -2.0f * s3 + 3.0f * s2 ) * to [ c ] + ( s3 - s2 ) * gap * arriving [ c ];

	} else if ( turning ) {

		stock::quaternion a = { from [ 0 ], from [ 1 ], from [ 2 ], from [ 3 ] };
		stock::quaternion b = { to [ 0 ], to [ 1 ], to [ 2 ], to [ 3 ] };
		stock::quaternion turned = stock::slerp ( a, b, s );

		out [ 0 ] = turned.x;
		out [ 1 ] = turned.y;
		out [ 2 ] = turned.z;
		out [ 3 ] = turned.w;

		return;

	} else {

		for ( int32_t c = 0; c < parts; c++ )
			out [ c ] = from [ c ] + ( to [ c ] - from [ c ] ) * s;

	}

	if ( turning ) {

		float length = stock::sqrt ( out [ 0 ] * out [ 0 ] + out [ 1 ] * out [ 1 ] + out [ 2 ] * out [ 2 ] + out [ 3 ] * out [ 3 ] );

		for ( int32_t c = 0; c < 4 && length > 0.0f; c++ )
			out [ c ] /= length;

	}

}

int32_t models::model_morph_vertex ( const model_morph& morph, int32_t point ) {

	return morph.points.empty ( ) ? morph.first_vertex + point : morph.points [ point ];

}

void models::model_locals ( const stock::list < model_node >& nodes, const model_clip* clip, float time, stock::list < stock::transform >& out ) {

	out.clear ( );

	for ( const model_node& one : nodes )
		out.push ( one.rest );

	for ( int32_t c = 0; clip && c < clip->channels.count ( ); c++ ) {

		const model_channel& channel = clip->channels [ c ];
		float value [ 4 ] = { 0.0f, 0.0f, 0.0f, 1.0f };

		if ( channel.node < 0 || channel.node >= out.count ( ) || channel.path == MODEL_WEIGHTS )
			continue;

		model_sample ( channel, time, value );

		stock::transform& local = out [ channel.node ];

		if ( channel.path == MODEL_MOVE )
			local.position = { value [ 0 ], value [ 1 ], value [ 2 ] };
		else if ( channel.path == MODEL_TURN )
			local.rotation = { value [ 0 ], value [ 1 ], value [ 2 ], value [ 3 ] };
		else
			local.scale = { value [ 0 ], value [ 1 ], value [ 2 ] };

	}

}

void models::model_pose ( const stock::list < model_node >& nodes, const model_clip* clip, float time, stock::list < stock::matrix4 >& deltas ) {

	stock::list < stock::transform > locals;

	model_locals ( nodes, clip, time, locals );
	model_deltas ( nodes, locals, deltas );

}

void models::model_deltas ( const stock::list < model_node >& nodes, const stock::list < stock::transform >& locals, stock::list < stock::matrix4 >& deltas ) {

	model_worlds ( nodes, locals, deltas );

	for ( int32_t i = 0; i < deltas.count ( ); i++ )
		deltas [ i ] = deltas [ i ] * nodes [ i ].rest_inverse;

}

void models::model_worlds ( const stock::list < model_node >& nodes, const stock::list < stock::transform >& locals, stock::list < stock::matrix4 >& out ) {

	stock::list < uint8_t > done;

	out.clear ( );

	if ( locals.count ( ) != nodes.count ( ) )
		return;

	out.resize ( nodes.count ( ) );
	done.fill ( nodes.count ( ), 0 );

	for ( int32_t i = 0; i < nodes.count ( ); i++ )
		model_world_fill ( nodes, locals, i, 0, out, done );

}

void models::model_world_fill ( const stock::list < model_node >& nodes, const stock::list < stock::transform >& locals, int32_t node, int32_t depth, stock::list < stock::matrix4 >& out, stock::list < uint8_t >& done ) {

	if ( done [ node ] )
		return;

	int32_t parent = nodes [ node ].parent;
	stock::matrix4 local = stock::transform_matrix ( locals [ node ] );

	if ( parent >= 0 && parent < nodes.count ( ) && depth < MODEL_DEPTH_MOST ) {

		model_world_fill ( nodes, locals, parent, depth + 1, out, done );
		out [ node ] = out [ parent ] * local;

	} else {

		out [ node ] = local;

	}

	done [ node ] = 1;

}

int32_t models::model_weight_firsts ( const stock::list < model_node >& nodes, stock::list < int32_t >& out ) {

	int32_t total = 0;

	out.clear ( );

	for ( const model_node& one : nodes ) {

		out.push ( one.weights.empty ( ) ? -1 : total );
		total += one.weights.count ( );

	}

	return total;

}

void models::model_weights ( const stock::list < model_node >& nodes, const model_clip* clip, float time, stock::list < float >& out ) {

	stock::list < int32_t > firsts;
	float value [ MODEL_MORPHS_MOST * 3 ] = { };

	out.clear ( );
	model_weight_firsts ( nodes, firsts );

	for ( const model_node& one : nodes )
		out.add ( one.weights.data ( ), one.weights.count ( ) );

	for ( int32_t c = 0; clip && c < clip->channels.count ( ); c++ ) {

		const model_channel& channel = clip->channels [ c ];

		if ( channel.path != MODEL_WEIGHTS || channel.node < 0 || channel.node >= nodes.count ( ) || firsts [ channel.node ] < 0 )
			continue;

		int32_t parts = stock::min ( model_channel_parts ( channel ), nodes [ channel.node ].weights.count ( ) );

		if ( parts > MODEL_MORPHS_MOST )
			continue;

		model_sample ( channel, time, value );

		for ( int32_t p = 0; p < parts; p++ )
			out [ firsts [ channel.node ] + p ] = value [ p ];

	}

}

stock::matrix4 models::model_world ( const stock::list < model_node >& nodes, const stock::list < stock::transform >& locals, int32_t node, int32_t depth ) {

	stock::matrix4 local = stock::transform_matrix ( locals [ node ] );
	int32_t parent = nodes [ node ].parent;

	if ( parent < 0 || parent >= nodes.count ( ) || depth >= MODEL_DEPTH_MOST )
		return local;

	return model_world ( nodes, locals, parent, depth + 1 ) * local;

}

void models::model_skin_matrices ( const model_skin& skin, const stock::list < model_node >& nodes, const stock::list < stock::matrix4 >& deltas, stock::list < stock::matrix4 >& out ) {

	out.clear ( );

	for ( int32_t j = 0; j < skin.joints.count ( ); j++ ) {

		int32_t node = skin.joints [ j ];
		stock::matrix4 world;

		if ( node >= 0 && node < nodes.count ( ) )
			world = node < deltas.count ( ) ? deltas [ node ] * nodes [ node ].rest_world : nodes [ node ].rest_world;

		out.push ( j < skin.inverse_binds.count ( ) ? world * skin.inverse_binds [ j ] : world );

	}

}

void models::model_skin_vertex ( const model_bind& bind, const stock::list < stock::matrix4 >& joints, model_vertex& out ) {

	stock::matrix4 blended;
	float total = 0.0f;

	for ( int32_t c = 0; c < 4; c++ )
		blended.columns [ c ] = { 0.0f, 0.0f, 0.0f, 0.0f };

	for ( int32_t k = 0; k < MODEL_INFLUENCES; k++ ) {

		float weight = bind.weights [ k ];
		int32_t joint = bind.joints [ k ];

		if ( !( weight > 0.0f ) || joint < 0 || joint >= joints.count ( ) )
			continue;

		const stock::matrix4& one = joints [ joint ];

		for ( int32_t c = 0; c < 4; c++ ) {

			blended.columns [ c ].x += one.columns [ c ].x * weight;
			blended.columns [ c ].y += one.columns [ c ].y * weight;
			blended.columns [ c ].z += one.columns [ c ].z * weight;
			blended.columns [ c ].w += one.columns [ c ].w * weight;

		}

		total += weight;

	}

	if ( !( total > 0.0f ) )
		blended = stock::matrix4 ( );

	stock::matrix3 bending = stock::upper ( blended );
	stock::matrix3 turning;

	if ( !stock::normal_matrix ( blended, turning ) )
		turning = bending;

	stock::vector3 placed = stock::transform_point ( blended, { bind.position [ 0 ], bind.position [ 1 ], bind.position [ 2 ] } );
	stock::vector3 facing = stock::normalize ( turning * stock::vector3 { bind.normal [ 0 ], bind.normal [ 1 ], bind.normal [ 2 ] } );
	stock::vector3 along = stock::normalize ( bending * stock::vector3 { bind.tangent [ 0 ], bind.tangent [ 1 ], bind.tangent [ 2 ] } );

	out.position [ 0 ] = placed.x;
	out.position [ 1 ] = placed.y;
	out.position [ 2 ] = placed.z;
	out.normal [ 0 ] = facing.x;
	out.normal [ 1 ] = facing.y;
	out.normal [ 2 ] = facing.z;
	out.tangent [ 0 ] = along.x;
	out.tangent [ 1 ] = along.y;
	out.tangent [ 2 ] = along.z;
	out.tangent [ 3 ] = stock::determinant ( bending ) < 0.0f ? -bind.tangent [ 3 ] : bind.tangent [ 3 ];

}

void models::model_skin_rest ( model& made ) {

	stock::list < stock::list < stock::matrix4 > > rest;
	stock::list < stock::matrix4 > none;

	for ( const model_skin& skin : made.skins ) {

		stock::list < stock::matrix4 > joints;

		model_skin_matrices ( skin, made.nodes, none, joints );
		rest.push ( joints );

	}

	for ( int32_t v = 0; v < made.binds.count ( ) && v < made.vertices.count ( ); v++ ) {

		int32_t skin = made.binds [ v ].skin;

		if ( skin >= 0 && skin < rest.count ( ) )
			model_skin_vertex ( made.binds [ v ], rest [ skin ], made.vertices [ v ] );

	}

}

void models::model_influences_keep ( int32_t* joints, float* weights, int32_t count ) {

	for ( int32_t i = 0; i < count; i++ ) {

		int32_t best = i;

		for ( int32_t k = i + 1; k < count; k++ )
			if ( weights [ k ] > weights [ best ] )
				best = k;

		int32_t joint = joints [ i ];
		float weight = weights [ i ];

		joints [ i ] = joints [ best ];
		weights [ i ] = weights [ best ];
		joints [ best ] = joint;
		weights [ best ] = weight;

	}

	float total = 0.0f;

	for ( int32_t i = 0; i < MODEL_INFLUENCES && i < count; i++ )
		total += stock::max ( weights [ i ], 0.0f );

	for ( int32_t i = 0; i < MODEL_INFLUENCES && i < count; i++ )
		weights [ i ] = total > 0.0f ? stock::max ( weights [ i ], 0.0f ) / total : ( i == 0 ? 1.0f : 0.0f );

}

bool models::model_valid ( const model& made, stock::text& why ) {

	if ( made.vertices.empty ( ) || made.indices.empty ( ) || made.indices.count ( ) % 3 != 0 ) {

		why = stock::text ( "the model has no whole triangles" );

		return false;

	}

	for ( uint32_t index : made.indices ) {

		if ( index >= static_cast < uint32_t > ( made.vertices.count ( ) ) ) {

			why = stock::writer ( ).add ( "an index names vertex " ).natural ( index ).add ( " of " ).number ( made.vertices.count ( ) ).take ( );

			return false;

		}

	}

	for ( const model_part& one : made.parts ) {

		if ( one.first_index < 0 || one.index_count < 0 || one.first_index + one.index_count > made.indices.count ( ) ) {

			why = stock::text ( "a part reaches past the indices" );

			return false;

		}

	}

	return true;

}

stock::transform models::model_split ( const stock::matrix4& local ) {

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