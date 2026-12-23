#include "models/shelling/shelling.h"
#include "models/embedding/embedding.h"
#include "models/facets/facets.h"
#include "stock/codecs/hashing/hashing.h"
#include "stock/containers/lookup/lookup.h"
#include "stock/essentials/basics/basics.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/vectors/vectors.h"
#include "stock/memory/bytes/bytes.h"

bool models::shell_check ( const model& from, stock::text& why ) {

	for ( const model_part& part : from.parts ) {

		bool inside = part.first_index >= 0 && part.index_count >= 0 && part.index_count <= from.indices.count ( ) - part.first_index;

		for ( int32_t i = 0; inside && i < part.index_count; i++ )
			inside = from.indices [ part.first_index + i ] < static_cast < uint32_t > ( from.vertices.count ( ) );

		if ( inside )
			continue;

		why = stock::text ( "the model names a point it does not have" );

		return false;

	}

	return true;

}

bool models::shell_bent ( const model& from, int32_t skin ) {

	return skin >= 0 && skin < from.skins.count ( ) && from.binds.count ( ) == from.vertices.count ( );

}

void models::shell_plan_make ( const model& from, shell_plan& out ) {

	stock::list < stock::transform > locals;

	out.from = &from;

	for ( const model_node& node : from.nodes )
		locals.push ( node.rest );

	model_worlds ( from.nodes, locals, out.worlds );

	for ( const stock::matrix4& world : out.worlds ) {

		stock::matrix4 back;

		if ( !stock::invert ( world, back ) )
			back = stock::matrix4 ( );

		out.backs.push ( back );

	}

	for ( int32_t p = 0; p < from.parts.count ( ); p++ ) {

		const model_part& part = from.parts [ p ];
		int32_t node = part.node >= 0 && part.node < from.nodes.count ( ) ? part.node : -1;
		int32_t skin = shell_bent ( from, part.skin ) ? part.skin : -1;
		int32_t found = -1;
		int32_t look = -1;

		if ( part.index_count < 3 )
			continue;

		for ( int32_t g = 0; g < out.groups.count ( ); g++ )
			if ( out.groups [ g ].node == node && out.groups [ g ].skin == skin )
				found = g;

		for ( int32_t m = 0; m < out.looks.count ( ) && look < 0; m++ )
			if ( embedding_same_look ( from.parts [ out.looks [ m ] ], part ) )
				look = m;

		if ( look < 0 ) {

			look = out.looks.count ( );
			out.looks.push ( p );

		}

		if ( found < 0 ) {

			shell_group made;

			found = out.groups.count ( );
			made.node = node;
			made.skin = skin;
			out.groups.push ( stock::move ( made ) );

		}

		out.groups [ found ].parts.push ( p );

		if ( out.groups [ found ].looks.find ( look ) < 0 )
			out.groups [ found ].looks.push ( look );

	}

	if ( !from.morphs.empty ( ) )
		out.shapes.fill ( from.vertices.count ( ), 0 );

	for ( const model_morph& morph : from.morphs )
		for ( int32_t i = 0; i < morph.count && morph.first_vertex + i < out.shapes.count ( ); i++ ) {

			float row [ 6 ] = { morph.positions [ i * 3 ], morph.positions [ i * 3 + 1 ], morph.positions [ i * 3 + 2 ], 0.0f, 0.0f, 0.0f };
			uint64_t& shape = out.shapes [ morph.first_vertex + i ];

			for ( int32_t k = 0; k < 3 && !morph.normals.empty ( ); k++ )
				row [ 3 + k ] = morph.normals [ i * 3 + k ];

			shape = stock::hash_bytes ( row, sizeof ( row ), stock::hash_fold ( shape + 1, static_cast < uint64_t > ( morph.target ) + 1 ) );

		}

}

void models::shell_make ( const shell_plan& plan, const shell_group& group, shell& out ) {

	const model& from = *plan.from;
	stock::matrix4 back = group.node < 0 ? stock::matrix4 ( ) : plan.backs [ group.node ];
	bool mirrored = stock::determinant ( back ) < 0.0f;
	stock::lookup seen;
	stock::list < int32_t > chain;
	stock::list < uint32_t > ring;

	out.point_of.fill ( from.vertices.count ( ), -1 );

	for ( int32_t p : group.parts ) {

		const model_part& part = from.parts [ p ];

		bool whole = facets_whole ( part );
		int32_t face = 0;
		int32_t slot = 0;

		while ( slot < group.looks.count ( ) - 1 && !embedding_same_look ( from.parts [ plan.looks [ group.looks [ slot ] ] ], part ) )
			slot++;

		for ( int32_t i = 0; i + 2 < part.index_count; ) {

			const uint32_t* corners = from.indices.data ( ) + part.first_index + i;
			int32_t triangles = whole ? part.faces [ face++ ] : 1;
			bool ringed = triangles > 1 && facets_outline ( corners, triangles, ring );

			for ( int32_t t = 0; t < ( ringed ? 1 : triangles ); t++ ) {

				const uint32_t* one = ringed ? ring.data ( ) : corners + t * 3;
				int32_t count = ringed ? ring.count ( ) : 3;

				for ( int32_t k = 0; k < count; k++ )
					out.corners.push ( static_cast < int32_t > ( one [ mirrored && k > 0 ? count - k : k ] ) );

				out.faces.push ( count );
				out.slots.push ( slot );

			}

			i += triangles * 3;

		}

	}

	for ( int32_t v : out.corners ) {

		shell_point made;

		if ( out.point_of [ v ] >= 0 )
			continue;

		const float* place = group.skin >= 0 ? from.binds [ v ].position : from.vertices [ v ].position;

		for ( int32_t k = 0; k < 3; k++ )
			made.place [ k ] = place [ k ];

		for ( int32_t k = 0; group.skin >= 0 && k < MODEL_INFLUENCES; k++ ) {

			made.weights [ k ] = from.binds [ v ].weights [ k ];
			made.joints [ k ] = made.weights [ k ] > 0.0f ? from.binds [ v ].joints [ k ] : 0;

		}

		if ( !plan.shapes.empty ( ) ) {

			made.shape_low = static_cast < uint32_t > ( plan.shapes [ v ] );
			made.shape_high = static_cast < uint32_t > ( plan.shapes [ v ] >> 32 );

		}

		uint64_t key = stock::hash_bytes ( &made, sizeof ( made ) );
		int32_t head = stock::lookup_find ( seen, key );
		int32_t found = head;

		while ( found >= 0 && !stock::bytes_equal ( &out.points [ found ], &made, sizeof ( made ) ) )
			found = chain [ found ];

		if ( found < 0 ) {

			found = out.points.count ( );
			out.points.push ( made );
			chain.push ( head );
			stock::lookup_set ( seen, key, found );

		}

		out.point_of [ v ] = found;
		out.used.push ( v );

	}

	for ( shell_point& point : out.points ) {

		stock::vector3 local = stock::transform_point ( back, { point.place [ 0 ], point.place [ 1 ], point.place [ 2 ] } );

		point.place [ 0 ] = local.x;
		point.place [ 1 ] = local.y;
		point.place [ 2 ] = local.z;

	}

}

void models::shell_shape_make ( const shell_plan& plan, const shell& made, int32_t space, int32_t node, int32_t target, shell_shape& out ) {

	stock::matrix3 straight = space < 0 ? stock::matrix3 ( ) : stock::upper ( plan.backs [ space ] );
	stock::matrix3 turning = space < 0 ? stock::matrix3 ( ) : stock::transpose ( stock::upper ( plan.worlds [ space ] ) );
	stock::list < uint8_t > given;

	out = shell_shape ( );
	given.fill ( made.points.count ( ), 0 );

	for ( const model_morph& morph : plan.from->morphs )
		for ( int32_t i = 0; morph.node == node && morph.target == target && i < morph.count; i++ ) {

			int32_t v = morph.first_vertex + i;
			int32_t point = v < made.point_of.count ( ) ? made.point_of [ v ] : -1;
			stock::vector3 bend;

			if ( point < 0 || given [ point ] )
				continue;

			stock::vector3 move = straight * stock::vector3 { morph.positions [ i * 3 ], morph.positions [ i * 3 + 1 ], morph.positions [ i * 3 + 2 ] };

			if ( !morph.normals.empty ( ) ) {

				const float* normal = morph.bound ? plan.from->binds [ v ].normal : plan.from->vertices [ v ].normal;

				bend = model_bend ( turning, { normal [ 0 ], normal [ 1 ], normal [ 2 ] }, { morph.normals [ i * 3 ], morph.normals [ i * 3 + 1 ], morph.normals [ i * 3 + 2 ] } );

			}

			if ( stock::length_squared ( move ) == 0.0f && stock::length_squared ( bend ) == 0.0f )
				continue;

			const float row [ 6 ] = { move.x, move.y, move.z, bend.x, bend.y, bend.z };

			given [ point ] = 1;
			out.points.push ( point );

			for ( int32_t k = 0; k < 3; k++ ) {

				out.moves.push ( row [ k ] );
				out.bends.push ( row [ 3 + k ] );

			}

		}

}

void models::shell_times ( const model_channel& channel, bool turns_bend, stock::list < float >& out ) {

	int32_t parts = model_channel_parts ( channel );
	bool bent = channel.blend == MODEL_CUBIC || ( turns_bend && channel.blend == MODEL_LINEAR && channel.path == MODEL_TURN );

	for ( int32_t i = 0; i < channel.times.count ( ); i++ ) {

		out.push ( channel.times [ i ] );

		if ( !bent || i + 1 >= channel.times.count ( ) )
			continue;

		float gap = channel.times [ i + 1 ] - channel.times [ i ];
		bool still = channel.blend == MODEL_LINEAR && channel.values.count ( ) >= ( i + 2 ) * parts && stock::bytes_equal ( channel.values.data ( ) + i * parts, channel.values.data ( ) + ( i + 1 ) * parts, static_cast < int64_t > ( parts ) * 4 );
		float pieces = still ? 1.0f : stock::ceil ( gap * SHELL_FRAMES - 0.001f );

		for ( int32_t p = 1; static_cast < float > ( p ) < pieces && out.count ( ) < SHELL_KEYS_MOST; p++ )
			out.push ( channel.times [ i ] + gap * static_cast < float > ( p ) / pieces );

	}

}