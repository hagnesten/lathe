#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/containers/shared/shared.h"
#include "stock/math/vectors/vectors.h"
#include "stock/math/quaternions/quaternions.h"
#include "physics/geometry/frames/frames.h"
#include "physics/geometry/shapes/shapes.h"
#include "physics/geometry/hulls/hulls.h"
#include "physics/geometry/meshes/meshes.h"

#define SOURCES_AREAS 64
#define SOURCES_AREA_NONE 0
#define SOURCES_AREA_WALK 1
#define SOURCES_LEAPS 4
#define SOURCES_WAY_WALK 0u
#define SOURCES_WAY_JUMP 1u
#define SOURCES_WAY_DROP 2u
#define SOURCES_WAY_CLIMB 3u
#define SOURCES_ROUND_SIDES 16
#define SOURCES_ROUND_RINGS 8

namespace navigation {

	struct source {

		physics::shape form;
		physics::pose at;
		bool flat = false;
		uint8_t area = SOURCES_AREA_WALK;
		uint64_t key = 0;
		physics::bounds box;
		uint64_t hash = 0;

	};

	struct volume {

		physics::pose at;
		stock::vector3 half = { 0.5f, 0.5f, 0.5f };
		uint8_t area = SOURCES_AREA_NONE;
		uint64_t key = 0;
		physics::bounds box;
		uint64_t hash = 0;

	};

	struct jump {

		stock::vector3 from;
		stock::vector3 to;
		bool both_ways = true;
		uint8_t area = SOURCES_AREA_WALK;
		uint64_t key = 0;
		uint8_t kind = 0;
		uint8_t way = 0;

	};

	struct leap_kind {

		uint32_t way = SOURCES_WAY_WALK;
		float across = 0.0f;
		float up = 0.0f;
		float down = 0.0f;
		float every = 1.0f;
		uint32_t area = SOURCES_AREA_WALK;

	};

	struct leap_set {

		leap_kind kinds [ SOURCES_LEAPS ];

	};

	struct source_set {

		stock::list < source > solids;
		stock::list < physics::hull > hulls;
		stock::list < stock::shared < physics::mesh > > meshes;
		stock::list < volume > volumes;
		stock::list < jump > jumps;

	};

	int32_t sources_add ( source_set& into, const physics::shape& form, const physics::hull* solid, const physics::pose& at, uint8_t area, uint64_t key );

	int32_t sources_add_mesh ( source_set& into, const physics::shape& form, const stock::shared < physics::mesh >& ground, const physics::pose& at, uint8_t area, uint64_t key );

	const physics::mesh* sources_mesh ( const source_set& in, const source& one );

	void sources_mesh_faces ( const physics::mesh& ground, const physics::pose& placed, stock::list < stock::vector3 >& out );

	int32_t sources_add_box ( source_set& into, stock::vector3 center, stock::vector3 size, stock::quaternion turn, uint8_t area, uint64_t key );

	int32_t sources_add_plane ( source_set& into, const physics::pose& at, float width, float depth, uint8_t area, uint64_t key );

	void sources_add_volume ( source_set& into, const physics::pose& at, stock::vector3 half, uint8_t area, uint64_t key );

	void sources_add_jump ( source_set& into, stock::vector3 from, stock::vector3 to, bool both_ways, uint8_t area, uint64_t key, uint8_t way = 0 );

	void sources_seal ( const source_set& in, source& one );

	void sources_seal_volume ( volume& one );

	const physics::hull* sources_hull ( const source_set& in, const source& one );

	void sources_triangles ( const source_set& in, const source& one, stock::list < stock::vector3 >& out );

	void sources_hull_faces ( const physics::hull_view& view, const physics::pose& placed, stock::list < stock::vector3 >& out );

	void sources_round ( float radius, float half_height, const physics::pose& placed, stock::list < stock::vector3 >& out );

	void sources_triangle ( stock::vector3 a, stock::vector3 b, stock::vector3 c, stock::vector3 outward, stock::list < stock::vector3 >& out );

	bool sources_inside ( const volume& one, stock::vector3 point );

	uint64_t sources_hash ( const source_set& in );

}