#include "navigation/building/sources/sources.h"
#include "stock/codecs/hashing/hashing.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/trigonometry/trigonometry.h"
#include "stock/memory/bytes/bytes.h"

int32_t navigation::sources_add ( source_set& into, const physics::shape& form, const physics::hull* solid, const physics::pose& at, uint8_t area, uint64_t key ) {

	source made;

	made.form = form;
	made.at = at;
	made.area = area;
	made.key = key;
	made.form.hull = SHAPES_NO_HULL;

	if ( form.kind == physics::shape_kind::HULL ) {

		if ( !solid )
			return -1;

		into.hulls.push ( *solid );
		made.form.hull = into.hulls.count ( ) - 1;

	}

	sources_seal ( into, made );
	into.solids.push ( made );

	return into.solids.count ( ) - 1;

}

int32_t navigation::sources_add_mesh ( source_set& into, const physics::shape& form, const stock::shared < physics::mesh >& ground, const physics::pose& at, uint8_t area, uint64_t key ) {

	source made;

	made.form = form;
	made.form.mesh = into.meshes.count ( );
	made.at = at;
	made.area = area;
	made.key = key;
	into.meshes.push ( ground );
	sources_seal ( into, made );
	into.solids.push ( made );

	return into.solids.count ( ) - 1;

}

int32_t navigation::sources_add_box ( source_set& into, stock::vector3 center, stock::vector3 size, stock::quaternion turn, uint8_t area, uint64_t key ) {

	physics::shape form;
	physics::pose at;

	form.kind = physics::shape_kind::BOX;
	form.half = size * 0.5f;
	at.position = center;
	at.rotation = stock::normalize ( turn );

	return sources_add ( into, form, nullptr, at, area, key );

}

int32_t navigation::sources_add_plane ( source_set& into, const physics::pose& at, float width, float depth, uint8_t area, uint64_t key ) {

	source made;

	made.form.kind = physics::shape_kind::BOX;
	made.form.half = { stock::abs ( width ) * 0.5f, 0.0f, stock::abs ( depth ) * 0.5f };
	made.at = at;
	made.flat = true;
	made.area = area;
	made.key = key;
	sources_seal ( into, made );
	into.solids.push ( made );

	return into.solids.count ( ) - 1;

}

void navigation::sources_add_volume ( source_set& into, const physics::pose& at, stock::vector3 half, uint8_t area, uint64_t key ) {

	volume made;

	made.at = at;
	made.half = stock::abs ( half );
	made.area = area;
	made.key = key;
	sources_seal_volume ( made );
	into.volumes.push ( made );

}

void navigation::sources_add_jump ( source_set& into, stock::vector3 from, stock::vector3 to, bool both_ways, uint8_t area, uint64_t key, uint8_t way ) {

	jump made;

	made.from = from;
	made.to = to;
	made.both_ways = both_ways;
	made.area = area;
	made.key = key;
	made.way = way;
	into.jumps.push ( made );

}

const physics::hull* navigation::sources_hull ( const source_set& in, const source& one ) {

	if ( one.form.kind != physics::shape_kind::HULL || one.form.hull < 0 || one.form.hull >= in.hulls.count ( ) )
		return nullptr;

	return &in.hulls [ one.form.hull ];

}

const physics::mesh* navigation::sources_mesh ( const source_set& in, const source& one ) {

	return one.form.kind == physics::shape_kind::MESH ? in.meshes [ one.form.mesh ].get ( ) : nullptr;

}

void navigation::sources_seal ( const source_set& in, source& one ) {

	const physics::hull* solid = sources_hull ( in, one );
	const physics::mesh* ground = sources_mesh ( in, one );
	physics::pose placed = physics::pose_multiply ( one.at, one.form.offset );
	uint64_t hash = stock::hash_bytes ( &placed, sizeof ( placed ) );
	const float facts [ 6 ] = { one.form.radius, one.form.half_height, one.form.half.x, one.form.half.y, one.form.half.z, one.flat ? 1.0f : 0.0f };
	const uint32_t marks [ 2 ] = { static_cast < uint32_t > ( one.form.kind ), one.area };

	hash = stock::hash_bytes ( facts, sizeof ( facts ), hash );
	hash = stock::hash_bytes ( marks, sizeof ( marks ), hash );

	if ( solid )
		hash = stock::hash_bytes ( solid->points.data ( ), static_cast < int64_t > ( solid->points.count ( ) ) * sizeof ( stock::vector3 ), hash );

	if ( ground ) {

		hash = stock::hash_bytes ( ground->points.data ( ), static_cast < int64_t > ( ground->points.count ( ) ) * sizeof ( stock::vector3 ), hash );

		for ( const physics::mesh_face& face : ground->faces )
			hash = stock::hash_bytes ( face.corners, sizeof ( face.corners ), hash );

	}

	one.hash = hash;

	if ( one.flat ) {

		one.box = physics::bounds ( );

		for ( int32_t c = 0; c < 4; c++ ) {

			stock::vector3 corner = { ( c & 1 ) ? one.form.half.x : -one.form.half.x, 0.0f, ( c & 2 ) ? one.form.half.z : -one.form.half.z };

			one.box = physics::bounds_add ( one.box, physics::pose_point ( placed, corner ) );

		}

		return;

	}

	one.box = physics::shapes_bounds ( one.form, solid, one.at );

}

void navigation::sources_seal_volume ( volume& one ) {

	one.box = physics::bounds ( );

	for ( int32_t c = 0; c < 8; c++ ) {

		stock::vector3 corner = { ( c & 1 ) ? one.half.x : -one.half.x, ( c & 2 ) ? one.half.y : -one.half.y, ( c & 4 ) ? one.half.z : -one.half.z };

		one.box = physics::bounds_add ( one.box, physics::pose_point ( one.at, corner ) );

	}

	uint64_t hash = stock::hash_bytes ( &one.at, sizeof ( one.at ) );

	hash = stock::hash_bytes ( &one.half, sizeof ( one.half ), hash );
	one.hash = stock::hash_bytes ( &one.area, 1, hash );

}

void navigation::sources_triangle ( stock::vector3 a, stock::vector3 b, stock::vector3 c, stock::vector3 outward, stock::list < stock::vector3 >& out ) {

	stock::vector3 normal = stock::cross ( b - a, c - a );

	if ( stock::length_squared ( normal ) == 0.0f )
		return;

	out.push ( a );

	if ( stock::dot ( normal, outward ) < 0.0f ) {

		out.push ( c );
		out.push ( b );

	} else {

		out.push ( b );
		out.push ( c );

	}

}

void navigation::sources_hull_faces ( const physics::hull_view& view, const physics::pose& placed, stock::list < stock::vector3 >& out ) {

	for ( int32_t f = 0; f < view.face_count; f++ ) {

		const physics::hull_face& face = view.faces [ f ];
		stock::vector3 outward = stock::rotate ( placed.rotation, face.normal );
		int32_t first = face.edge;
		int32_t at = view.edges [ first ].next;
		stock::vector3 pivot = physics::pose_point ( placed, view.points [ view.edges [ first ].origin ] );

		for ( int32_t guard = 0; guard < view.edge_count && view.edges [ at ].next != first; guard++ ) {

			stock::vector3 b = physics::pose_point ( placed, view.points [ view.edges [ at ].origin ] );
			stock::vector3 c = physics::pose_point ( placed, view.points [ view.edges [ view.edges [ at ].next ].origin ] );

			sources_triangle ( pivot, b, c, outward, out );
			at = view.edges [ at ].next;

		}

	}

}

void navigation::sources_mesh_faces ( const physics::mesh& ground, const physics::pose& placed, stock::list < stock::vector3 >& out ) {

	for ( int32_t f = 0; f < physics::meshes_count ( ground ); f++ ) {

		stock::vector3 corners [ 3 ];

		if ( physics::meshes_hole ( ground, f ) )
			continue;

		physics::meshes_corners ( ground, f, corners );

		for ( stock::vector3 corner : corners )
			out.push ( physics::pose_point ( placed, corner ) );

	}

}

void navigation::sources_round ( float radius, float half_height, const physics::pose& placed, stock::list < stock::vector3 >& out ) {

	stock::vector3 ring [ ( SOURCES_ROUND_RINGS + 2 ) * ( SOURCES_ROUND_SIDES + 1 ) ];
	int32_t rows = SOURCES_ROUND_RINGS + 2;

	for ( int32_t r = 0; r < rows; r++ ) {

		int32_t bend = r <= SOURCES_ROUND_RINGS / 2 ? r : r - 1;
		float theta = stock::pi_float * static_cast < float > ( bend ) / static_cast < float > ( SOURCES_ROUND_RINGS );
		float lift = r <= SOURCES_ROUND_RINGS / 2 ? -half_height : half_height;
		float across = stock::sin ( theta ) * radius;
		float up = -stock::cos ( theta ) * radius + lift;

		for ( int32_t s = 0; s <= SOURCES_ROUND_SIDES; s++ ) {

			float phi = stock::tau_float * static_cast < float > ( s % SOURCES_ROUND_SIDES ) / static_cast < float > ( SOURCES_ROUND_SIDES );

			ring [ r * ( SOURCES_ROUND_SIDES + 1 ) + s ] = physics::pose_point ( placed, { stock::cos ( phi ) * across, up, stock::sin ( phi ) * across } );

		}

	}

	for ( int32_t r = 0; r + 1 < rows; r++ ) {

		for ( int32_t s = 0; s < SOURCES_ROUND_SIDES; s++ ) {

			stock::vector3 a = ring [ r * ( SOURCES_ROUND_SIDES + 1 ) + s ];
			stock::vector3 b = ring [ ( r + 1 ) * ( SOURCES_ROUND_SIDES + 1 ) + s ];
			stock::vector3 c = ring [ ( r + 1 ) * ( SOURCES_ROUND_SIDES + 1 ) + s + 1 ];
			stock::vector3 d = ring [ r * ( SOURCES_ROUND_SIDES + 1 ) + s + 1 ];

			sources_triangle ( a, b, c, ( a + b + c ) / 3.0f - placed.position, out );
			sources_triangle ( a, c, d, ( a + c + d ) / 3.0f - placed.position, out );

		}

	}

}

void navigation::sources_triangles ( const source_set& in, const source& one, stock::list < stock::vector3 >& out ) {

	physics::pose placed = physics::pose_multiply ( one.at, one.form.offset );

	if ( one.flat ) {

		stock::vector3 corners [ 4 ];
		stock::vector3 up = stock::rotate ( placed.rotation, { 0.0f, 1.0f, 0.0f } );

		for ( int32_t c = 0; c < 4; c++ )
			corners [ c ] = physics::pose_point ( placed, { ( c & 1 ) ? one.form.half.x : -one.form.half.x, 0.0f, ( c & 2 ) ? one.form.half.z : -one.form.half.z } );

		sources_triangle ( corners [ 0 ], corners [ 1 ], corners [ 3 ], up, out );
		sources_triangle ( corners [ 0 ], corners [ 3 ], corners [ 2 ], up, out );

		return;

	}

	if ( one.form.kind == physics::shape_kind::SPHERE ) {

		sources_round ( one.form.radius, 0.0f, placed, out );

	} else if ( one.form.kind == physics::shape_kind::CAPSULE ) {

		sources_round ( one.form.radius, one.form.half_height, placed, out );

	} else if ( one.form.kind == physics::shape_kind::BOX ) {

		physics::box_hull room;

		physics::hulls_box ( one.form.half, room );
		sources_hull_faces ( physics::hulls_box_view ( room ), placed, out );

	} else if ( const physics::mesh* ground = sources_mesh ( in, one ) ) {

		sources_mesh_faces ( *ground, placed, out );

	} else {

		const physics::hull* solid = sources_hull ( in, one );

		if ( solid )
			sources_hull_faces ( physics::hulls_view ( *solid ), placed, out );

	}

}

bool navigation::sources_inside ( const volume& one, stock::vector3 point ) {

	stock::vector3 local = stock::rotate ( stock::conjugate ( one.at.rotation ), point - one.at.position );

	return stock::abs ( local.x ) <= one.half.x && stock::abs ( local.y ) <= one.half.y && stock::abs ( local.z ) <= one.half.z;

}

uint64_t navigation::sources_hash ( const source_set& in ) {

	uint64_t hash = 0;

	for ( const source& one : in.solids )
		hash = stock::hash_bytes ( &one.hash, 8, hash );

	for ( const volume& one : in.volumes )
		hash = stock::hash_bytes ( &one.hash, 8, hash );

	for ( const jump& one : in.jumps ) {

		const float ends [ 6 ] = { one.from.x, one.from.y, one.from.z, one.to.x, one.to.y, one.to.z };
		const uint8_t marks [ 2 ] = { static_cast < uint8_t > ( one.both_ways ? 1 : 0 ), one.area };

		hash = stock::hash_bytes ( ends, sizeof ( ends ), hash );
		hash = stock::hash_bytes ( marks, sizeof ( marks ), hash );

	}

	return hash;

}