#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/math/vectors/vectors.h"
#include "stock/math/matrices/matrices.h"
#include "physics/geometry/frames/frames.h"
#include "physics/geometry/hulls/hulls.h"
#include "physics/geometry/distance/distance.h"

#define SHAPES_NO_HULL -1
#define SHAPES_NO_MESH -1
#define SHAPES_LAYERS 32

namespace physics {

	enum class shape_kind : uint8_t {

		SPHERE,
		CAPSULE,
		BOX,
		HULL,
		MESH

	};

	struct surface {

		stock::vector3 run;
		stock::vector3 turn;
		stock::vector3 open;
		float lean = 0.0f;

	};

	struct shape {

		shape_kind kind = shape_kind::BOX;
		pose offset;
		float radius = 0.5f;
		float half_height = 0.5f;
		stock::vector3 half = { 0.5f, 0.5f, 0.5f };
		int32_t hull = SHAPES_NO_HULL;
		int32_t mesh = SHAPES_NO_MESH;
		float density = 1000.0f;
		float friction = 0.6f;
		float restitution = 0.0f;
		uint32_t layer = 0;
		bool sensor = false;
		bool flat = false;
		uint64_t source = 0;
		surface skin;

	};

	struct mass_facts {

		float mass = 0.0f;
		stock::vector3 center;
		stock::matrix3 inertia;

	};

	struct shape_points {

		stock::vector3 points [ 8 ];

	};

	mass_facts shapes_mass ( const shape& one, const hull* solid );

	stock::vector3 shapes_middle ( const shape& one, const hull* solid );

	mass_facts shapes_mass_join ( const mass_facts& a, const mass_facts& b );

	bounds shapes_bounds ( const shape& one, const hull* solid, const pose& body );

	float shapes_reach ( const shape& one, const hull* solid, stock::vector3 center );

	proxy shapes_proxy ( const shape& one, const hull* solid, shape_points& room );

	bool shapes_is_hull ( const shape& one );

	bool shapes_is_boxed ( const shape& one );

	hull_view shapes_hull_view ( const shape& one, const hull* solid, box_hull& room );

}