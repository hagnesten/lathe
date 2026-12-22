#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/math/vectors/vectors.h"
#include "stock/math/positions/positions.h"
#include "stock/math/polygons/polygons.h"
#include "world/world/world.h"
#include "world/links/transforms/transforms.h"
#include "physics/dynamics/space/space.h"

#define SILHOUETTES_WELD 0.0005f
#define SILHOUETTES_SHAPE_KEY 0x4000000000000000ull
#define SILHOUETTES_RING_STEPS 32
#define SILHOUETTES_COLLIDER_BYTES 52

namespace play {

	enum class flat_form : uint8_t {

		POLYGON,
		CIRCLE,
		CAPSULE

	};

	struct flat_view {

		float turn = 0.0f;
		stock::vector3 right = { 1.0f, 0.0f, 0.0f };
		stock::vector3 up = { 0.0f, 1.0f, 0.0f };
		stock::vector3 toward = { 0.0f, 0.0f, 1.0f };

	};

	struct flat_outline {

		flat_form form = flat_form::POLYGON;
		int32_t first = 0;
		int32_t count = 0;
		float radius = 0.0f;
		stock::polygon_box bounds;
		double depth = 0.0;
		world::entity owner;
		uint64_t key = 0;
		bool moving = false;
		stock::vector2 velocity;
		float friction = 0.6f;
		float bounce = 0.0f;
		uint32_t layer = 0;
		bool sensor = false;
		bool box = false;

	};

	struct flat_shapes {

		stock::list < flat_outline > outlines;
		stock::list < stock::vector2 > points;

	};

	float silhouettes_wrap ( float degrees );

	flat_view silhouettes_view ( float turn );

	stock::vector2 silhouettes_place ( const flat_view& view, const stock::vector3d& point );

	double silhouettes_depth ( const flat_view& view, const stock::vector3d& point );

	stock::vector3d silhouettes_point ( const flat_view& view, double x, double y, double depth );

	stock::quaternion silhouettes_yaw ( float degrees );

	void silhouettes_project ( const world::world& in, const flat_view& view, uint32_t layers, bool meshes, flat_shapes& out, const stock::list < world::moved_transform >* moved = nullptr );

	bool silhouettes_counts ( const world::world& in, world::entity one, uint32_t layers, bool meshes, uint8_t* collider );

	void silhouettes_solid ( const world::world& in, world::entity one, const uint8_t* collider, const flat_view& view, physics::space& scratch, flat_shapes& out, const stock::list < world::moved_transform >* moved );

	void silhouettes_form ( const world::world& in, world::entity one, const world::placed_transform& placed, const physics::shape& form, const flat_view& view, const physics::space& scratch, flat_shapes& out );

	void silhouettes_polygon ( const stock::list < stock::vector2 >& projected, flat_outline made, flat_shapes& out );

	void silhouettes_finish ( flat_shapes& out, flat_outline& made );

	void silhouettes_merge ( const flat_shapes& from, flat_shapes& out );

	bool silhouettes_mergeable ( const flat_outline& one );

	void silhouettes_copy ( const flat_shapes& from, int32_t index, flat_shapes& out );

	bool silhouettes_top ( const flat_shapes& shapes, const flat_outline& one, float x, float& top );

	int32_t silhouettes_ground ( const flat_shapes& shapes, float x, float bottom, float reach, bool touching );

	void silhouettes_add ( const flat_shapes& shapes, physics::space& space, stock::list < world::entity >& owners );

	void silhouettes_lines ( const flat_shapes& shapes, const flat_view& view, double depth, stock::list < stock::vector3d >& out );

}