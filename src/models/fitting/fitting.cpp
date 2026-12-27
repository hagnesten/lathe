#include "models/fitting/fitting.h"
#include "models/fixtures/fixtures.h"
#include "models/joining/joining.h"
#include "models/rounding/rounding.h"
#include "models/thinning/thinning.h"
#include "stock/math/inverse_trigonometry/inverse_trigonometry.h"
#include "stock/math/trigonometry/trigonometry.h"
#include "stock/containers/sorting/sorting.h"
#include "stock/math/scalar/scalar.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/writer/writer.h"

models::fitting models::fitting_of ( const stock::list < content::settled_setting >& settled ) {

	const float scales [ ] = { 1.0f, 0.001f, 0.01f, 0.0254f, 0.1f, 0.3048f, 2.0f, 10.0f, 100.0f, 1000.0f };
	const float smooths [ ] = { -1.0f, 0.0f, 30.0f, 45.0f, 60.0f, 80.0f, 180.0f };
	const float shares [ ] = { 1.0f, 0.75f, 0.5f, 0.25f, 0.1f, 0.05f, 0.02f };
	const float half = 0.70710678f;
	fitting made;

	for ( const content::settled_setting& one : settled ) {

		stock::text name ( one.rule->name );
		int32_t option = content::known_option ( *one.rule, one.value.get ( ) );

		if ( option <= 0 )
			continue;

		if ( name == "scale" )
			made.scale = scales [ option ];
		else if ( name == "up" )
			made.turn = option == 1 ? stock::quaternion { 0.0f, 0.0f, half, half } : stock::quaternion { -half, 0.0f, 0.0f, half };
		else if ( name == "origin" )
			made.origin = option == 1 ? fitting_origin::CENTER : fitting_origin::BASE;
		else if ( name == "normals" )
			made.smooth = smooths [ option ];
		else if ( name == "over" )
			made.over = true;
		else if ( name == "clips" )
			made.clips = false;
		else if ( name == "triangles" )
			made.share = shares [ option ];
		else if ( name == "join" )
			made.join = true;
		else if ( name == "round" )
			made.round = option;
		else if ( name == "keep_faces" )
			made.faces = true;
		else if ( name == "flakes" )
			made.flakes = true;
		else if ( name == "far" )
			made.far = option == 1 ? FITTING_FAR_SMALL : FITTING_FAR_LARGE;

	}

	return made;

}

void models::fitting_apply ( model& made, const fitting& wanted ) {

	if ( !wanted.clips )
		made.clips.clear ( );

	if ( wanted.join )
		joining_apply ( made );

	if ( wanted.round > 0 && !rounding_apply ( made, wanted.round ) )
		made.remark = stock::writer ( ).add ( made.remark ).add ( made.remark.empty ( ) ? "" : "; " ).add ( "it has too many faces to round its shape" ).add ( wanted.round > 1 ? " that often" : "" ).take ( );

	for ( model_part& part : made.parts )
		if ( !wanted.faces )
			part.faces.clear ( );

	thinning_apply ( made, wanted.share );

	if ( wanted.smooth >= 0.0f )
		fitting_smooth ( made, wanted.smooth );

	if ( wanted.over )
		fitting_turn_over ( made );

	if ( wanted.turn.w != 1.0f || wanted.scale != 1.0f )
		fitting_place ( made, wanted.scale, wanted.turn, stock::vector3 ( ) );

	model_bounds ( made );

	if ( wanted.origin == fitting_origin::FILE )
		return;

	stock::vector3 low = fitting_read ( made.low );
	stock::vector3 middle = ( low + fitting_read ( made.high ) ) * 0.5f;

	if ( wanted.origin == fitting_origin::BASE )
		middle.y = low.y;

	fitting_place ( made, 1.0f, stock::quaternion ( ), -middle );
	model_bounds ( made );

}

void models::fitting_place ( model& made, float scale, stock::quaternion turn, stock::vector3 offset ) {

	for ( model_vertex& one : made.vertices ) {

		fitting_write ( one.position, stock::rotate ( turn, fitting_read ( one.position ) ) * scale + offset );
		fitting_write ( one.normal, stock::rotate ( turn, fitting_read ( one.normal ) ) );
		fitting_write ( one.tangent, stock::rotate ( turn, fitting_read ( one.tangent ) ) );

	}

	for ( model_bind& one : made.binds )
		fitting_write ( one.position, fitting_read ( one.position ) * scale );

	for ( model_skin& skin : made.skins )
		for ( stock::matrix4& bind : skin.inverse_binds )
			fitting_stretch ( bind, scale );

	for ( model_clip& clip : made.clips )
		for ( model_channel& channel : clip.channels )
			fitting_place_channel ( channel, channel.node >= 0 && channel.node < made.nodes.count ( ) && made.nodes [ channel.node ].parent < 0, scale, turn, offset );

	for ( model_morph& morph : made.morphs ) {

		for ( int32_t i = 0; i + 2 < morph.positions.count ( ); i += 3 ) {

			stock::vector3 moved = fitting_read ( morph.positions.data ( ) + i ) * scale;

			fitting_write ( morph.positions.data ( ) + i, morph.bound ? moved : stock::rotate ( turn, moved ) );

		}

		for ( int32_t i = 0; !morph.bound && i + 2 < morph.normals.count ( ); i += 3 )
			fitting_write ( morph.normals.data ( ) + i, stock::rotate ( turn, fitting_read ( morph.normals.data ( ) + i ) ) );

	}

	fitting_place_nodes ( made, scale, turn, offset );
	fixture_scale ( made, scale );

}

void models::fitting_place_nodes ( model& made, float scale, stock::quaternion turn, stock::vector3 offset ) {

	stock::matrix4 placed = stock::translation ( offset ) * stock::rotation ( turn );

	for ( model_node& node : made.nodes ) {

		stock::matrix4 back;

		node.rest.position = node.rest.position * scale;
		fitting_stretch ( node.matrix, scale );
		fitting_stretch ( node.rest_world, scale );
		node.rest_world = placed * node.rest_world;

		if ( stock::invert ( node.rest_world, back ) )
			node.rest_inverse = back;

		if ( node.parent >= 0 )
			continue;

		node.rest.position = stock::rotate ( turn, node.rest.position ) + offset;
		node.rest.rotation = turn * node.rest.rotation;
		node.matrix = placed * node.matrix;

	}

}

void models::fitting_place_channel ( model_channel& channel, bool root, float scale, stock::quaternion turn, stock::vector3 offset ) {

	bool cubic = channel.blend == MODEL_CUBIC;

	for ( int32_t i = 0; channel.path == MODEL_MOVE && i + 2 < channel.values.count ( ); i += 3 ) {

		stock::vector3 moved = fitting_read ( channel.values.data ( ) + i ) * scale;

		if ( root )
			moved = stock::rotate ( turn, moved );

		if ( root && ( !cubic || i / 3 % 3 == 1 ) )
			moved = moved + offset;

		fitting_write ( channel.values.data ( ) + i, moved );

	}

	for ( int32_t i = 0; root && channel.path == MODEL_TURN && i + 3 < channel.values.count ( ); i += 4 ) {

		float* at = channel.values.data ( ) + i;
		stock::quaternion turned = turn * stock::quaternion { at [ 0 ], at [ 1 ], at [ 2 ], at [ 3 ] };

		at [ 0 ] = turned.x;
		at [ 1 ] = turned.y;
		at [ 2 ] = turned.z;
		at [ 3 ] = turned.w;

	}

}

void models::fitting_turn_over ( model& made ) {

	for ( int32_t i = 0; i + 2 < made.indices.count ( ); i += 3 ) {

		uint32_t kept = made.indices [ i + 1 ];

		made.indices [ i + 1 ] = made.indices [ i + 2 ];
		made.indices [ i + 2 ] = kept;

	}

	for ( model_vertex& one : made.vertices ) {

		fitting_write ( one.normal, -fitting_read ( one.normal ) );
		one.tangent [ 3 ] = -one.tangent [ 3 ];

	}

	for ( model_bind& one : made.binds ) {

		fitting_write ( one.normal, -fitting_read ( one.normal ) );
		one.tangent [ 3 ] = -one.tangent [ 3 ];

	}

	for ( model_morph& morph : made.morphs )
		for ( float& value : morph.normals )
			value = -value;

}

bool models::fitting_smooth ( model& made, float degrees ) {

	stock::list < fitting_face > faces;
	stock::list < fitting_split > splits;
	stock::list < stock::vector3 > normals;
	stock::list < int32_t > heads;
	stock::list < int32_t > wanted;
	stock::list < int32_t > groups;
	stock::list < int32_t > firsts;
	stock::list < int32_t > corners;
	stock::list < int32_t > sources;
	stock::list < int32_t > starts;
	float sine = 0.0f;
	float limit = 0.0f;

	stock::sin_cos ( stock::radians ( degrees ), sine, limit );

	if ( degrees >= 180.0f )
		limit = -2.0f;

	fitting_faces ( made, faces );
	fitting_groups ( made, groups, firsts, corners );
	heads.fill ( made.vertices.count ( ), -1 );

	for ( int32_t i = 0; i < faces.count ( ) * 3; i++ ) {

		int32_t vertex = static_cast < int32_t > ( made.indices [ i ] );
		int32_t first = firsts [ groups [ vertex ] ];
		stock::vector3 normal = degrees > 0.0f ? fitting_normal ( faces, corners.data ( ) + first, firsts [ groups [ vertex ] + 1 ] - first, i / 3, limit ) : faces [ i / 3 ].facing;
		int32_t found = heads [ vertex ];

		while ( found >= 0 && !( splits [ found ].normal == normal ) )
			found = splits [ found ].next;

		if ( found < 0 ) {

			found = splits.count ( );
			splits.push ( fitting_split { normal, heads [ vertex ], -1 } );
			heads [ vertex ] = found;

		}

		wanted.push ( found );

	}

	if ( splits.count ( ) + made.vertices.count ( ) > MODEL_VERTICES_MOST )
		return false;

	for ( int32_t v = 0; v < made.vertices.count ( ); v++ ) {

		starts.push ( sources.count ( ) );

		for ( int32_t at = heads [ v ]; at >= 0; at = splits [ at ].next ) {

			splits [ at ].made = sources.count ( );
			sources.push ( v );
			normals.push ( splits [ at ].normal );

		}

		if ( heads [ v ] >= 0 )
			continue;

		sources.push ( v );
		normals.push ( stock::vector3 { 0.0f, 1.0f, 0.0f } );

	}

	starts.push ( sources.count ( ) );
	fitting_spread ( made, sources, starts );

	for ( int32_t i = 0; i < wanted.count ( ); i++ )
		made.indices [ i ] = static_cast < uint32_t > ( splits [ wanted [ i ] ].made );

	for ( int32_t v = 0; v < made.vertices.count ( ); v++ ) {

		bool bound = v < made.binds.count ( ) && made.binds [ v ].skin >= 0;
		stock::vector3 normal = stock::length ( normals [ v ] ) > 0.0f ? normals [ v ] : stock::vector3 { 0.0f, 1.0f, 0.0f };

		fitting_write ( bound ? made.binds [ v ].normal : made.vertices [ v ].normal, normal );

	}

	fitting_tangents ( made );

	return true;

}

void models::fitting_faces ( const model& made, stock::list < fitting_face >& out ) {

	for ( int32_t i = 0; i + 2 < made.indices.count ( ); i += 3 ) {

		stock::vector3 at [ 3 ];
		fitting_face face;

		for ( int32_t k = 0; k < 3; k++ )
			at [ k ] = fitting_read ( fitting_position ( made, static_cast < int32_t > ( made.indices [ i + k ] ) ) );

		stock::vector3 facing = stock::cross ( at [ 1 ] - at [ 0 ], at [ 2 ] - at [ 0 ] );
		float area = stock::length ( facing );

		if ( area > 0.0f && stock::is_finite ( area ) )
			face.facing = facing / area;

		for ( int32_t k = 0; k < 3; k++ ) {

			stock::vector3 one = at [ ( k + 1 ) % 3 ] - at [ k ];
			stock::vector3 two = at [ ( k + 2 ) % 3 ] - at [ k ];
			float angle = stock::atan2 ( stock::length ( stock::cross ( one, two ) ), stock::dot ( one, two ) );

			if ( stock::is_finite ( angle ) )
				face.angles [ k ] = angle;

		}

		out.push ( face );

	}

}

const float* models::fitting_position ( const model& made, int32_t vertex ) {

	return vertex < made.binds.count ( ) && made.binds [ vertex ].skin >= 0 ? made.binds [ vertex ].position : made.vertices [ vertex ].position;

}

int32_t models::fitting_order ( const model& made, int32_t a, int32_t b ) {

	const float* one = fitting_position ( made, a );
	const float* two = fitting_position ( made, b );

	for ( int32_t k = 0; k < 3; k++ ) {

		float values [ 2 ] = { one [ k ] + 0.0f, two [ k ] + 0.0f };
		uint32_t bits [ 2 ] = { };

		stock::bytes_copy ( bits, values, 8 );

		if ( bits [ 0 ] != bits [ 1 ] )
			return bits [ 0 ] < bits [ 1 ] ? -1 : 1;

	}

	return 0;

}

void models::fitting_groups ( const model& made, stock::list < int32_t >& groups, stock::list < int32_t >& firsts, stock::list < int32_t >& corners ) {

	stock::list < int32_t > order;
	int32_t count = 0;

	for ( int32_t v = 0; v < made.vertices.count ( ); v++ )
		order.push ( v );

	stock::sort_stable ( order, [ & ] ( int32_t a, int32_t b ) {

		int32_t placed = fitting_order ( made, a, b );

		return placed != 0 ? placed < 0 : a < b;

	} );
	groups.resize ( order.count ( ) );

	for ( int32_t i = 0; i < order.count ( ); i++ ) {

		if ( i > 0 && fitting_order ( made, order [ i - 1 ], order [ i ] ) != 0 )
			count++;

		groups [ order [ i ] ] = count;

	}

	firsts.fill ( count + 2, 0 );
	corners.resize ( made.indices.count ( ) );

	for ( uint32_t index : made.indices )
		firsts [ groups [ static_cast < int32_t > ( index ) ] + 1 ]++;

	for ( int32_t i = 1; i < firsts.count ( ); i++ )
		firsts [ i ] += firsts [ i - 1 ];

	stock::list < int32_t > next = firsts;

	for ( int32_t i = 0; i < made.indices.count ( ); i++ )
		corners [ next [ groups [ static_cast < int32_t > ( made.indices [ i ] ) ] ]++ ] = i;

}

stock::vector3 models::fitting_normal ( const stock::list < fitting_face >& faces, const int32_t* corners, int32_t count, int32_t face, float limit ) {

	stock::vector3 total;
	stock::vector3 own = faces [ face ].facing;

	if ( count > FITTING_FAN_MOST )
		return own;

	for ( int32_t i = 0; i < count; i++ ) {

		const fitting_face& near = faces [ corners [ i ] / 3 ];

		if ( corners [ i ] / 3 == face || stock::dot ( near.facing, own ) >= limit )
			total = total + near.facing * near.angles [ corners [ i ] % 3 ];

	}

	float size = stock::length ( total );

	return size > MODEL_FLAT_NORMAL && stock::is_finite ( size ) ? total / size : own;

}

void models::fitting_spread ( model& made, const stock::list < int32_t >& sources, const stock::list < int32_t >& starts ) {

	stock::list < model_vertex > vertices;
	stock::list < model_bind > binds;
	stock::list < model_sway > sways;

	for ( int32_t from : sources ) {

		vertices.push ( made.vertices [ from ] );

		if ( from < made.sways.count ( ) )
			sways.push ( made.sways [ from ] );

		if ( !made.binds.empty ( ) )
			binds.push ( from < made.binds.count ( ) ? made.binds [ from ] : model_bind ( ) );

	}

	for ( model_morph& morph : made.morphs ) {

		int32_t first = stock::clamp ( morph.first_vertex, 0, made.vertices.count ( ) );
		int32_t last = first + stock::clamp ( morph.count, 0, made.vertices.count ( ) - first );
		stock::list < float > positions;
		stock::list < float > normals;

		for ( int32_t v = starts [ first ]; v < starts [ last ]; v++ )
			for ( int32_t a = 0; a < 3; a++ ) {

				int32_t from = ( sources [ v ] - first ) * 3 + a;

				if ( !morph.positions.empty ( ) )
					positions.push ( from < morph.positions.count ( ) ? morph.positions [ from ] : 0.0f );

				if ( !morph.normals.empty ( ) )
					normals.push ( from < morph.normals.count ( ) ? morph.normals [ from ] : 0.0f );

			}

		morph.first_vertex = starts [ first ];
		morph.count = starts [ last ] - starts [ first ];
		morph.positions = stock::move ( positions );
		morph.normals = stock::move ( normals );

	}

	made.vertices = stock::move ( vertices );
	made.binds = stock::move ( binds );
	made.sways = stock::move ( sways );

}

void models::fitting_tangents ( model& made ) {

	for ( int32_t v = 0; v < made.binds.count ( ); v++ ) {

		if ( made.binds [ v ].skin < 0 )
			continue;

		fitting_write ( made.vertices [ v ].position, fitting_read ( made.binds [ v ].position ) );
		fitting_write ( made.vertices [ v ].normal, fitting_read ( made.binds [ v ].normal ) );

	}

	model_tangents ( made, 0, 0 );

	for ( int32_t v = 0; v < made.binds.count ( ); v++ )
		for ( int32_t a = 0; made.binds [ v ].skin >= 0 && a < 4; a++ )
			made.binds [ v ].tangent [ a ] = made.vertices [ v ].tangent [ a ];

	if ( !made.binds.empty ( ) )
		model_skin_rest ( made );

}

stock::vector3 models::fitting_read ( const float* from ) {

	return { from [ 0 ], from [ 1 ], from [ 2 ] };

}

void models::fitting_write ( float* to, stock::vector3 value ) {

	to [ 0 ] = value.x;
	to [ 1 ] = value.y;
	to [ 2 ] = value.z;

}

void models::fitting_stretch ( stock::matrix4& at, float scale ) {

	at.columns [ 3 ].x *= scale;
	at.columns [ 3 ].y *= scale;
	at.columns [ 3 ].z *= scale;

}