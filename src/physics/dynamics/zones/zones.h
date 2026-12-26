#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/math/vectors/vectors.h"
#include "physics/geometry/frames/frames.h"
#include "physics/geometry/sinking/sinking.h"
#include "physics/dynamics/space/space.h"

namespace physics {

	enum class zone_kind : uint8_t {

		PUSH,
		DRAW,
		WATER,
		CLIMB

	};

	struct zone_swell {

		const void* of = nullptr;
		bool ( *height ) ( const void* of, double x, double z, float ago, float& out ) = nullptr;

	};

	struct zone {

		zone_kind kind = zone_kind::PUSH;
		int32_t body = SPACE_NONE;
		int32_t frame = 0;
		stock::vector3 block;
		pose place;
		uint32_t layers = 0xFFFFFFFFu;
		stock::vector3 push;
		float pull = 0.0f;
		float near = 1.0f;
		int32_t fade = 0;
		bool by_mass = false;
		float density = 0.0f;
		stock::vector3 flow;
		float gust = 0.0f;
		float smash = 0.0f;
		float drag = 0.0f;
		float turn_drag = 0.0f;
		float reach = 0.0f;
		float outward = 0.0f;
		zone_swell swell;

	};

	bounds zones_box ( const space& in, const zone& of );

	water_line zones_surface ( const space& in, const zone& of );

	void zones_inside ( const space& in, const zone& of, stock::list < int32_t >& out );

	void zones_wake ( space& in, const zone& of );

	void zones_wake_box ( space& in, int32_t frame, const bounds& box );

	bool zones_swelled ( const body& one, const zone& of, float step, water_line& line, stock::vector3& flow );

	void zones_run ( space& in, const zone& of, float step );

	stock::vector3 zones_force ( const zone& of, stock::vector3 at, float mass );

	void zones_push ( const space& in, body& one, const zone& of, const water_line& line, float step );

	sunk zones_sunk ( const space& in, const body& one, stock::vector3 block, const water_line& line );

}