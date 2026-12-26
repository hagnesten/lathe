#include "models/tds_moves/tds_moves.h"
#include "models/fixtures/fixtures.h"
#include "stock/containers/table/table.h"
#include "stock/essentials/basics/basics.h"
#include "stock/essentials/endian/endian.h"
#include "stock/math/inverse_trigonometry/inverse_trigonometry.h"
#include "stock/math/matrices/matrices.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/trigonometry/trigonometry.h"

stock::vector3 models::tds_turned ( stock::vector3 from ) {

	return { from.x, from.z, -from.y };

}

void models::tds_moves_read ( tds_reading& state, const tds_chunk& holder ) {

	tds_chunk one;

	for ( int64_t at = holder.from; tds_next ( state, at, holder.end, one ); ) {

		if ( one.kind == TDS_SEGMENT && one.end - one.from >= 8 ) {

			state.start = stock::clamp ( static_cast < float > ( static_cast < int32_t > ( stock::read_le32 ( state.bytes + one.from ) ) ), -1.0e6f, 1.0e6f );
			state.stop = stock::clamp ( static_cast < float > ( static_cast < int32_t > ( stock::read_le32 ( state.bytes + one.from + 4 ) ) ), state.start, 1.0e6f );

		}

		if ( one.kind >= TDS_NODE_OBJECT && one.kind <= TDS_NODE_SPOT && state.nodes.count ( ) < TDS_NODES_MOST )
			tds_moves_node ( state, one );

	}

	float first = state.start;

	for ( const tds_node& node : state.nodes ) {

		const stock::list < tds_key >* tracks [ 4 ] = { &node.moves, &node.turns, &node.sizes, &node.rolls };

		for ( const stock::list < tds_key >* keys : tracks ) {

			if ( keys->count ( ) < 2 )
				continue;

			first = stock::min ( first, ( *keys ) [ 0 ].time );
			state.stop = stock::max ( state.stop, keys->back ( ).time );

		}

	}

	state.first = first;

}

void models::tds_moves_node ( tds_reading& state, const tds_chunk& holder ) {

	tds_chunk one;
	tds_node made;

	made.kind = holder.kind;
	made.id = state.nodes.count ( );

	for ( int64_t at = holder.from; tds_next ( state, at, holder.end, one ); ) {

		int64_t from = one.from;

		switch ( one.kind ) {

			case TDS_NODE_ID: made.id = tds_two ( state, from, one.end ); break;
			case TDS_NODE_INSTANCE: made.instance = tds_name ( state, from, one.end ); break;
			case TDS_TRACK_MOVE: tds_moves_track ( state, one, 3, made.moves ); break;
			case TDS_TRACK_SIZE: tds_moves_track ( state, one, 3, made.sizes ); break;
			case TDS_TRACK_ROLL: tds_moves_track ( state, one, 1, made.rolls ); break;

			case TDS_NODE_HEAD:

				made.name = tds_name ( state, from, one.end );
				made.parent = from + 6 <= one.end ? tds_two ( state, from + 4, one.end ) : TDS_NO_PARENT;

				break;

			case TDS_NODE_PIVOT:

				made.pivot = { tds_real ( state, from, one.end ), tds_real ( state, from + 4, one.end ), tds_real ( state, from + 8, one.end ) };

				break;

			case TDS_TRACK_TURN:

				tds_moves_track ( state, one, 4, made.turns );
				tds_moves_turns ( made.turns );

				break;

			default: break;

		}

	}

	state.nodes.push ( stock::move ( made ) );

}

void models::tds_moves_track ( tds_reading& state, const tds_chunk& holder, int32_t parts, stock::list < tds_key >& out ) {

	int64_t at = holder.from + 14;

	out.clear ( );

	if ( at > holder.end )
		return;

	uint32_t count = stock::read_le32 ( state.bytes + at - 4 );

	for ( uint32_t i = 0; i < count && at + 6 + parts * 4 <= holder.end && state.keys < TDS_KEYS_MOST; i++ ) {

		tds_key made;
		int32_t flags = tds_two ( state, at + 4, holder.end );
		float shape [ TDS_KEY_PARTS ] = { };

		made.time = stock::clamp ( static_cast < float > ( static_cast < int32_t > ( stock::read_le32 ( state.bytes + at ) ) ), -1.0e6f, 1.0e6f );
		at += 6;

		for ( int32_t k = 0; k < TDS_KEY_PARTS; k++ ) {

			if ( !( flags >> k & 1 ) )
				continue;

			shape [ k ] = stock::clamp ( tds_real ( state, at, holder.end ), -1.0f, 1.0f );
			at += 4;

		}

		if ( at + parts * 4 > holder.end )
			return;

		for ( int32_t k = 0; k < parts; k++ )
			made.value [ k ] = tds_real ( state, at + k * 4, holder.end );

		made.tension = shape [ 0 ];
		made.continuity = shape [ 1 ];
		made.bias = shape [ 2 ];
		at += parts * 4;

		if ( !out.empty ( ) && made.time <= out.back ( ).time )
			continue;

		out.push ( made );
		state.keys++;

	}

}

void models::tds_moves_turns ( stock::list < tds_key >& keys ) {

	stock::list < tds_key > made;
	stock::quaternion whole;

	for ( int32_t i = 0; i < keys.count ( ); i++ ) {

		tds_key one = keys [ i ];
		stock::vector3 axis = tds_turned ( { one.value [ 1 ], one.value [ 2 ], one.value [ 3 ] } );
		float angle = stock::clamp ( one.value [ 0 ], -TDS_ANGLE_MOST, TDS_ANGLE_MOST );
		float length = stock::length ( axis );
		int32_t steps = i == 0 || !( length > 0.0f ) ? 1 : stock::clamp ( static_cast < int32_t > ( stock::ceil ( stock::abs ( angle ) / ( stock::pi_float * 0.5f ) - 0.001f ) ), 1, TDS_STEPS_MOST );
		stock::quaternion part = length > 0.0f && stock::is_finite ( length ) ? stock::axis_angle ( axis * ( 1.0f / length ), -angle / static_cast < float > ( steps ) ) : stock::quaternion ( );
		float before = i > 0 ? keys [ i - 1 ].time : one.time;

		for ( int32_t s = 1; s <= steps && made.count ( ) < TDS_KEYS_MOST; s++ ) {

			tds_key next = s == steps ? one : tds_key ( );
			stock::quaternion last = whole;

			whole = stock::normalize ( whole * part );

			if ( stock::dot ( whole, last ) < 0.0f )
				whole = { -whole.x, -whole.y, -whole.z, -whole.w };

			next.time = s == steps ? one.time : before + ( one.time - before ) * static_cast < float > ( s ) / static_cast < float > ( steps );
			next.value [ 0 ] = whole.x;
			next.value [ 1 ] = whole.y;
			next.value [ 2 ] = whole.z;
			next.value [ 3 ] = whole.w;

			if ( made.empty ( ) || next.time > made.back ( ).time )
				made.push ( next );

		}

	}

	keys = stock::move ( made );

}

void models::tds_moves_channel ( const tds_reading& state, const stock::list < tds_key >& keys, int32_t path, model_channel& out ) {

	int32_t parts = path == MODEL_TURN ? 4 : 3;
	int32_t count = keys.count ( );
	stock::list < float > values;
	stock::list < float > arrives;
	stock::list < float > leaves;
	bool bent = count > 2;

	out.path = path;

	for ( const tds_key& key : keys ) {

		stock::vector3 turned = tds_turned ( { key.value [ 0 ], key.value [ 1 ], key.value [ 2 ] } );
		const float moved [ 3 ] = { turned.x, turned.y, turned.z };
		const float sized [ 3 ] = { key.value [ 0 ], key.value [ 2 ], key.value [ 1 ] };

		out.times.push ( ( key.time - state.first ) / TDS_RATE );

		for ( int32_t c = 0; c < parts; c++ )
			values.push ( path == MODEL_TURN ? key.value [ c ] : path == MODEL_MOVE ? moved [ c ] : stock::abs ( sized [ c ] ) > TDS_SIZE_LEAST ? sized [ c ] : TDS_SIZE_LEAST );

	}

	out.blend = bent ? MODEL_CUBIC : MODEL_LINEAR;

	if ( !bent ) {

		out.values = stock::move ( values );

		return;

	}

	arrives.fill ( count * parts, 0.0f );
	leaves.fill ( count * parts, 0.0f );

	for ( int32_t i = 1; i + 1 < count; i++ ) {

		const tds_key& key = keys [ i ];
		float share = 2.0f / ( out.times [ i + 1 ] - out.times [ i - 1 ] );
		float tight = ( 1.0f - key.tension ) * 0.5f * share;

		for ( int32_t c = 0; c < parts; c++ ) {

			float back = values [ i * parts + c ] - values [ ( i - 1 ) * parts + c ];
			float ahead = values [ ( i + 1 ) * parts + c ] - values [ i * parts + c ];

			arrives [ i * parts + c ] = tight * ( ( 1.0f - key.continuity ) * ( 1.0f + key.bias ) * back + ( 1.0f + key.continuity ) * ( 1.0f - key.bias ) * ahead );
			leaves [ i * parts + c ] = tight * ( ( 1.0f + key.continuity ) * ( 1.0f + key.bias ) * back + ( 1.0f - key.continuity ) * ( 1.0f - key.bias ) * ahead );

		}

	}

	for ( int32_t c = 0; c < parts; c++ ) {

		int32_t last = ( count - 1 ) * parts + c;
		float ahead = ( values [ parts + c ] - values [ c ] ) / ( out.times [ 1 ] - out.times [ 0 ] );
		float back = ( values [ last ] - values [ last - parts ] ) / ( out.times [ count - 1 ] - out.times [ count - 2 ] );

		leaves [ c ] = ( 1.0f - keys [ 0 ].tension ) * ( 1.5f * ahead - 0.5f * arrives [ parts + c ] );
		arrives [ last ] = ( 1.0f - keys [ count - 1 ].tension ) * ( 1.5f * back - 0.5f * leaves [ last - parts ] );

	}

	for ( int32_t i = 0; i < count; i++ ) {

		out.values.add ( arrives.data ( ) + i * parts, parts );
		out.values.add ( values.data ( ) + i * parts, parts );
		out.values.add ( leaves.data ( ) + i * parts, parts );

	}

}

stock::vector3 models::tds_moves_at ( const tds_reading& state, const stock::list < tds_key >& keys, stock::vector3 fallback, float time ) {

	model_channel channel;
	float made [ 4 ] = { fallback.x, fallback.y, fallback.z, 0.0f };

	tds_moves_channel ( state, keys, MODEL_MOVE, channel );
	model_sample ( channel, time, made );

	return { made [ 0 ], made [ 1 ], made [ 2 ] };

}

const models::tds_node* models::tds_moves_target ( const tds_reading& state, const tds_node& of ) {

	int32_t kind = of.kind == TDS_NODE_CAMERA ? TDS_NODE_CAMERA_TARGET : TDS_NODE_SPOT_TARGET;

	for ( const tds_node& one : state.nodes )
		if ( one.kind == kind && one.name == of.name )
			return &one;

	return nullptr;

}

const models::tds_fixture* models::tds_moves_fixture ( const tds_reading& state, const tds_node& of ) {

	for ( const tds_fixture& one : state.fixtures )
		if ( one.camera == ( of.kind == TDS_NODE_CAMERA ) && one.name == of.name )
			return &one;

	return nullptr;

}

stock::quaternion models::tds_moves_look ( stock::vector3 from, stock::vector3 to, float roll ) {

	stock::vector3 ahead = to - from;
	float length = stock::length ( ahead );

	if ( !( length > MODEL_FLAT_NORMAL ) || !stock::is_finite ( length ) )
		ahead = { 0.0f, 0.0f, -1.0f };
	else
		ahead = ahead * ( 1.0f / length );

	stock::vector3 up = stock::abs ( ahead.y ) > 0.9999f ? stock::vector3 { 0.0f, 0.0f, ahead.y > 0.0f ? 1.0f : -1.0f } : stock::vector3 { 0.0f, 1.0f, 0.0f };

	return stock::normalize ( stock::axis_angle ( ahead, stock::clamp ( roll, -TDS_ANGLE_MOST, TDS_ANGLE_MOST ) * stock::pi_float / 180.0f ) * stock::look_rotation ( ahead, up ) );

}

void models::tds_moves_fixture_node ( const tds_reading& state, const tds_node& from, const tds_fixture& fixture, int32_t place, model_node& node, model_clip& clip ) {

	const tds_node* target = tds_moves_target ( state, from );
	float rest = ( state.start - state.first ) / TDS_RATE;
	model_channel moves;
	model_channel aims;
	model_channel rolls;
	model_channel turns;
	stock::list < tds_key > spins;

	for ( const tds_key& key : from.rolls ) {

		tds_key one = key;

		one.value [ 1 ] = one.value [ 2 ] = 0.0f;
		spins.push ( one );

	}

	tds_moves_channel ( state, from.moves, MODEL_MOVE, moves );
	tds_moves_channel ( state, spins, MODEL_MOVE, rolls );

	if ( target )
		tds_moves_channel ( state, target->moves, MODEL_MOVE, aims );

	auto look = [ & ] ( float time ) {

		float at [ 4 ] = { fixture.place.x, fixture.place.y, fixture.place.z, 0.0f };
		float to [ 4 ] = { fixture.aim.x, fixture.aim.y, fixture.aim.z, 0.0f };
		float roll [ 4 ] = { fixture.roll, 0.0f, 0.0f, 0.0f };

		model_sample ( moves, time, at );
		model_sample ( aims, time, to );
		model_sample ( rolls, time, roll );

		return tds_moves_look ( { at [ 0 ], at [ 1 ], at [ 2 ] }, { to [ 0 ], to [ 1 ], to [ 2 ] }, roll [ 0 ] );

	};

	node.rest.position = tds_moves_at ( state, from.moves, fixture.place, rest );

	if ( fixture.aimed )
		node.rest.rotation = look ( rest );

	if ( fixture.aimed && ( moves.times.count ( ) > 1 || aims.times.count ( ) > 1 || rolls.times.count ( ) > 1 ) ) {

		int32_t steps = stock::clamp ( static_cast < int32_t > ( state.stop - state.first ), 1, TDS_LOOKS_MOST );
		stock::quaternion last;

		turns.node = place;
		turns.path = MODEL_TURN;

		for ( int32_t i = 0; i <= steps; i++ ) {

			float time = ( state.stop - state.first ) / TDS_RATE * static_cast < float > ( i ) / static_cast < float > ( steps );
			stock::quaternion made = look ( time );

			if ( i > 0 && stock::dot ( made, last ) < 0.0f )
				made = { -made.x, -made.y, -made.z, -made.w };

			const float values [ 4 ] = { made.x, made.y, made.z, made.w };

			turns.times.push ( time );
			turns.values.add ( values, 4 );
			last = made;

		}

		clip.channels.push ( stock::move ( turns ) );

	}

	moves.node = place;

	if ( moves.times.count ( ) > 1 )
		clip.channels.push ( stock::move ( moves ) );

}

void models::tds_moves_build ( tds_reading& state, model& out ) {

	model_clip clip;
	float rest = ( state.start - state.first ) / TDS_RATE;
	int32_t base = out.nodes.count ( );
	stock::table < int32_t, int32_t > places;

	clip.name = stock::text ( "Animation" );
	clip.length = ( state.stop - state.first ) / TDS_RATE;
	clip.rate = TDS_RATE;

	for ( tds_node& from : state.nodes ) {

		if ( from.kind == TDS_NODE_CAMERA_TARGET || from.kind == TDS_NODE_SPOT_TARGET )
			continue;

		from.place = base + places.count ( );

		if ( places.find ( from.id ) )
			from.id = -1 - from.place;

		places.set ( from.id, from.place );

	}

	for ( const tds_node& from : state.nodes ) {

		model_node node;

		if ( from.place < 0 )
			continue;

		const int32_t* above = from.parent == TDS_NO_PARENT ? nullptr : places.find ( from.parent );

		node.name = !from.instance.empty ( ) ? from.instance : from.name;
		node.parent = above ? *above : -1;

		if ( from.kind != TDS_NODE_OBJECT ) {

			const tds_fixture* fixture = tds_moves_fixture ( state, from );
			tds_fixture none;

			tds_moves_fixture_node ( state, from, fixture ? *fixture : none, from.place, node, clip );
			out.nodes.push ( stock::move ( node ) );

			continue;

		}

		const stock::list < tds_key >* keys [ 3 ] = { &from.moves, &from.turns, &from.sizes };

		for ( int32_t path = 0; path < 3; path++ ) {

			model_channel channel;
			float made [ 4 ] = { path == MODEL_SIZE ? 1.0f : 0.0f, path == MODEL_SIZE ? 1.0f : 0.0f, path == MODEL_SIZE ? 1.0f : 0.0f, 1.0f };

			channel.node = from.place;
			tds_moves_channel ( state, *keys [ path ], path, channel );
			model_sample ( channel, rest, made );

			if ( path == MODEL_MOVE )
				node.rest.position = { made [ 0 ], made [ 1 ], made [ 2 ] };
			else if ( path == MODEL_TURN )
				node.rest.rotation = stock::normalize ( stock::quaternion { made [ 0 ], made [ 1 ], made [ 2 ], made [ 3 ] } );
			else
				node.rest.scale = { made [ 0 ], made [ 1 ], made [ 2 ] };

			if ( channel.times.count ( ) > 1 )
				clip.channels.push ( stock::move ( channel ) );

		}

		out.nodes.push ( stock::move ( node ) );

	}

	for ( int32_t i = base; i < out.nodes.count ( ); i++ ) {

		int32_t deep = 0;

		for ( int32_t at = i; at >= 0 && deep <= MODEL_DEPTH_MOST; at = out.nodes [ at ].parent )
			deep++;

		if ( deep > MODEL_DEPTH_MOST )
			out.nodes [ i ].parent = -1;

	}

	stock::list < stock::transform > rests;

	for ( const model_node& node : out.nodes )
		rests.push ( node.rest );

	for ( int32_t i = base; i < out.nodes.count ( ); i++ ) {

		model_node& node = out.nodes [ i ];

		node.rest_world = model_world ( out.nodes, rests, i, 0 );

		if ( !stock::invert ( node.rest_world, node.rest_inverse ) )
			node.rest_inverse = stock::matrix4 ( );

	}

	if ( !clip.channels.empty ( ) && clip.length > 0.0f )
		out.clips.push ( stock::move ( clip ) );

}

void models::tds_moves_fixtures ( tds_reading& state, model& out ) {

	for ( const tds_fixture& fixture : state.fixtures ) {

		bool put = false;

		for ( const tds_node& node : state.nodes ) {

			if ( node.place < 0 || node.kind == TDS_NODE_OBJECT || !( node.name == fixture.name ) || fixture.camera != ( node.kind == TDS_NODE_CAMERA ) )
				continue;

			tds_moves_fixture_put ( fixture, node.place, out );
			put = true;

		}

		if ( put || out.nodes.count ( ) >= TDS_NODES_MOST )
			continue;

		model_node node;

		node.name = fixture.name;
		node.rest.position = fixture.place;

		if ( fixture.aimed )
			node.rest.rotation = tds_moves_look ( fixture.place, fixture.aim, fixture.roll );

		node.rest_world = stock::transform_matrix ( node.rest );

		if ( !stock::invert ( node.rest_world, node.rest_inverse ) )
			node.rest_inverse = stock::matrix4 ( );

		out.nodes.push ( stock::move ( node ) );
		tds_moves_fixture_put ( fixture, out.nodes.count ( ) - 1, out );

	}

}

void models::tds_moves_fixture_put ( const tds_fixture& fixture, int32_t node, model& out ) {

	if ( out.lamps.count ( ) + out.cameras.count ( ) >= MODEL_FIXTURES_MOST )
		return;

	if ( fixture.camera ) {

		model_camera made;
		float half = fixture.lens > 0.0f ? TDS_LENS_HALF / fixture.lens : 1.0f;

		made.node = node;
		made.field = 2.0f * stock::atan2 ( half * 0.75f, 1.0f ) * 180.0f / stock::pi_float;
		fixture_camera_settle ( made );
		out.cameras.push ( made );

		return;

	}

	model_lamp made;

	made.node = node;
	made.kind = fixture.aimed ? lamp_kind::SPOT : lamp_kind::POINT;
	made.strength = fixture.strength;
	made.range = fixture.range;
	made.cone = fixture.cone;
	made.inner = fixture.inner;

	for ( int32_t k = 0; k < 3; k++ )
		made.color [ k ] = fixture.color [ k ];

	fixture_lamp_settle ( made );
	out.lamps.push ( made );

}

bool models::tds_moves_undo ( const tds_node& node, const tds_mesh& mesh, stock::matrix4& out ) {

	stock::matrix4 back;

	if ( mesh.placed && !stock::invert_affine ( mesh.matrix, back ) )
		return false;

	if ( mesh.placed && stock::determinant ( mesh.matrix ) < 0.0f )
		back = stock::scaling ( { -1.0f, 1.0f, 1.0f } ) * back;

	out = stock::translation ( tds_turned ( node.pivot ) * -1.0f ) * back;

	return true;

}