#include "world/types/types.h"
#include "stock/containers/sorting/sorting.h"
#include "stock/codecs/hashing/hashing.h"
#include "stock/strings/writer/writer.h"
#include "stock/math/scalar/scalar.h"
#include "stock/memory/bytes/bytes.h"

int32_t world::field_size ( field_kind kind ) {

	switch ( kind ) {

		case field_kind::BOOLEAN:
		case field_kind::INT8:
		case field_kind::UINT8:
			return 1;

		case field_kind::INT16:
		case field_kind::UINT16:
			return 2;

		case field_kind::INT32:
		case field_kind::UINT32:
		case field_kind::FLOAT32:
		case field_kind::ENUM:
			return 4;

		case field_kind::INT64:
		case field_kind::UINT64:
		case field_kind::FLOAT64:
		case field_kind::ENTITY:
		case field_kind::TEXT:
		case field_kind::BUFFER:
		case field_kind::ASSET:
			return 8;

		case field_kind::RECORD:
			return 0;

	}

	return 0;

}

int32_t world::field_align ( const type_registry& registry, const field_record& field ) {

	if ( field.kind != field_kind::RECORD )
		return field_size ( field.kind );

	const type_record* nested = types_at ( registry, field.record );

	return nested ? nested->align : 1;

}

int32_t world::field_bytes ( const type_registry& registry, const field_record& field ) {

	if ( field.kind != field_kind::RECORD )
		return field_size ( field.kind ) * field.count;

	const type_record* nested = types_at ( registry, field.record );

	return nested ? nested->size * field.count : 0;

}

const char* world::field_kind_name ( field_kind kind ) {

	const char* names [ 17 ] = { "boolean", "int8", "int16", "int32", "int64", "uint8", "uint16", "uint32", "uint64", "float32", "float64", "entity", "text", "buffer", "asset", "enum", "record" };
	int32_t at = static_cast < int32_t > ( kind );

	return at >= 0 && at < 17 ? names [ at ] : "unknown";

}

const char* world::type_role_name ( type_role role ) {

	const char* names [ 5 ] = { "component", "tag", "resource", "event", "value" };
	int32_t at = static_cast < int32_t > ( role );

	return at >= 0 && at < 5 ? names [ at ] : "unknown";

}

bool world::types_add ( type_registry& registry, type_record record, int32_t& id, stock::text& why ) {

	id = TYPES_NONE;

	if ( !types_check ( registry, record, why ) )
		return false;

	types_ranges ( registry, record );
	record.layout_hash = types_layout_hash ( registry, record );
	record.holds_handles = false;

	for ( const field_record& field : record.fields ) {

		const type_record* nested = field.kind == field_kind::RECORD ? types_at ( registry, field.record ) : nullptr;

		if ( field.kind == field_kind::TEXT || field.kind == field_kind::BUFFER || ( nested && nested->holds_handles ) )
			record.holds_handles = true;

	}

	if ( record.defaults.empty ( ) && record.size > 0 ) {

		record.defaults.fill ( record.size, 0 );

		for ( const field_record& field : record.fields ) {

			const type_record* nested = field.kind == field_kind::RECORD ? types_at ( registry, field.record ) : nullptr;

			for ( int32_t i = 0; nested && i < field.count; i++ )
				for ( int32_t b = 0; b < nested->size; b++ )
					record.defaults [ field.offset + i * nested->size + b ] = nested->defaults [ b ];

		}

	}

	stock::text name = record.name;

	registry.types.push ( stock::move ( record ) );
	id = registry.types.count ( ) - 1;
	registry.names.set ( name, id );

	return true;

}

bool world::types_check ( const type_registry& registry, const type_record& record, stock::text& why ) {

	stock::writer problem;

	auto fail = [ & ] ( const char* what ) {

		problem.add ( record.name.empty ( ) ? "a type" : record.name.get ( ) ).add ( ": " ).add ( what );
		why = stock::text ( problem.get ( ) );

		return false;

	};

	if ( record.name.empty ( ) )
		return fail ( "has no name" );

	if ( registry.names.has ( record.name ) )
		return fail ( "is already registered" );

	if ( record.align < 1 || record.align > TYPES_ALIGN_MOST || ( record.align & ( record.align - 1 ) ) != 0 )
		return fail ( "has an alignment that is not a power of two up to 64" );

	if ( record.role == type_role::TAG ) {

		if ( record.size != 0 || !record.fields.empty ( ) )
			return fail ( "is a tag and must hold no data" );

		return true;

	}

	if ( record.size <= 0 || record.size > TYPES_SIZE_MOST )
		return fail ( "has a size outside 1 to 8192 bytes" );

	if ( record.size % record.align != 0 )
		return fail ( "has a size that is not a multiple of its alignment" );

	if ( !record.defaults.empty ( ) && record.defaults.count ( ) != record.size )
		return fail ( "has defaults of another size than the type" );

	for ( int32_t i = 0; i < record.fields.count ( ); i++ ) {

		const field_record& field = record.fields [ i ];

		if ( field.name.empty ( ) )
			return fail ( "has a field with no name" );

		for ( int32_t j = 0; j < i; j++ )
			if ( record.fields [ j ].name == field.name )
				return fail ( "has two fields with one name" );

		if ( field.count < 1 )
			return fail ( "has a field with no elements" );

		if ( field.kind == field_kind::RECORD ) {

			const type_record* nested = types_at ( registry, field.record );

			if ( !nested || nested->size <= 0 )
				return fail ( "has a field of a type that is not registered or holds no data" );

		}

		int32_t align = field_align ( registry, field );
		int32_t bytes = field_bytes ( registry, field );

		if ( align > record.align )
			return fail ( "has a field aligned more strictly than the type" );

		if ( field.offset < 0 || field.offset % align != 0 || field.offset + bytes > record.size )
			return fail ( "has a field outside the type or out of alignment" );

		for ( int32_t j = 0; j < i; j++ ) {

			const field_record& other = record.fields [ j ];
			int32_t other_bytes = field_bytes ( registry, other );

			if ( field.offset < other.offset + other_bytes && other.offset < field.offset + bytes )
				return fail ( "has fields that overlap" );

		}

	}

	return true;

}

void world::types_ranges ( const type_registry& registry, type_record& record ) {

	stock::list < type_range > found;

	for ( const field_record& field : record.fields ) {

		if ( field.kind != field_kind::RECORD ) {

			types_add_range ( found, field.offset, field_bytes ( registry, field ) );

			continue;

		}

		const type_record* nested = types_at ( registry, field.record );

		for ( int32_t i = 0; nested && i < field.count; i++ )
			for ( const type_range& inner : nested->ranges )
				types_add_range ( found, field.offset + i * nested->size + inner.from, inner.size );

	}

	stock::sort_stable ( found, [ ] ( const type_range& a, const type_range& b ) {

		return a.from < b.from;

	} );

	record.ranges.clear ( );

	for ( const type_range& one : found ) {

		if ( !record.ranges.empty ( ) && record.ranges.back ( ).from + record.ranges.back ( ).size >= one.from ) {

			type_range& last = record.ranges.back ( );

			last.size = stock::max ( last.from + last.size, one.from + one.size ) - last.from;

			continue;

		}

		record.ranges.push ( one );

	}

}

void world::types_add_range ( stock::list < type_range >& ranges, int32_t from, int32_t size ) {

	if ( size > 0 )
		ranges.push ( type_range { from, size } );

}

uint64_t world::types_layout_hash ( const type_registry& registry, const type_record& record ) {

	stock::writer facts;

	facts.number ( record.size ).letter ( ':' ).number ( record.align ).letter ( '|' );

	for ( const field_record& field : record.fields ) {

		const type_record* nested = field.kind == field_kind::RECORD ? types_at ( registry, field.record ) : nullptr;

		facts.add ( field.name ).letter ( ':' ).add ( field_kind_name ( field.kind ) ).letter ( ':' ).number ( field.offset ).letter ( ':' ).number ( field.count );

		if ( nested )
			facts.letter ( ':' ).hex ( nested->layout_hash, 16 );

		facts.letter ( ';' );

	}

	return stock::hash_bytes ( facts.get ( ), facts.size ( ) );

}

int32_t world::types_find ( const type_registry& registry, const char* name ) {

	if ( !name )
		return TYPES_NONE;

	const int32_t* found = registry.names.find ( stock::text ( name ) );

	return found ? *found : TYPES_NONE;

}

const world::type_record* world::types_at ( const type_registry& registry, int32_t id ) {

	return id >= 0 && id < registry.types.count ( ) ? &registry.types [ id ] : nullptr;

}

void world::types_builtin ( type_registry& registry ) {

	const char* names [ 6 ] = { "vector2", "vector3", "vector4", "quaternion", "vector2d", "vector3d" };
	const int32_t counts [ 6 ] = { 2, 3, 4, 4, 2, 3 };
	const char* parts [ 4 ] = { "x", "y", "z", "w" };
	int32_t* slots [ 6 ] = { &registry.vector2, &registry.vector3, &registry.vector4, &registry.quaternion, &registry.vector2d, &registry.vector3d };

	for ( int32_t t = 0; t < 6; t++ ) {

		bool wide = t >= 4;
		int32_t step = wide ? 8 : 4;
		type_record record;
		stock::text why;

		record.name = stock::text ( names [ t ] );
		record.role = type_role::VALUE;
		record.size = counts [ t ] * step;
		record.align = step;

		for ( int32_t i = 0; i < counts [ t ]; i++ )
			record.fields.push ( field_make ( parts [ i ], wide ? field_kind::FLOAT64 : field_kind::FLOAT32, i * step ) );

		if ( t == 3 ) {

			const float one = 1.0f;
			const uint8_t* bytes = reinterpret_cast < const uint8_t* > ( &one );

			record.defaults.fill ( record.size, 0 );

			for ( int32_t i = 0; i < 4; i++ )
				record.defaults [ 12 + i ] = bytes [ i ];

		}

		types_add ( registry, stock::move ( record ), *slots [ t ], why );

	}

	type_record gradient;
	stock::text why;

	gradient.name = stock::text ( "gradient" );
	gradient.role = type_role::VALUE;
	gradient.size = TYPES_GRADIENT_SIZE;
	gradient.align = 4;
	gradient.fields.push ( field_make ( "keys", field_kind::UINT32, 0 ) );
	gradient.fields.push ( field_make ( "at", field_kind::FLOAT32, 4, TYPES_GRADIENT_KEYS ) );
	gradient.fields.push ( field_make ( "colors", field_kind::RECORD, TYPES_GRADIENT_COLORS, TYPES_GRADIENT_KEYS, registry.vector4 ) );
	gradient.defaults.fill ( TYPES_GRADIENT_SIZE, 0 );
	types_add ( registry, stock::move ( gradient ), registry.gradient, why );

	type_record moment;

	moment.name = stock::text ( "input_event" );
	moment.role = type_role::VALUE;
	moment.size = TYPES_INPUT_EVENT_SIZE;
	moment.align = 4;
	moment.fields.push ( field_make ( "action", field_kind::UINT32, 0 ) );
	moment.fields.push ( field_make ( "down", field_kind::UINT32, 4 ) );
	moment.fields.push ( field_make ( "fraction", field_kind::FLOAT32, 8 ) );
	moment.fields.push ( field_make ( "look", field_kind::RECORD, 12, 1, registry.vector2 ) );
	types_add ( registry, stock::move ( moment ), registry.input_event, why );
	types_builtin_components ( registry );
	types_builtin_physics ( registry );
	types_builtin_tiles ( registry );
	types_builtin_navigation ( registry );
	types_builtin_animation ( registry );
	types_builtin_network ( registry );
	types_builtin_skeletal ( registry );
	types_builtin_mixing ( registry );

}

void world::types_builtin_mixing ( type_registry& registry ) {

	stock::text why;
	type_record flatten;
	uint32_t everything = 0xFFFFFFFFu;

	flatten.name = stock::text ( "flatten_3d" );
	flatten.size = TYPES_FLATTEN_3D_SIZE;
	flatten.align = 8;
	flatten.fields.push ( field_make ( "turn", field_kind::FLOAT32, 0 ) );
	flatten.fields.push ( field_make ( "step", field_kind::FLOAT32, 4 ) );
	flatten.fields.push ( field_make ( "layers", field_kind::UINT32, 8 ) );
	flatten.fields.push ( field_make ( "meshes", field_kind::BOOLEAN, 12 ) );
	flatten.fields.push ( field_make ( "height", field_kind::FLOAT32, 16 ) );
	flatten.fields.push ( field_make ( "ease", field_kind::FLOAT32, 20 ) );
	flatten.fields.push ( field_make ( "follow", field_kind::ENTITY, 24 ) );
	flatten.fields.push ( field_make ( "distance", field_kind::FLOAT32, 32 ) );
	flatten.fields.push ( field_make ( "request", field_kind::INT32, 36 ) );
	flatten.fields.push ( field_make ( "turning", field_kind::FLOAT32, 40 ) );
	flatten.fields.push ( field_make ( "from", field_kind::FLOAT32, 44 ) );
	flatten.fields.push ( field_make ( "right", field_kind::RECORD, 48, 1, registry.vector3 ) );
	flatten.fields.push ( field_make ( "toward", field_kind::RECORD, 60, 1, registry.vector3 ) );
	flatten.fields.push ( field_make ( "contacts", field_kind::BUFFER, 72 ) );
	flatten.defaults.fill ( TYPES_FLATTEN_3D_SIZE, 0 );
	types_put_float ( flatten.defaults, 4, 90.0f );
	stock::bytes_copy ( flatten.defaults.data ( ) + 8, &everything, 4 );
	flatten.defaults [ 12 ] = 1;
	types_put_float ( flatten.defaults, 16, 10.0f );
	types_put_float ( flatten.defaults, 20, 0.3f );
	types_put_float ( flatten.defaults, 32, 50.0f );
	types_put_float ( flatten.defaults, 48, 1.0f );
	types_put_float ( flatten.defaults, 68, 1.0f );
	types_add ( registry, stock::move ( flatten ), registry.flatten_3d, why );

	type_record plane;

	plane.name = stock::text ( "plane_3d" );
	plane.size = TYPES_PLANE_3D_SIZE;
	plane.align = 4;
	plane.fields.push ( field_make ( "across", field_kind::RECORD, 0, 1, registry.vector3 ) );
	plane.fields.push ( field_make ( "up", field_kind::RECORD, 12, 1, registry.vector3 ) );
	plane.fields.push ( field_make ( "spin", field_kind::BOOLEAN, 24 ) );
	plane.defaults.fill ( TYPES_PLANE_3D_SIZE, 0 );
	types_put_float ( plane.defaults, 0, 1.0f );
	types_put_float ( plane.defaults, 16, 1.0f );
	plane.defaults [ 24 ] = 1;
	types_add ( registry, stock::move ( plane ), registry.plane_3d, why );

	type_record handover;

	handover.name = stock::text ( "handover_2d" );
	handover.size = TYPES_HANDOVER_2D_SIZE;
	handover.align = 8;
	handover.fields.push ( field_make ( "leave", field_kind::FLOAT32, 0 ) );
	handover.fields.push ( field_make ( "reach", field_kind::FLOAT32, 4 ) );
	handover.fields.push ( field_make ( "back", field_kind::BOOLEAN, 8 ) );
	handover.fields.push ( field_make ( "free", field_kind::BOOLEAN, 9 ) );
	handover.fields.push ( field_make ( "away", field_kind::BOOLEAN, 10 ) );
	handover.fields.push ( field_make ( "flattened", field_kind::BOOLEAN, 11 ) );
	handover.fields.push ( field_make ( "side", field_kind::FLOAT32, 12 ) );
	handover.fields.push ( field_make ( "normal", field_kind::RECORD, 16, 1, registry.vector3 ) );
	handover.fields.push ( field_make ( "depth", field_kind::FLOAT64, 32 ) );
	handover.defaults.fill ( TYPES_HANDOVER_2D_SIZE, 0 );
	types_put_float ( handover.defaults, 4, 0.1f );
	handover.defaults [ 8 ] = 1;
	types_put_float ( handover.defaults, 24, 1.0f );
	types_add ( registry, stock::move ( handover ), registry.handover_2d, why );

	type_record flat;
	uint32_t slices = 8;

	flat.name = stock::text ( "flat_3d" );
	flat.size = TYPES_FLAT_3D_SIZE;
	flat.align = 8;
	flat.fields.push ( field_make ( "thickness", field_kind::FLOAT32, 0 ) );
	flat.fields.push ( field_make ( "layers", field_kind::UINT32, 4 ) );
	flat.fields.push ( field_asset ( "relief", 8, TYPES_ASSET_PICTURE ) );
	flat.fields.push ( field_make ( "cutout", field_kind::FLOAT32, 16 ) );
	flat.fields.push ( field_make ( "shadows", field_kind::BOOLEAN, 20 ) );
	flat.defaults.fill ( TYPES_FLAT_3D_SIZE, 0 );
	stock::bytes_copy ( flat.defaults.data ( ) + 4, &slices, 4 );
	types_put_float ( flat.defaults, 16, 0.5f );
	flat.defaults [ 20 ] = 1;
	types_add ( registry, stock::move ( flat ), registry.flat_3d, why );

	type_record deep;

	deep.name = stock::text ( "depth_3d" );
	deep.size = TYPES_DEPTH_3D_SIZE;
	deep.align = 8;
	deep.fields.push ( field_asset ( "picture", 0, TYPES_ASSET_PICTURE ) );
	deep.fields.push ( field_make ( "near", field_kind::FLOAT32, 8 ) );
	deep.fields.push ( field_make ( "far", field_kind::FLOAT32, 12 ) );
	deep.fields.push ( field_make ( "thickness", field_kind::FLOAT32, 16 ) );
	deep.defaults.fill ( TYPES_DEPTH_3D_SIZE, 0 );
	types_put_float ( deep.defaults, 12, 1.0f );
	types_put_float ( deep.defaults, 16, 0.5f );
	types_add ( registry, stock::move ( deep ), registry.depth_3d, why );

}

void world::types_builtin_network ( type_registry& registry ) {

	stock::text why;
	type_record entity;

	entity.name = stock::text ( "net_entity" );
	entity.size = TYPES_NET_ENTITY_SIZE;
	entity.align = 4;
	entity.replicated = true;
	entity.fields.push ( field_make ( "id", field_kind::UINT32, 0 ) );
	entity.fields.push ( field_make ( "owner", field_kind::INT32, 4 ) );
	entity.fields.push ( field_make ( "priority", field_kind::FLOAT32, 8 ) );
	entity.fields.push ( field_make ( "distance", field_kind::FLOAT32, 12 ) );
	entity.fields [ 2 ].replicate = TYPES_REPLICATE_OFF;
	entity.fields [ 3 ].replicate = TYPES_REPLICATE_OFF;
	entity.defaults.fill ( TYPES_NET_ENTITY_SIZE, 0 );
	entity.defaults [ 4 ] = 0xFF;
	entity.defaults [ 5 ] = 0xFF;
	entity.defaults [ 6 ] = 0xFF;
	entity.defaults [ 7 ] = 0xFF;
	types_put_float ( entity.defaults, 8, 1.0f );
	types_add ( registry, stock::move ( entity ), registry.net_entity, why );

	type_record input;

	input.name = stock::text ( "net_input" );
	input.size = TYPES_NET_INPUT_SIZE;
	input.align = 4;
	input.fields.push ( field_make ( "move", field_kind::RECORD, 0, 1, registry.vector2 ) );
	input.fields.push ( field_make ( "look", field_kind::RECORD, 8, 1, registry.vector2 ) );
	input.fields.push ( field_make ( "buttons", field_kind::UINT32, 16 ) );
	input.fields.push ( field_make ( "pressed", field_kind::UINT32, 20 ) );
	input.fields.push ( field_make ( "event_count", field_kind::UINT32, 24 ) );
	input.fields.push ( field_make ( "events", field_kind::RECORD, 28, TYPES_INPUT_EVENTS, registry.input_event ) );
	types_add ( registry, stock::move ( input ), registry.net_input, why );

	type_record network;

	network.name = stock::text ( "network" );
	network.role = type_role::RESOURCE;
	network.size = TYPES_NETWORK_SIZE;
	network.align = 8;
	network.fields.push ( field_make ( "slot", field_kind::INT32, 0 ) );
	network.fields.push ( field_make ( "role", field_kind::UINT32, 4 ) );
	network.fields.push ( field_make ( "server_tick", field_kind::INT64, 8 ) );
	network.fields.push ( field_make ( "rtt", field_kind::FLOAT32, 16 ) );
	network.fields.push ( field_make ( "delay", field_kind::FLOAT32, 20 ) );
	network.fields.push ( field_make ( "clients", field_kind::INT32, 24 ) );
	network.fields.push ( field_make ( "corrections", field_kind::UINT32, 28 ) );
	network.defaults.fill ( TYPES_NETWORK_SIZE, 0 );
	network.defaults [ 0 ] = 0xFF;
	network.defaults [ 1 ] = 0xFF;
	network.defaults [ 2 ] = 0xFF;
	network.defaults [ 3 ] = 0xFF;
	types_add ( registry, stock::move ( network ), registry.network, why );

	type_record peer;

	peer.name = stock::text ( "net_peer" );
	peer.role = type_role::EVENT;
	peer.size = TYPES_NET_PEER_SIZE;
	peer.align = 4;
	peer.fields.push ( field_make ( "slot", field_kind::INT32, 0 ) );
	peer.fields.push ( field_make ( "joined", field_kind::BOOLEAN, 4 ) );
	types_add ( registry, stock::move ( peer ), registry.net_peer, why );

	const int32_t moving [ 6 ] = { registry.position, registry.rotation, registry.scale, registry.position_2d, registry.rotation_2d, registry.scale_2d };
	const float steps [ 6 ] = { 0.001f, 0.0f, 0.0f, 0.001f, 0.0001f, 0.0f };

	for ( int32_t i = 0; i < 6; i++ ) {

		if ( moving [ i ] < 0 )
			continue;

		type_record& record = registry.types [ moving [ i ] ];

		record.replicated = true;

		for ( field_record& field : record.fields )
			field.step = steps [ i ];

	}

}

void world::types_builtin_animation ( type_registry& registry ) {

	stock::text why;
	uint32_t single = 1;
	type_record bone;

	bone.name = stock::text ( "bone_2d" );
	bone.clock = type_clock::TICK;
	bone.size = TYPES_BONE_2D_SIZE;
	bone.align = 4;
	bone.fields.push ( field_make ( "length", field_kind::FLOAT32, 0 ) );
	bone.fields.push ( field_make ( "rest_position", field_kind::RECORD, 4, 1, registry.vector2 ) );
	bone.fields.push ( field_make ( "rest_angle", field_kind::FLOAT32, 12 ) );
	bone.fields.push ( field_make ( "rest_scale", field_kind::RECORD, 16, 1, registry.vector2 ) );
	bone.defaults.fill ( TYPES_BONE_2D_SIZE, 0 );
	types_put_float ( bone.defaults, 0, 1.0f );
	types_put_float ( bone.defaults, 16, 1.0f );
	types_put_float ( bone.defaults, 20, 1.0f );
	types_add ( registry, stock::move ( bone ), registry.bone_2d, why );

	type_record skin;

	skin.name = stock::text ( "skin_2d" );
	skin.clock = type_clock::TICK;
	skin.size = TYPES_SKIN_2D_SIZE;
	skin.align = 8;
	skin.fields.push ( field_make ( "bones", field_kind::ENTITY, 0, TYPES_SKIN_BONES ) );
	skin.fields.push ( field_make ( "weights", field_kind::BUFFER, 64 ) );
	skin.fields.push ( field_make ( "binds", field_kind::BUFFER, 72 ) );
	skin.fields.push ( field_make ( "columns", field_kind::UINT32, 80 ) );
	skin.fields.push ( field_make ( "rows", field_kind::UINT32, 84 ) );
	skin.defaults.fill ( TYPES_SKIN_2D_SIZE, 0 );
	stock::bytes_copy ( skin.defaults.data ( ) + 80, &single, 4 );
	stock::bytes_copy ( skin.defaults.data ( ) + 84, &single, 4 );
	types_add ( registry, stock::move ( skin ), registry.skin_2d, why );

	type_record reach;
	uint32_t chain = 2;
	uint32_t rounds = 10;

	reach.name = stock::text ( "ik_2d" );
	reach.clock = type_clock::TICK;
	reach.size = TYPES_IK_2D_SIZE;
	reach.align = 8;
	reach.fields.push ( field_make ( "target", field_kind::ENTITY, 0 ) );
	reach.fields.push ( field_make ( "kind", field_kind::UINT32, 8 ) );
	reach.fields.back ( ).names.push ( stock::text ( "two_bone" ) );
	reach.fields.back ( ).names.push ( stock::text ( "ccd" ) );
	reach.fields.push ( field_make ( "chain", field_kind::UINT32, 12 ) );
	reach.fields.push ( field_make ( "iterations", field_kind::UINT32, 16 ) );
	reach.fields.push ( field_make ( "weight", field_kind::FLOAT32, 20 ) );
	reach.fields.push ( field_make ( "order", field_kind::INT32, 24 ) );
	reach.fields.push ( field_make ( "flip", field_kind::BOOLEAN, 28 ) );
	reach.defaults.fill ( TYPES_IK_2D_SIZE, 0 );
	stock::bytes_copy ( reach.defaults.data ( ) + 12, &chain, 4 );
	stock::bytes_copy ( reach.defaults.data ( ) + 16, &rounds, 4 );
	types_put_float ( reach.defaults, 20, 1.0f );
	types_add ( registry, stock::move ( reach ), registry.ik_2d, why );

	type_record clip;

	clip.name = stock::text ( "clip_2d" );
	clip.clock = type_clock::TICK;
	clip.size = TYPES_CLIP_2D_SIZE;
	clip.align = 8;
	clip.fields.push ( field_make ( "tracks", field_kind::BUFFER, 0 ) );
	clip.fields.push ( field_make ( "names", field_kind::TEXT, 8 ) );
	clip.fields.push ( field_make ( "length", field_kind::FLOAT32, 16 ) );
	clip.fields.push ( field_make ( "rate", field_kind::FLOAT32, 20 ) );
	clip.fields.push ( field_make ( "loop", field_kind::BOOLEAN, 24 ) );
	clip.defaults.fill ( TYPES_CLIP_2D_SIZE, 0 );
	types_put_float ( clip.defaults, 16, 1.0f );
	types_put_float ( clip.defaults, 20, 30.0f );
	clip.defaults [ 24 ] = 1;
	types_add ( registry, stock::move ( clip ), registry.clip_2d, why );

	type_record animator;

	animator.name = stock::text ( "animator_2d" );
	animator.clock = type_clock::TICK;
	animator.size = TYPES_ANIMATOR_2D_SIZE;
	animator.align = 8;
	animator.fields.push ( field_make ( "clip", field_kind::ENTITY, 0 ) );
	animator.fields.push ( field_make ( "next", field_kind::ENTITY, 8 ) );
	animator.fields.push ( field_make ( "time", field_kind::FLOAT32, 16 ) );
	animator.fields.push ( field_make ( "speed", field_kind::FLOAT32, 20 ) );
	animator.fields.push ( field_make ( "next_time", field_kind::FLOAT32, 24 ) );
	animator.fields.push ( field_make ( "fade", field_kind::FLOAT32, 28 ) );
	animator.fields.push ( field_make ( "faded", field_kind::FLOAT32, 32 ) );
	animator.fields.push ( field_make ( "playing", field_kind::BOOLEAN, 36 ) );
	animator.defaults.fill ( TYPES_ANIMATOR_2D_SIZE, 0 );
	types_put_float ( animator.defaults, 20, 1.0f );
	types_put_float ( animator.defaults, 28, 0.25f );
	animator.defaults [ 36 ] = 1;
	types_add ( registry, stock::move ( animator ), registry.animator_2d, why );

	type_record heard;

	heard.name = stock::text ( "animation_event_2d" );
	heard.role = type_role::EVENT;
	heard.clock = type_clock::TICK;
	heard.size = TYPES_ANIMATION_EVENT_2D_SIZE;
	heard.align = 8;
	heard.fields.push ( field_make ( "who", field_kind::ENTITY, 0 ) );
	heard.fields.push ( field_make ( "clip", field_kind::ENTITY, 8 ) );
	heard.fields.push ( field_make ( "key", field_kind::UINT32, 16 ) );
	heard.fields.push ( field_make ( "time", field_kind::FLOAT32, 20 ) );
	heard.defaults.fill ( TYPES_ANIMATION_EVENT_2D_SIZE, 0 );
	types_add ( registry, stock::move ( heard ), registry.animation_event_2d, why );

}

void world::types_builtin_skeletal ( type_registry& registry ) {

	stock::text why;
	type_record skeleton;

	skeleton.name = stock::text ( "skeleton_3d" );
	skeleton.clock = type_clock::TICK;
	skeleton.size = TYPES_SKELETON_3D_SIZE;
	skeleton.align = 8;
	skeleton.fields.push ( field_make ( "pose", field_kind::BUFFER, 0 ) );
	skeleton.fields.push ( field_make ( "before", field_kind::BUFFER, 8 ) );
	skeleton.fields.push ( field_make ( "joints", field_kind::UINT32, 16 ) );
	skeleton.fields.push ( field_make ( "weights", field_kind::UINT32, 20 ) );
	skeleton.fields.push ( field_make ( "moved", field_kind::RECORD, 24, 1, registry.vector3 ) );
	skeleton.defaults.fill ( TYPES_SKELETON_3D_SIZE, 0 );
	types_add ( registry, stock::move ( skeleton ), registry.skeleton_3d, why );

	type_record animator;

	animator.name = stock::text ( "animator_3d" );
	animator.clock = type_clock::TICK;
	animator.size = TYPES_ANIMATOR_3D_SIZE;
	animator.align = 8;
	animator.fields.push ( field_make ( "machine", field_kind::TEXT, 0 ) );
	animator.fields.push ( field_make ( "clip", field_kind::TEXT, 8 ) );
	animator.fields.push ( field_make ( "next", field_kind::TEXT, 16 ) );
	animator.fields.push ( field_make ( "time", field_kind::FLOAT32, 24 ) );
	animator.fields.push ( field_make ( "speed", field_kind::FLOAT32, 28 ) );
	animator.fields.push ( field_make ( "next_time", field_kind::FLOAT32, 32 ) );
	animator.fields.push ( field_make ( "fade", field_kind::FLOAT32, 36 ) );
	animator.fields.push ( field_make ( "faded", field_kind::FLOAT32, 40 ) );
	animator.fields.push ( field_make ( "loop", field_kind::BOOLEAN, 44 ) );
	animator.fields.push ( field_make ( "playing", field_kind::BOOLEAN, 45 ) );
	animator.fields.push ( field_make ( "root_motion", field_kind::BOOLEAN, 46 ) );
	animator.fields.push ( field_make ( "keys", field_kind::UINT32, 48, TYPES_ANIMATOR_3D_KEYS ) );
	animator.fields.push ( field_make ( "values", field_kind::FLOAT32, 48 + TYPES_ANIMATOR_3D_KEYS * 4, TYPES_ANIMATOR_3D_KEYS ) );
	animator.fields.push ( field_make ( "state", field_kind::BUFFER, TYPES_ANIMATOR_3D_STATE ) );
	animator.defaults.fill ( TYPES_ANIMATOR_3D_SIZE, 0 );
	types_put_float ( animator.defaults, 28, 1.0f );
	types_put_float ( animator.defaults, 36, 0.25f );
	animator.defaults [ 44 ] = 1;
	animator.defaults [ 45 ] = 1;
	types_add ( registry, stock::move ( animator ), registry.animator_3d, why );

	type_record heard;

	heard.name = stock::text ( "animation_event_3d" );
	heard.role = type_role::EVENT;
	heard.clock = type_clock::TICK;
	heard.size = TYPES_ANIMATION_EVENT_3D_SIZE;
	heard.align = 8;
	heard.fields.push ( field_make ( "who", field_kind::ENTITY, 0 ) );
	heard.fields.push ( field_make ( "clip", field_kind::UINT32, 8 ) );
	heard.fields.push ( field_make ( "key", field_kind::UINT32, 12 ) );
	heard.fields.push ( field_make ( "time", field_kind::FLOAT32, 16 ) );
	heard.defaults.fill ( TYPES_ANIMATION_EVENT_3D_SIZE, 0 );
	types_add ( registry, stock::move ( heard ), registry.animation_event_3d, why );

	type_record reach;
	uint32_t one_link = 1;

	reach.name = stock::text ( "ik_3d" );
	reach.clock = type_clock::TICK;
	reach.size = TYPES_IK_3D_SIZE;
	reach.align = 8;
	reach.fields.push ( field_make ( "kind", field_kind::UINT32, 0 ) );
	reach.fields.back ( ).names.push ( stock::text ( "two_bone" ) );
	reach.fields.back ( ).names.push ( stock::text ( "aim" ) );
	reach.fields.back ( ).names.push ( stock::text ( "look" ) );
	reach.fields.push ( field_make ( "joint", field_kind::TEXT, 8 ) );
	reach.fields.push ( field_make ( "target", field_kind::ENTITY, 16 ) );
	reach.fields.push ( field_make ( "offset", field_kind::RECORD, 24, 1, registry.vector3 ) );
	reach.fields.push ( field_make ( "pole", field_kind::RECORD, 36, 1, registry.vector3 ) );
	reach.fields.push ( field_make ( "axis", field_kind::RECORD, 48, 1, registry.vector3 ) );
	reach.fields.push ( field_make ( "weight", field_kind::FLOAT32, 60 ) );
	reach.fields.push ( field_make ( "chain", field_kind::UINT32, 64 ) );
	reach.fields.push ( field_make ( "weights", field_kind::FLOAT32, 68, TYPES_IK_3D_LINKS ) );
	reach.fields.push ( field_make ( "limit", field_kind::FLOAT32, 68 + TYPES_IK_3D_LINKS * 4 ) );
	reach.fields.push ( field_make ( "order", field_kind::INT32, TYPES_IK_3D_ORDER ) );
	reach.defaults.fill ( TYPES_IK_3D_SIZE, 0 );
	types_put_float ( reach.defaults, 56, 1.0f );
	types_put_float ( reach.defaults, 60, 1.0f );
	stock::bytes_copy ( reach.defaults.data ( ) + 64, &one_link, 4 );

	for ( int32_t i = 0; i < TYPES_IK_3D_LINKS; i++ )
		types_put_float ( reach.defaults, 68 + i * 4, 1.0f );

	types_add ( registry, stock::move ( reach ), registry.ik_3d, why );

	type_record feet;
	uint32_t every = 0xFFFFFFFFu;

	feet.name = stock::text ( "feet_3d" );
	feet.clock = type_clock::TICK;
	feet.size = TYPES_FEET_3D_SIZE;
	feet.align = 8;
	feet.fields.push ( field_make ( "left", field_kind::TEXT, 0 ) );
	feet.fields.push ( field_make ( "right", field_kind::TEXT, 8 ) );
	feet.fields.push ( field_make ( "height", field_kind::FLOAT32, 16 ) );
	feet.fields.push ( field_make ( "above", field_kind::FLOAT32, 20 ) );
	feet.fields.push ( field_make ( "reach", field_kind::FLOAT32, 24 ) );
	feet.fields.push ( field_make ( "layers", field_kind::UINT32, 28 ) );
	feet.fields.push ( field_make ( "weight", field_kind::FLOAT32, 32 ) );
	feet.fields.push ( field_make ( "pole", field_kind::RECORD, 36, 1, registry.vector3 ) );
	feet.fields.push ( field_make ( "hips", field_kind::BOOLEAN, 48 ) );
	feet.defaults.fill ( TYPES_FEET_3D_SIZE, 0 );
	types_put_float ( feet.defaults, 20, 0.5f );
	types_put_float ( feet.defaults, 24, 0.6f );
	stock::bytes_copy ( feet.defaults.data ( ) + 28, &every, 4 );
	types_put_float ( feet.defaults, 32, 1.0f );
	types_put_float ( feet.defaults, 44, 1.0f );
	feet.defaults [ 48 ] = 1;
	types_add ( registry, stock::move ( feet ), registry.feet_3d, why );

	type_record doll;
	uint32_t last_layer = 31;

	doll.name = stock::text ( "ragdoll_3d" );
	doll.clock = type_clock::TICK;
	doll.size = TYPES_RAGDOLL_3D_SIZE;
	doll.align = 8;
	doll.fields.push ( field_make ( "active", field_kind::BOOLEAN, 0 ) );
	doll.fields.push ( field_make ( "ragdolled", field_kind::BOOLEAN, 1 ) );
	doll.fields.push ( field_make ( "recover", field_kind::FLOAT32, 4 ) );
	doll.fields.push ( field_make ( "faded", field_kind::FLOAT32, 8 ) );
	doll.fields.push ( field_make ( "mass", field_kind::FLOAT32, 12 ) );
	doll.fields.push ( field_make ( "layer", field_kind::UINT32, 16 ) );
	doll.fields.push ( field_make ( "react", field_kind::FLOAT32, 20 ) );
	doll.fields.push ( field_make ( "stiffness", field_kind::FLOAT32, 24 ) );
	doll.fields.push ( field_make ( "damping", field_kind::FLOAT32, 28 ) );
	doll.fields.push ( field_make ( "description", field_kind::TEXT, 32 ) );
	doll.fields.push ( field_make ( "state", field_kind::BUFFER, 40 ) );
	doll.fields.push ( field_make ( "back", field_kind::BUFFER, 48 ) );
	doll.fields.push ( field_make ( "reaction", field_kind::BUFFER, 56 ) );
	doll.defaults.fill ( TYPES_RAGDOLL_3D_SIZE, 0 );
	types_put_float ( doll.defaults, 4, 0.5f );
	types_put_float ( doll.defaults, 8, 0.5f );
	types_put_float ( doll.defaults, 12, 70.0f );
	stock::bytes_copy ( doll.defaults.data ( ) + 16, &last_layer, 4 );
	types_put_float ( doll.defaults, 20, 5.0f );
	types_put_float ( doll.defaults, 24, 80.0f );
	types_put_float ( doll.defaults, 28, 12.0f );
	types_add ( registry, stock::move ( doll ), registry.ragdoll_3d, why );

	type_record hit;

	hit.name = stock::text ( "hit_3d" );
	hit.role = type_role::EVENT;
	hit.clock = type_clock::TICK;
	hit.size = TYPES_HIT_3D_SIZE;
	hit.align = 8;
	hit.fields.push ( field_make ( "who", field_kind::ENTITY, 0 ) );
	hit.fields.push ( field_make ( "point", field_kind::RECORD, 8, 1, registry.vector3 ) );
	hit.fields.push ( field_make ( "impulse", field_kind::RECORD, 20, 1, registry.vector3 ) );
	hit.defaults.fill ( TYPES_HIT_3D_SIZE, 0 );
	types_add ( registry, stock::move ( hit ), registry.hit_3d, why );

}

void world::types_builtin_navigation ( type_registry& registry ) {

	stock::text why;
	const char* froms [ 2 ] = { "scene", "children" };
	const char* states [ 4 ] = { "idle", "moving", "arrived", "blocked" };
	uint32_t everything = 0xFFFFFFFFu;
	int32_t cells = 64;

	auto make = [ ] ( const char* name, int32_t size, int32_t align ) {

		type_record made;

		made.name = stock::text ( name );
		made.role = type_role::COMPONENT;
		made.clock = type_clock::TICK;
		made.size = size;
		made.align = align;
		made.defaults.fill ( size, 0 );

		return made;

	};

	type_record mesh = make ( "nav_mesh_3d", TYPES_NAV_MESH_3D_SIZE, 8 );

	mesh.fields.push ( field_make ( "agent_radius", field_kind::FLOAT32, 0 ) );
	mesh.fields.push ( field_make ( "agent_height", field_kind::FLOAT32, 4 ) );
	mesh.fields.push ( field_make ( "climb", field_kind::FLOAT32, 8 ) );
	mesh.fields.push ( field_make ( "slope", field_kind::FLOAT32, 12 ) );
	mesh.fields.push ( field_make ( "cell_size", field_kind::FLOAT32, 16 ) );
	mesh.fields.push ( field_make ( "tile_cells", field_kind::INT32, 20 ) );
	mesh.fields.push ( field_make ( "from", field_kind::UINT32, 24 ) );

	for ( const char* one : froms )
		mesh.fields.back ( ).names.push ( stock::text ( one ) );

	mesh.fields.push ( field_make ( "layers", field_kind::UINT32, 28 ) );
	mesh.fields.push ( field_make ( "built", field_kind::UINT64, 32 ) );
	mesh.fields.push ( field_make ( "baked", field_kind::BUFFER, 40 ) );
	types_put_float ( mesh.defaults, 0, 0.4f );
	types_put_float ( mesh.defaults, 4, 2.0f );
	types_put_float ( mesh.defaults, 8, 0.4f );
	types_put_float ( mesh.defaults, 12, 45.0f );
	types_put_float ( mesh.defaults, 16, 0.2f );
	stock::bytes_copy ( mesh.defaults.data ( ) + 20, &cells, 4 );
	stock::bytes_copy ( mesh.defaults.data ( ) + 28, &everything, 4 );
	types_add ( registry, stock::move ( mesh ), registry.nav_mesh_3d, why );

	type_record agent = make ( "nav_agent_3d", TYPES_NAV_AGENT_3D_SIZE, 8 );

	agent.fields.push ( field_make ( "target", field_kind::RECORD, 0, 1, registry.vector3 ) );
	agent.fields.push ( field_make ( "going", field_kind::BOOLEAN, 12 ) );
	agent.fields.push ( field_make ( "face", field_kind::BOOLEAN, 13 ) );
	agent.fields.push ( field_make ( "speed", field_kind::FLOAT32, 16 ) );
	agent.fields.push ( field_make ( "acceleration", field_kind::FLOAT32, 20 ) );
	agent.fields.push ( field_make ( "radius", field_kind::FLOAT32, 24 ) );
	agent.fields.push ( field_make ( "height", field_kind::FLOAT32, 28 ) );
	agent.fields.push ( field_make ( "stopping", field_kind::FLOAT32, 32 ) );
	agent.fields.push ( field_make ( "lift", field_kind::FLOAT32, 36 ) );
	agent.fields.push ( field_make ( "state", field_kind::UINT32, 40 ) );

	for ( const char* one : states )
		agent.fields.back ( ).names.push ( stock::text ( one ) );

	agent.fields.push ( field_make ( "corner", field_kind::INT32, 44 ) );
	agent.fields.push ( field_make ( "velocity", field_kind::RECORD, 48, 1, registry.vector3 ) );
	agent.fields.push ( field_make ( "planned", field_kind::RECORD, 60, 1, registry.vector3 ) );
	agent.fields.push ( field_make ( "mesh", field_kind::ENTITY, 72 ) );
	agent.fields.push ( field_make ( "path", field_kind::BUFFER, 80 ) );
	agent.defaults [ 13 ] = 1;
	types_put_float ( agent.defaults, 16, 3.5f );
	types_put_float ( agent.defaults, 20, 8.0f );
	types_put_float ( agent.defaults, 24, 0.4f );
	types_put_float ( agent.defaults, 28, 2.0f );
	types_put_float ( agent.defaults, 32, 0.1f );
	types_add ( registry, stock::move ( agent ), registry.nav_agent_3d, why );

	type_record area = make ( "nav_area_3d", TYPES_NAV_AREA_3D_SIZE, 4 );

	area.fields.push ( field_make ( "size", field_kind::RECORD, 0, 1, registry.vector3 ) );
	area.fields.push ( field_make ( "cost", field_kind::FLOAT32, 12 ) );
	area.fields.push ( field_make ( "blocked", field_kind::BOOLEAN, 16 ) );

	for ( int32_t i = 0; i < 3; i++ )
		types_put_float ( area.defaults, i * 4, 1.0f );

	types_put_float ( area.defaults, 12, 2.0f );
	types_add ( registry, stock::move ( area ), registry.nav_area_3d, why );

	type_record link = make ( "nav_link_3d", TYPES_NAV_LINK_3D_SIZE, 4 );

	link.fields.push ( field_make ( "end", field_kind::RECORD, 0, 1, registry.vector3 ) );
	link.fields.push ( field_make ( "cost", field_kind::FLOAT32, 12 ) );
	link.fields.push ( field_make ( "both_ways", field_kind::BOOLEAN, 16 ) );
	types_put_float ( link.defaults, 8, 2.0f );
	types_put_float ( link.defaults, 12, 1.0f );
	link.defaults [ 16 ] = 1;
	types_add ( registry, stock::move ( link ), registry.nav_link_3d, why );

}

void world::types_builtin_tiles ( type_registry& registry ) {

	stock::text why;
	type_record tiles;
	uint32_t single = 1;
	uint32_t side = 16;

	tiles.name = stock::text ( "tile_map_2d" );
	tiles.role = type_role::COMPONENT;
	tiles.clock = type_clock::TICK;
	tiles.size = TYPES_TILE_MAP_2D_SIZE;
	tiles.align = 8;
	tiles.fields.push ( field_asset ( "picture", 0, TYPES_ASSET_PICTURE ) );
	tiles.fields.push ( field_make ( "cells", field_kind::BUFFER, 8 ) );
	tiles.fields.push ( field_color ( "color", 16, registry.vector4 ) );
	tiles.fields.push ( field_make ( "cell", field_kind::RECORD, 32, 1, registry.vector2 ) );
	tiles.fields.push ( field_make ( "columns", field_kind::UINT32, 40 ) );
	tiles.fields.push ( field_make ( "rows", field_kind::UINT32, 44 ) );
	tiles.fields.push ( field_make ( "width", field_kind::UINT32, 48 ) );
	tiles.fields.push ( field_make ( "height", field_kind::UINT32, 52 ) );
	tiles.fields.push ( field_make ( "smooth", field_kind::BOOLEAN, 56 ) );
	tiles.fields.push ( field_make ( "solid", field_kind::BOOLEAN, 57 ) );
	tiles.fields.push ( field_make ( "layer", field_kind::UINT32, 60 ) );
	tiles.defaults.fill ( TYPES_TILE_MAP_2D_SIZE, 0 );

	for ( int32_t i = 0; i < 4; i++ )
		types_put_float ( tiles.defaults, 16 + i * 4, 1.0f );

	types_put_float ( tiles.defaults, 32, 1.0f );
	types_put_float ( tiles.defaults, 36, 1.0f );
	stock::bytes_copy ( tiles.defaults.data ( ) + 40, &single, 4 );
	stock::bytes_copy ( tiles.defaults.data ( ) + 44, &single, 4 );
	stock::bytes_copy ( tiles.defaults.data ( ) + 48, &side, 4 );
	stock::bytes_copy ( tiles.defaults.data ( ) + 52, &side, 4 );
	types_add ( registry, stock::move ( tiles ), registry.tile_map_2d, why );

	type_record lights;

	lights.name = stock::text ( "light_2d" );
	lights.clock = type_clock::TICK;
	lights.size = TYPES_LIGHT_2D_SIZE;
	lights.align = 4;
	lights.fields.push ( field_make ( "kind", field_kind::UINT32, 0 ) );
	lights.fields.back ( ).names.push ( stock::text ( "point" ) );
	lights.fields.back ( ).names.push ( stock::text ( "global" ) );
	lights.fields.push ( field_color ( "color", 4, registry.vector4 ) );
	lights.fields.push ( field_make ( "intensity", field_kind::FLOAT32, 20 ) );
	lights.fields.push ( field_make ( "radius", field_kind::FLOAT32, 24 ) );
	lights.fields.push ( field_make ( "shadows", field_kind::BOOLEAN, 28 ) );
	lights.fields.push ( field_make ( "height", field_kind::FLOAT32, 32 ) );
	lights.defaults.fill ( TYPES_LIGHT_2D_SIZE, 0 );
	types_put_float ( lights.defaults, 4, 1.0f );
	types_put_float ( lights.defaults, 8, 0.86f );
	types_put_float ( lights.defaults, 12, 0.62f );
	types_put_float ( lights.defaults, 16, 1.0f );
	types_put_float ( lights.defaults, 20, 1.0f );
	types_put_float ( lights.defaults, 24, 4.0f );
	types_put_float ( lights.defaults, 32, 1.0f );
	types_add ( registry, stock::move ( lights ), registry.light_2d, why );

	type_record object;
	const char* shapes [ 7 ] = { "rectangle", "ellipse", "point", "polygon", "polyline", "tile", "text" };

	object.name = stock::text ( "object_2d" );
	object.clock = type_clock::TICK;
	object.size = TYPES_OBJECT_2D_SIZE;
	object.align = 8;
	object.fields.push ( field_make ( "kind", field_kind::TEXT, 0 ) );
	object.fields.push ( field_make ( "properties", field_kind::TEXT, 8 ) );
	object.fields.push ( field_make ( "points", field_kind::BUFFER, 16 ) );
	object.fields.push ( field_make ( "size", field_kind::RECORD, 24, 1, registry.vector2 ) );
	object.fields.push ( field_make ( "shape", field_kind::UINT32, 32 ) );

	for ( const char* one : shapes )
		object.fields.back ( ).names.push ( stock::text ( one ) );

	object.defaults.fill ( TYPES_OBJECT_2D_SIZE, 0 );
	types_add ( registry, stock::move ( object ), registry.object_2d, why );

}

void world::types_builtin_components ( type_registry& registry ) {

	stock::text why;

	auto add = [ & ] ( const char* name, type_clock clock, int32_t size, int32_t align, int32_t& slot ) -> type_record {

		type_record made;

		made.name = stock::text ( name );
		made.clock = clock;
		made.size = size;
		made.align = align;
		slot = TYPES_NONE;

		return made;

	};

	type_record parent = add ( "parent", type_clock::TICK, 16, 8, registry.parent );

	parent.fields.push ( field_make ( "entity", field_kind::ENTITY, 0 ) );
	parent.fields.push ( field_make ( "order", field_kind::INT32, 8 ) );
	types_add ( registry, stock::move ( parent ), registry.parent, why );

	type_record children = add ( "children", type_clock::TICK, 8, 8, registry.children );

	children.fields.push ( field_make ( "list", field_kind::BUFFER, 0 ) );
	types_add ( registry, stock::move ( children ), registry.children, why );

	type_record position = add ( "position", type_clock::TICK, 24, 8, registry.position );

	position.fields.push ( field_make ( "value", field_kind::RECORD, 0, 1, registry.vector3d ) );
	types_add ( registry, stock::move ( position ), registry.position, why );

	type_record rotation = add ( "rotation", type_clock::TICK, 16, 4, registry.rotation );

	rotation.fields.push ( field_make ( "value", field_kind::RECORD, 0, 1, registry.quaternion ) );
	types_add ( registry, stock::move ( rotation ), registry.rotation, why );

	type_record scale = add ( "scale", type_clock::TICK, 12, 4, registry.scale );

	scale.fields.push ( field_make ( "value", field_kind::RECORD, 0, 1, registry.vector3 ) );
	scale.defaults.fill ( 12, 0 );

	for ( int32_t i = 0; i < 3; i++ )
		types_put_float ( scale.defaults, i * 4, 1.0f );

	types_add ( registry, stock::move ( scale ), registry.scale, why );

	type_record position_2d = add ( "position_2d", type_clock::TICK, 16, 8, registry.position_2d );

	position_2d.fields.push ( field_make ( "value", field_kind::RECORD, 0, 1, registry.vector2d ) );
	types_add ( registry, stock::move ( position_2d ), registry.position_2d, why );

	type_record rotation_2d = add ( "rotation_2d", type_clock::TICK, 4, 4, registry.rotation_2d );

	rotation_2d.fields.push ( field_make ( "angle", field_kind::FLOAT32, 0 ) );
	types_add ( registry, stock::move ( rotation_2d ), registry.rotation_2d, why );

	type_record scale_2d = add ( "scale_2d", type_clock::TICK, 8, 4, registry.scale_2d );

	scale_2d.fields.push ( field_make ( "value", field_kind::RECORD, 0, 1, registry.vector2 ) );
	scale_2d.defaults.fill ( 8, 0 );
	types_put_float ( scale_2d.defaults, 0, 1.0f );
	types_put_float ( scale_2d.defaults, 4, 1.0f );
	types_add ( registry, stock::move ( scale_2d ), registry.scale_2d, why );

	type_record placed = add ( "world_transform", type_clock::FRAME, 56, 8, registry.world_transform );

	placed.fields.push ( field_make ( "position", field_kind::RECORD, 0, 1, registry.vector3d ) );
	placed.fields.push ( field_make ( "rotation", field_kind::RECORD, 24, 1, registry.quaternion ) );
	placed.fields.push ( field_make ( "scale", field_kind::RECORD, 40, 1, registry.vector3 ) );
	placed.defaults.fill ( 56, 0 );
	types_put_float ( placed.defaults, 36, 1.0f );

	for ( int32_t i = 0; i < 3; i++ )
		types_put_float ( placed.defaults, 40 + i * 4, 1.0f );

	types_add ( registry, stock::move ( placed ), registry.world_transform, why );

	type_record tick = add ( "tick", type_clock::TICK, 24, 8, registry.tick );

	tick.role = type_role::RESOURCE;
	tick.fields.push ( field_make ( "step", field_kind::FLOAT64, 0 ) );
	tick.fields.push ( field_make ( "number", field_kind::INT64, 8 ) );
	tick.fields.push ( field_make ( "rate", field_kind::INT32, 16 ) );
	tick.defaults.fill ( 24, 0 );
	tick.defaults [ 16 ] = 60;
	types_add ( registry, stock::move ( tick ), registry.tick, why );

	type_record input = add ( "input", type_clock::TICK, TYPES_INPUT_SIZE, 4, registry.input );

	input.role = type_role::RESOURCE;
	input.fields.push ( field_make ( "move", field_kind::RECORD, 0, 1, registry.vector2 ) );
	input.fields.push ( field_make ( "look", field_kind::RECORD, 8, 1, registry.vector2 ) );
	input.fields.push ( field_make ( "buttons", field_kind::UINT32, 16 ) );
	input.fields.push ( field_make ( "pressed", field_kind::UINT32, 20 ) );
	input.fields.push ( field_make ( "event_count", field_kind::UINT32, 24 ) );
	input.fields.push ( field_make ( "events", field_kind::RECORD, 28, TYPES_INPUT_EVENTS, registry.input_event ) );
	types_add ( registry, stock::move ( input ), registry.input, why );

	type_record entry = add ( "scene_entry", type_clock::TICK, 16, 8, registry.scene_entry );

	entry.fields.push ( field_make ( "id", field_kind::UINT64, 0 ) );
	entry.fields.push ( field_make ( "scene", field_kind::UINT32, 8 ) );
	types_add ( registry, stock::move ( entry ), registry.scene_entry, why );

	type_record member = add ( "pattern_member", type_clock::TICK, 32, 8, registry.pattern_member );

	member.fields.push ( field_make ( "pattern", field_kind::UINT64, 0 ) );
	member.fields.push ( field_make ( "source", field_kind::UINT64, 8 ) );
	member.fields.push ( field_make ( "instance", field_kind::UINT64, 16 ) );
	member.fields.push ( field_make ( "overrides", field_kind::TEXT, 24 ) );
	types_add ( registry, stock::move ( member ), registry.pattern_member, why );

	type_record view = add ( "view", type_clock::FRAME, 24, 8, registry.view );

	view.role = type_role::RESOURCE;
	view.fields.push ( field_make ( "width", field_kind::INT32, 0 ) );
	view.fields.push ( field_make ( "height", field_kind::INT32, 4 ) );
	view.fields.push ( field_make ( "blend", field_kind::FLOAT32, 8 ) );
	view.fields.push ( field_make ( "time", field_kind::FLOAT64, 16 ) );
	types_add ( registry, stock::move ( view ), registry.view, why );

	type_record shape_2d = add ( "shape_2d", type_clock::TICK, 20, 4, registry.shape_2d );

	shape_2d.fields.push ( field_make ( "kind", field_kind::UINT32, 0 ) );
	shape_2d.fields.push ( field_color ( "color", 4, registry.vector4 ) );
	shape_2d.defaults.fill ( 20, 0 );

	for ( int32_t i = 0; i < 4; i++ )
		types_put_float ( shape_2d.defaults, 4 + i * 4, 1.0f );

	types_add ( registry, stock::move ( shape_2d ), registry.shape_2d, why );

	type_record camera_2d = add ( "camera_2d", type_clock::TICK, TYPES_CAMERA_2D_SIZE, 4, registry.camera_2d );

	camera_2d.fields.push ( field_make ( "height", field_kind::FLOAT32, 0 ) );
	camera_2d.fields.push ( field_color ( "background", 4, registry.vector4 ) );
	camera_2d.fields.push ( field_make ( "pixels", field_kind::FLOAT32, 20 ) );
	camera_2d.defaults.fill ( TYPES_CAMERA_2D_SIZE, 0 );
	types_put_float ( camera_2d.defaults, 0, 10.0f );
	types_add ( registry, stock::move ( camera_2d ), registry.camera_2d, why );

	type_record name = add ( "name", type_clock::TICK, 8, 8, registry.name );

	name.fields.push ( field_make ( "value", field_kind::TEXT, 0 ) );
	types_add ( registry, stock::move ( name ), registry.name, why );

	type_record mesh_3d = add ( "mesh_3d", type_clock::TICK, 28, 4, registry.mesh_3d );

	const char* shapes [ 5 ] = { "cube", "sphere", "plane", "cylinder", "cone" };

	mesh_3d.fields.push ( field_make ( "shape", field_kind::UINT32, 0 ) );

	for ( const char* shape : shapes )
		mesh_3d.fields.back ( ).names.push ( stock::text ( shape ) );

	mesh_3d.fields.push ( field_color ( "color", 4, registry.vector4 ) );
	mesh_3d.fields.push ( field_make ( "metal", field_kind::FLOAT32, 20 ) );
	mesh_3d.fields.push ( field_make ( "rough", field_kind::FLOAT32, 24 ) );
	mesh_3d.defaults.fill ( 28, 0 );

	for ( int32_t i = 0; i < 4; i++ )
		types_put_float ( mesh_3d.defaults, 4 + i * 4, 1.0f );

	types_put_float ( mesh_3d.defaults, 24, 0.5f );
	types_add ( registry, stock::move ( mesh_3d ), registry.mesh_3d, why );

	type_record camera_3d = add ( "camera_3d", type_clock::TICK, 28, 4, registry.camera_3d );
	const float background [ 4 ] = { 0.09f, 0.1f, 0.12f, 1.0f };

	camera_3d.fields.push ( field_make ( "field_y", field_kind::FLOAT32, 0 ) );
	camera_3d.fields.push ( field_make ( "near", field_kind::FLOAT32, 4 ) );
	camera_3d.fields.push ( field_make ( "far", field_kind::FLOAT32, 8 ) );
	camera_3d.fields.push ( field_color ( "background", 12, registry.vector4 ) );
	camera_3d.defaults.fill ( 28, 0 );
	types_put_float ( camera_3d.defaults, 0, 60.0f );
	types_put_float ( camera_3d.defaults, 4, 0.1f );
	types_put_float ( camera_3d.defaults, 8, 1000.0f );

	for ( int32_t i = 0; i < 4; i++ )
		types_put_float ( camera_3d.defaults, 12 + i * 4, background [ i ] );

	types_add ( registry, stock::move ( camera_3d ), registry.camera_3d, why );

	type_record light_3d = add ( "light_3d", type_clock::TICK, TYPES_LIGHT_3D_SIZE, 4, registry.light_3d );
	const float sunlight [ 4 ] = { 1.0f, 0.97f, 0.92f, 1.0f };

	light_3d.fields.push ( field_make ( "kind", field_kind::UINT32, 0 ) );
	light_3d.fields.back ( ).names.push ( stock::text ( "sun" ) );
	light_3d.fields.back ( ).names.push ( stock::text ( "point" ) );
	light_3d.fields.back ( ).names.push ( stock::text ( "spot" ) );
	light_3d.fields.push ( field_color ( "color", 4, registry.vector4 ) );
	light_3d.fields.push ( field_make ( "intensity", field_kind::FLOAT32, 20 ) );
	light_3d.fields.push ( field_make ( "range", field_kind::FLOAT32, 24 ) );
	light_3d.fields.push ( field_make ( "cone", field_kind::FLOAT32, 28 ) );
	light_3d.fields.push ( field_make ( "inner", field_kind::FLOAT32, 32 ) );
	light_3d.fields.push ( field_make ( "shadows", field_kind::BOOLEAN, 36 ) );
	light_3d.defaults.fill ( TYPES_LIGHT_3D_SIZE, 0 );

	for ( int32_t i = 0; i < 4; i++ )
		types_put_float ( light_3d.defaults, 4 + i * 4, sunlight [ i ] );

	types_put_float ( light_3d.defaults, 20, 1.0f );
	types_put_float ( light_3d.defaults, 24, 10.0f );
	types_put_float ( light_3d.defaults, 28, 45.0f );
	types_put_float ( light_3d.defaults, 32, 30.0f );
	light_3d.defaults [ 36 ] = 1;
	types_add ( registry, stock::move ( light_3d ), registry.light_3d, why );

	type_record model_3d = add ( "model_3d", type_clock::TICK, 8, 8, registry.model_3d );

	model_3d.fields.push ( field_asset ( "path", 0, TYPES_ASSET_MODEL ) );
	types_add ( registry, stock::move ( model_3d ), registry.model_3d, why );

	type_record animation_3d = add ( "animation_3d", type_clock::TICK, 24, 8, registry.animation_3d );

	animation_3d.fields.push ( field_make ( "clip", field_kind::TEXT, 0 ) );
	animation_3d.fields.push ( field_make ( "time", field_kind::FLOAT32, 8 ) );
	animation_3d.fields.push ( field_make ( "speed", field_kind::FLOAT32, 12 ) );
	animation_3d.fields.push ( field_make ( "start", field_kind::FLOAT32, 16 ) );
	animation_3d.fields.push ( field_make ( "loop", field_kind::BOOLEAN, 20 ) );
	animation_3d.fields.push ( field_make ( "playing", field_kind::BOOLEAN, 21 ) );
	animation_3d.defaults.fill ( 24, 0 );
	types_put_float ( animation_3d.defaults, 12, 1.0f );
	animation_3d.defaults [ 20 ] = 1;
	animation_3d.defaults [ 21 ] = 1;
	types_add ( registry, stock::move ( animation_3d ), registry.animation_3d, why );

	type_record post_3d = add ( "post_3d", type_clock::TICK, TYPES_POST_3D_SIZE, 4, registry.post_3d );
	uint32_t neutral = TYPES_POST_TONE_NEUTRAL;

	post_3d.fields.push ( field_make ( "exposure", field_kind::FLOAT32, 0 ) );
	post_3d.fields.push ( field_make ( "tone", field_kind::UINT32, 4 ) );
	post_3d.fields.back ( ).names.push ( stock::text ( "none" ) );
	post_3d.fields.back ( ).names.push ( stock::text ( "neutral" ) );
	post_3d.fields.back ( ).names.push ( stock::text ( "filmic" ) );
	post_3d.fields.push ( field_make ( "bloom", field_kind::FLOAT32, 8 ) );
	post_3d.fields.push ( field_make ( "bloom_threshold", field_kind::FLOAT32, 12 ) );
	post_3d.fields.push ( field_make ( "vignette", field_kind::FLOAT32, 16 ) );
	post_3d.fields.push ( field_make ( "saturation", field_kind::FLOAT32, 20 ) );
	post_3d.fields.push ( field_make ( "contrast", field_kind::FLOAT32, 24 ) );
	post_3d.fields.push ( field_make ( "smoothing", field_kind::FLOAT32, 28 ) );
	post_3d.defaults.fill ( TYPES_POST_3D_SIZE, 0 );
	stock::bytes_copy ( post_3d.defaults.data ( ) + 4, &neutral, 4 );
	types_put_float ( post_3d.defaults, 8, 0.3f );
	types_put_float ( post_3d.defaults, 12, 1.0f );
	types_put_float ( post_3d.defaults, 20, 1.0f );
	types_put_float ( post_3d.defaults, 24, 1.0f );
	types_put_float ( post_3d.defaults, 28, 1.0f );
	types_add ( registry, stock::move ( post_3d ), registry.post_3d, why );

	type_record sky_3d = add ( "sky_3d", type_clock::TICK, TYPES_SKY_3D_SIZE, 8, registry.sky_3d );
	const float top [ 4 ] = { 0.22f, 0.4f, 0.75f, 1.0f };
	const float horizon [ 4 ] = { 0.65f, 0.74f, 0.85f, 1.0f };
	const float ground [ 4 ] = { 0.25f, 0.23f, 0.21f, 1.0f };

	sky_3d.fields.push ( field_color ( "top", 0, registry.vector4 ) );
	sky_3d.fields.push ( field_color ( "horizon", 16, registry.vector4 ) );
	sky_3d.fields.push ( field_color ( "ground", 32, registry.vector4 ) );
	sky_3d.fields.push ( field_make ( "intensity", field_kind::FLOAT32, 48 ) );
	sky_3d.fields.push ( field_make ( "sun_size", field_kind::FLOAT32, 52 ) );
	sky_3d.fields.push ( field_make ( "light", field_kind::FLOAT32, 56 ) );
	sky_3d.fields.push ( field_make ( "turn", field_kind::FLOAT32, 60 ) );
	sky_3d.fields.push ( field_asset ( "picture", 64, TYPES_ASSET_PICTURE ) );
	sky_3d.defaults.fill ( TYPES_SKY_3D_SIZE, 0 );

	for ( int32_t i = 0; i < 4; i++ ) {

		types_put_float ( sky_3d.defaults, i * 4, top [ i ] );
		types_put_float ( sky_3d.defaults, 16 + i * 4, horizon [ i ] );
		types_put_float ( sky_3d.defaults, 32 + i * 4, ground [ i ] );

	}

	types_put_float ( sky_3d.defaults, 48, 1.0f );
	types_put_float ( sky_3d.defaults, 52, 1.0f );
	types_put_float ( sky_3d.defaults, 56, 0.5f );
	types_add ( registry, stock::move ( sky_3d ), registry.sky_3d, why );

	type_record sprite_3d = add ( "sprite_3d", type_clock::TICK, TYPES_SPRITE_3D_SIZE, 8, registry.sprite_3d );

	sprite_3d.fields.push ( field_asset ( "picture", 0, TYPES_ASSET_PICTURE ) );
	sprite_3d.fields.push ( field_color ( "color", 8, registry.vector4 ) );
	sprite_3d.fields.push ( field_make ( "size", field_kind::RECORD, 24, 1, registry.vector2 ) );
	sprite_3d.fields.push ( field_make ( "pivot", field_kind::RECORD, 32, 1, registry.vector2 ) );
	sprite_3d.fields.push ( field_make ( "facing", field_kind::UINT32, 40 ) );
	sprite_3d.fields.back ( ).names.push ( stock::text ( "flat" ) );
	sprite_3d.fields.back ( ).names.push ( stock::text ( "camera" ) );
	sprite_3d.fields.back ( ).names.push ( stock::text ( "upright" ) );
	sprite_3d.fields.push ( field_make ( "cutout", field_kind::FLOAT32, 44 ) );
	sprite_3d.fields.push ( field_make ( "shadows", field_kind::BOOLEAN, 48 ) );
	sprite_3d.fields.push ( field_make ( "smooth", field_kind::BOOLEAN, 49 ) );
	sprite_3d.defaults.fill ( TYPES_SPRITE_3D_SIZE, 0 );

	for ( int32_t i = 0; i < 4; i++ )
		types_put_float ( sprite_3d.defaults, 8 + i * 4, 1.0f );

	types_put_float ( sprite_3d.defaults, 24, 1.0f );
	types_put_float ( sprite_3d.defaults, 28, 1.0f );
	types_put_float ( sprite_3d.defaults, 32, 0.5f );
	types_put_float ( sprite_3d.defaults, 44, 0.5f );
	sprite_3d.defaults [ 48 ] = 1;
	sprite_3d.defaults [ 49 ] = 1;
	types_add ( registry, stock::move ( sprite_3d ), registry.sprite_3d, why );

	type_record sound_3d = add ( "sound_3d", type_clock::TICK, TYPES_SOUND_3D_SIZE, 8, registry.sound_3d );

	sound_3d.fields.push ( field_asset ( "clip", 0, TYPES_ASSET_SOUND ) );
	sound_3d.fields.push ( field_make ( "volume", field_kind::FLOAT32, 8 ) );
	sound_3d.fields.push ( field_make ( "pitch", field_kind::FLOAT32, 12 ) );
	sound_3d.fields.push ( field_make ( "near", field_kind::FLOAT32, 16 ) );
	sound_3d.fields.push ( field_make ( "far", field_kind::FLOAT32, 20 ) );
	sound_3d.fields.push ( field_make ( "loop", field_kind::BOOLEAN, 24 ) );
	sound_3d.fields.push ( field_make ( "playing", field_kind::BOOLEAN, 25 ) );
	sound_3d.fields.push ( field_make ( "bus", field_kind::TEXT, TYPES_SOUND_3D_BUS ) );
	sound_3d.defaults.fill ( TYPES_SOUND_3D_SIZE, 0 );
	types_put_float ( sound_3d.defaults, 8, 1.0f );
	types_put_float ( sound_3d.defaults, 12, 1.0f );
	types_put_float ( sound_3d.defaults, 16, 1.0f );
	types_put_float ( sound_3d.defaults, 20, 40.0f );
	sound_3d.defaults [ 24 ] = 1;
	sound_3d.defaults [ 25 ] = 1;
	types_add ( registry, stock::move ( sound_3d ), registry.sound_3d, why );

	type_record particles_3d = add ( "particles_3d", type_clock::TICK, TYPES_PARTICLES_3D_SIZE, 8, registry.particles_3d );
	uint32_t adding = TYPES_PARTICLES_ADD;
	uint32_t most = 500;

	particles_3d.fields.push ( field_asset ( "picture", 0, TYPES_ASSET_PICTURE ) );
	particles_3d.fields.push ( field_color ( "start", 8, registry.vector4 ) );
	particles_3d.fields.push ( field_color ( "end", 24, registry.vector4 ) );
	particles_3d.fields.push ( field_make ( "size_start", field_kind::FLOAT32, 40 ) );
	particles_3d.fields.push ( field_make ( "size_end", field_kind::FLOAT32, 44 ) );
	particles_3d.fields.push ( field_make ( "rate", field_kind::FLOAT32, 48 ) );
	particles_3d.fields.push ( field_make ( "life", field_kind::FLOAT32, 52 ) );
	particles_3d.fields.push ( field_make ( "speed", field_kind::FLOAT32, 56 ) );
	particles_3d.fields.push ( field_make ( "spread", field_kind::FLOAT32, 60 ) );
	particles_3d.fields.push ( field_make ( "gravity", field_kind::FLOAT32, 64 ) );
	particles_3d.fields.push ( field_make ( "blend", field_kind::UINT32, 68 ) );
	particles_3d.fields.back ( ).names.push ( stock::text ( "alpha" ) );
	particles_3d.fields.back ( ).names.push ( stock::text ( "add" ) );
	particles_3d.fields.push ( field_make ( "most", field_kind::UINT32, 72 ) );
	particles_3d.fields.push ( field_make ( "playing", field_kind::BOOLEAN, 76 ) );
	particles_3d.fields.push ( field_make ( "color_over_life", field_kind::RECORD, TYPES_PARTICLES_OVER_LIFE, 1, registry.gradient ) );
	particles_3d.defaults.fill ( TYPES_PARTICLES_3D_SIZE, 0 );

	for ( int32_t i = 0; i < 4; i++ ) {

		types_put_float ( particles_3d.defaults, 8 + i * 4, 1.0f );
		types_put_float ( particles_3d.defaults, 24 + i * 4, i < 3 ? 1.0f : 0.0f );

	}

	types_put_float ( particles_3d.defaults, 40, 0.3f );
	types_put_float ( particles_3d.defaults, 44, 0.1f );
	types_put_float ( particles_3d.defaults, 48, 20.0f );
	types_put_float ( particles_3d.defaults, 52, 2.0f );
	types_put_float ( particles_3d.defaults, 56, 2.0f );
	types_put_float ( particles_3d.defaults, 60, 25.0f );
	types_put_float ( particles_3d.defaults, 64, 1.0f );
	stock::bytes_copy ( particles_3d.defaults.data ( ) + 68, &adding, 4 );
	stock::bytes_copy ( particles_3d.defaults.data ( ) + 72, &most, 4 );
	particles_3d.defaults [ 76 ] = 1;
	types_add ( registry, stock::move ( particles_3d ), registry.particles_3d, why );

	type_record sprite_2d = add ( "sprite_2d", type_clock::TICK, TYPES_SPRITE_2D_SIZE, 8, registry.sprite_2d );
	uint32_t single = 1;

	sprite_2d.fields.push ( field_asset ( "picture", 0, TYPES_ASSET_PICTURE ) );
	sprite_2d.fields.push ( field_color ( "color", 8, registry.vector4 ) );
	sprite_2d.fields.push ( field_make ( "size", field_kind::RECORD, 24, 1, registry.vector2 ) );
	sprite_2d.fields.push ( field_make ( "pivot", field_kind::RECORD, 32, 1, registry.vector2 ) );
	sprite_2d.fields.push ( field_make ( "frame", field_kind::UINT32, 40 ) );
	sprite_2d.fields.push ( field_make ( "columns", field_kind::UINT32, 44 ) );
	sprite_2d.fields.push ( field_make ( "rows", field_kind::UINT32, 48 ) );
	sprite_2d.fields.push ( field_make ( "flip_x", field_kind::BOOLEAN, 52 ) );
	sprite_2d.fields.push ( field_make ( "flip_y", field_kind::BOOLEAN, 53 ) );
	sprite_2d.fields.push ( field_make ( "smooth", field_kind::BOOLEAN, 54 ) );
	sprite_2d.fields.push ( field_asset ( "normals", 56, TYPES_ASSET_PICTURE ) );
	sprite_2d.defaults.fill ( TYPES_SPRITE_2D_SIZE, 0 );

	for ( int32_t i = 0; i < 4; i++ )
		types_put_float ( sprite_2d.defaults, 8 + i * 4, 1.0f );

	types_put_float ( sprite_2d.defaults, 24, 1.0f );
	types_put_float ( sprite_2d.defaults, 28, 1.0f );
	types_put_float ( sprite_2d.defaults, 32, 0.5f );
	types_put_float ( sprite_2d.defaults, 36, 0.5f );
	stock::bytes_copy ( sprite_2d.defaults.data ( ) + 44, &single, 4 );
	stock::bytes_copy ( sprite_2d.defaults.data ( ) + 48, &single, 4 );
	types_add ( registry, stock::move ( sprite_2d ), registry.sprite_2d, why );

	type_record flipbook = add ( "flipbook", type_clock::TICK, TYPES_FLIPBOOK_SIZE, 4, registry.flipbook );

	flipbook.fields.push ( field_make ( "first", field_kind::UINT32, 0 ) );
	flipbook.fields.push ( field_make ( "count", field_kind::UINT32, 4 ) );
	flipbook.fields.push ( field_make ( "rate", field_kind::FLOAT32, 8 ) );
	flipbook.fields.push ( field_make ( "time", field_kind::FLOAT32, 12 ) );
	flipbook.fields.push ( field_make ( "loop", field_kind::BOOLEAN, 16 ) );
	flipbook.fields.push ( field_make ( "playing", field_kind::BOOLEAN, 17 ) );
	flipbook.defaults.fill ( TYPES_FLIPBOOK_SIZE, 0 );
	stock::bytes_copy ( flipbook.defaults.data ( ) + 4, &single, 4 );
	types_put_float ( flipbook.defaults, 8, 12.0f );
	flipbook.defaults [ 16 ] = 1;
	flipbook.defaults [ 17 ] = 1;
	types_add ( registry, stock::move ( flipbook ), registry.flipbook, why );

}

void world::types_builtin_physics ( type_registry& registry ) {

	stock::text why;
	const char* kinds [ 3 ] = { "dynamic", "kinematic", "static" };
	const char* solids [ 5 ] = { "box", "sphere", "capsule", "cylinder", "cone" };
	const char* flats [ 3 ] = { "box", "circle", "capsule" };
	const char* changes [ 2 ] = { "begin", "end" };

	auto make = [ ] ( const char* name, type_role role, int32_t size, int32_t align ) {

		type_record made;

		made.name = stock::text ( name );
		made.role = role;
		made.size = size;
		made.align = align;
		made.defaults.fill ( size, 0 );

		return made;

	};

	auto named = [ ] ( field_record field, const char* const* names, int32_t count ) {

		for ( int32_t i = 0; i < count; i++ )
			field.names.push ( stock::text ( names [ i ] ) );

		return field;

	};

	type_record body_3d = make ( "rigid_body_3d", type_role::COMPONENT, TYPES_RIGID_BODY_3D_SIZE, 4 );

	body_3d.fields.push ( named ( field_make ( "kind", field_kind::UINT32, 0 ), kinds, 3 ) );
	body_3d.fields.push ( field_make ( "mass", field_kind::FLOAT32, 4 ) );
	body_3d.fields.push ( field_make ( "linear_damping", field_kind::FLOAT32, 8 ) );
	body_3d.fields.push ( field_make ( "angular_damping", field_kind::FLOAT32, 12 ) );
	body_3d.fields.push ( field_make ( "gravity_scale", field_kind::FLOAT32, 16 ) );
	body_3d.fields.push ( field_make ( "velocity", field_kind::RECORD, 20, 1, registry.vector3 ) );
	body_3d.fields.push ( field_make ( "angular_velocity", field_kind::RECORD, 32, 1, registry.vector3 ) );
	body_3d.fields.push ( field_make ( "sleep_time", field_kind::FLOAT32, 44 ) );
	body_3d.fields.push ( field_make ( "can_sleep", field_kind::BOOLEAN, 48 ) );
	body_3d.fields.push ( field_make ( "asleep", field_kind::BOOLEAN, 49 ) );
	body_3d.fields.push ( field_make ( "lock_rotation", field_kind::BOOLEAN, 50 ) );
	types_put_float ( body_3d.defaults, 4, 1.0f );
	types_put_float ( body_3d.defaults, 12, 0.05f );
	types_put_float ( body_3d.defaults, 16, 1.0f );
	body_3d.defaults [ 48 ] = 1;
	types_add ( registry, stock::move ( body_3d ), registry.rigid_body_3d, why );

	type_record collider_3d = make ( "collider_3d", type_role::COMPONENT, TYPES_COLLIDER_3D_SIZE, 4 );

	collider_3d.fields.push ( named ( field_make ( "shape", field_kind::UINT32, 0 ), solids, 5 ) );
	collider_3d.fields.push ( field_make ( "size", field_kind::RECORD, 4, 1, registry.vector3 ) );
	collider_3d.fields.push ( field_make ( "radius", field_kind::FLOAT32, 16 ) );
	collider_3d.fields.push ( field_make ( "height", field_kind::FLOAT32, 20 ) );
	collider_3d.fields.push ( field_make ( "center", field_kind::RECORD, 24, 1, registry.vector3 ) );
	collider_3d.fields.push ( field_make ( "friction", field_kind::FLOAT32, 36 ) );
	collider_3d.fields.push ( field_make ( "bounce", field_kind::FLOAT32, 40 ) );
	collider_3d.fields.push ( field_make ( "layer", field_kind::UINT32, 44 ) );
	collider_3d.fields.push ( field_make ( "sensor", field_kind::BOOLEAN, 48 ) );

	for ( int32_t i = 0; i < 3; i++ )
		types_put_float ( collider_3d.defaults, 4 + i * 4, 1.0f );

	types_put_float ( collider_3d.defaults, 16, 0.5f );
	types_put_float ( collider_3d.defaults, 20, 1.0f );
	types_put_float ( collider_3d.defaults, 36, 0.6f );
	types_add ( registry, stock::move ( collider_3d ), registry.collider_3d, why );

	type_record body_2d = make ( "rigid_body_2d", type_role::COMPONENT, TYPES_RIGID_BODY_2D_SIZE, 4 );

	body_2d.fields.push ( named ( field_make ( "kind", field_kind::UINT32, 0 ), kinds, 3 ) );
	body_2d.fields.push ( field_make ( "mass", field_kind::FLOAT32, 4 ) );
	body_2d.fields.push ( field_make ( "linear_damping", field_kind::FLOAT32, 8 ) );
	body_2d.fields.push ( field_make ( "angular_damping", field_kind::FLOAT32, 12 ) );
	body_2d.fields.push ( field_make ( "gravity_scale", field_kind::FLOAT32, 16 ) );
	body_2d.fields.push ( field_make ( "velocity", field_kind::RECORD, 20, 1, registry.vector2 ) );
	body_2d.fields.push ( field_make ( "angular_velocity", field_kind::FLOAT32, 28 ) );
	body_2d.fields.push ( field_make ( "sleep_time", field_kind::FLOAT32, 32 ) );
	body_2d.fields.push ( field_make ( "can_sleep", field_kind::BOOLEAN, 36 ) );
	body_2d.fields.push ( field_make ( "asleep", field_kind::BOOLEAN, 37 ) );
	body_2d.fields.push ( field_make ( "lock_rotation", field_kind::BOOLEAN, 38 ) );
	types_put_float ( body_2d.defaults, 4, 1.0f );
	types_put_float ( body_2d.defaults, 12, 0.05f );
	types_put_float ( body_2d.defaults, 16, 1.0f );
	body_2d.defaults [ 36 ] = 1;
	types_add ( registry, stock::move ( body_2d ), registry.rigid_body_2d, why );

	type_record collider_2d = make ( "collider_2d", type_role::COMPONENT, TYPES_COLLIDER_2D_SIZE, 4 );

	collider_2d.fields.push ( named ( field_make ( "shape", field_kind::UINT32, 0 ), flats, 3 ) );
	collider_2d.fields.push ( field_make ( "size", field_kind::RECORD, 4, 1, registry.vector2 ) );
	collider_2d.fields.push ( field_make ( "radius", field_kind::FLOAT32, 12 ) );
	collider_2d.fields.push ( field_make ( "height", field_kind::FLOAT32, 16 ) );
	collider_2d.fields.push ( field_make ( "center", field_kind::RECORD, 20, 1, registry.vector2 ) );
	collider_2d.fields.push ( field_make ( "friction", field_kind::FLOAT32, 28 ) );
	collider_2d.fields.push ( field_make ( "bounce", field_kind::FLOAT32, 32 ) );
	collider_2d.fields.push ( field_make ( "layer", field_kind::UINT32, 36 ) );
	collider_2d.fields.push ( field_make ( "sensor", field_kind::BOOLEAN, 40 ) );
	types_put_float ( collider_2d.defaults, 4, 1.0f );
	types_put_float ( collider_2d.defaults, 8, 1.0f );
	types_put_float ( collider_2d.defaults, 12, 0.5f );
	types_put_float ( collider_2d.defaults, 16, 1.0f );
	types_put_float ( collider_2d.defaults, 28, 0.6f );
	types_add ( registry, stock::move ( collider_2d ), registry.collider_2d, why );

	type_record hit_3d = make ( "collision_3d", type_role::EVENT, TYPES_COLLISION_3D_SIZE, 8 );

	hit_3d.fields.push ( field_make ( "a", field_kind::ENTITY, 0 ) );
	hit_3d.fields.push ( field_make ( "b", field_kind::ENTITY, 8 ) );
	hit_3d.fields.push ( field_make ( "point", field_kind::RECORD, 16, 1, registry.vector3 ) );
	hit_3d.fields.push ( field_make ( "normal", field_kind::RECORD, 28, 1, registry.vector3 ) );
	hit_3d.fields.push ( field_make ( "speed", field_kind::FLOAT32, 40 ) );
	hit_3d.fields.push ( field_make ( "sliding", field_kind::FLOAT32, 44 ) );
	hit_3d.fields.push ( named ( field_make ( "kind", field_kind::UINT32, 48 ), changes, 2 ) );
	hit_3d.fields.push ( field_make ( "sensor", field_kind::BOOLEAN, 52 ) );
	types_add ( registry, stock::move ( hit_3d ), registry.collision_3d, why );

	type_record hit_2d = make ( "collision_2d", type_role::EVENT, TYPES_COLLISION_2D_SIZE, 8 );

	hit_2d.fields.push ( field_make ( "a", field_kind::ENTITY, 0 ) );
	hit_2d.fields.push ( field_make ( "b", field_kind::ENTITY, 8 ) );
	hit_2d.fields.push ( field_make ( "point", field_kind::RECORD, 16, 1, registry.vector2 ) );
	hit_2d.fields.push ( field_make ( "normal", field_kind::RECORD, 24, 1, registry.vector2 ) );
	hit_2d.fields.push ( field_make ( "speed", field_kind::FLOAT32, 32 ) );
	hit_2d.fields.push ( field_make ( "sliding", field_kind::FLOAT32, 36 ) );
	hit_2d.fields.push ( named ( field_make ( "kind", field_kind::UINT32, 40 ), changes, 2 ) );
	hit_2d.fields.push ( field_make ( "sensor", field_kind::BOOLEAN, 44 ) );
	types_add ( registry, stock::move ( hit_2d ), registry.collision_2d, why );

	type_record settings = make ( "physics_settings", type_role::RESOURCE, TYPES_PHYSICS_SETTINGS_SIZE, 4 );

	settings.fields.push ( field_make ( "gravity", field_kind::RECORD, 0, 1, registry.vector3 ) );
	settings.fields.push ( field_make ( "gravity_2d", field_kind::RECORD, 12, 1, registry.vector2 ) );
	settings.fields.push ( field_make ( "substeps", field_kind::INT32, 20 ) );
	settings.fields.push ( field_make ( "layers", field_kind::UINT32, 24, TYPES_PHYSICS_LAYERS ) );
	types_put_float ( settings.defaults, 4, -9.81f );
	types_put_float ( settings.defaults, 16, -9.81f );
	settings.defaults [ 20 ] = 4;

	for ( int32_t i = 24; i < TYPES_PHYSICS_SETTINGS_SIZE; i++ )
		settings.defaults [ i ] = 0xFF;

	types_add ( registry, stock::move ( settings ), registry.physics_settings, why );

	type_record state = make ( "physics_state", type_role::RESOURCE, 16, 8 );

	state.fields.push ( field_make ( "contacts_3d", field_kind::BUFFER, 0 ) );
	state.fields.push ( field_make ( "contacts_2d", field_kind::BUFFER, 8 ) );
	types_add ( registry, stock::move ( state ), registry.physics_state, why );

}

void world::types_put_float ( stock::list < uint8_t >& bytes, int32_t offset, float value ) {

	const uint8_t* from = reinterpret_cast < const uint8_t* > ( &value );

	for ( int32_t i = 0; i < 4; i++ )
		bytes [ offset + i ] = from [ i ];

}

world::field_record world::field_make ( const char* name, field_kind kind, int32_t offset, int32_t count, int32_t record ) {

	field_record made;

	made.name = stock::text ( name );
	made.kind = kind;
	made.offset = offset;
	made.count = count;
	made.record = record;

	return made;

}

world::field_record world::field_color ( const char* name, int32_t offset, int32_t record ) {

	field_record made = field_make ( name, field_kind::RECORD, offset, 1, record );

	made.color = true;

	return made;

}

world::field_record world::field_asset ( const char* name, int32_t offset, int32_t asset ) {

	field_record made = field_make ( name, field_kind::TEXT, offset );

	made.asset = asset;

	return made;

}

int32_t world::field_names_asset ( const char* name ) {

	stock::text named ( name ? name : "" );
	const char* words [ 5 ] = { "picture", "model", "sound", "font", "map" };
	const int32_t kinds [ 5 ] = { TYPES_ASSET_PICTURE, TYPES_ASSET_MODEL, TYPES_ASSET_SOUND, TYPES_ASSET_FONT, TYPES_ASSET_MAP };

	for ( int32_t i = 0; i < 5; i++ ) {

		stock::text tail ( stock::writer ( ).letter ( '_' ).add ( words [ i ] ).get ( ) );

		if ( named == words [ i ] || named.ends ( tail.get ( ) ) )
			return kinds [ i ];

	}

	return TYPES_ASSET_NONE;

}

bool world::field_names_color ( const char* name ) {

	stock::text named ( name ? name : "" );

	return named == "color" || named.ends ( "_color" );

}