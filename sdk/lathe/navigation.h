#pragma once

#include "basics.h"
#include "assets.h"

namespace lathe {

	enum nav_mesh_3d_from : uint32_t {

		NAV_MESH_3D_SCENE = 0,
		NAV_MESH_3D_CHILDREN = 1,
		NAV_MESH_3D_STILL = 2

	};

	struct nav_mesh_3d {

		float agent_radius = 0.4f;
		float agent_height = 2.0f;
		float climb = 0.4f;
		float slope = 45.0f;
		float cell_size = 0.2f;
		int32_t tile_cells = 64;
		uint32_t from = NAV_MESH_3D_SCENE;
		uint32_t layers = 0xFFFFFFFFu;
		uint64_t built = 0;
		buffer < uint8_t > baked;

	};

	enum nav_agent_3d_state : uint32_t {

		NAV_AGENT_IDLE = 0,
		NAV_AGENT_MOVING = 1,
		NAV_AGENT_ARRIVED = 2,
		NAV_AGENT_BLOCKED = 3

	};

	struct nav_agent_3d {

		vector3 target;
		bool going = false;
		bool face = true;
		bool spare [ 2 ] = { };
		float speed = 3.5f;
		float acceleration = 8.0f;
		float radius = 0.4f;
		float height = 2.0f;
		float stopping = 0.1f;
		float lift = 0.0f;
		uint32_t state = NAV_AGENT_IDLE;
		int32_t corner = 0;
		vector3 velocity;
		vector3 planned;
		entity mesh;
		buffer < vector3 > path;

	};

	struct nav_agent_2d {

		vector2 target;
		bool going = false;
		bool face = false;
		bool diagonal = true;
		bool spare [ 1 ] = { };
		float speed = 4.0f;
		float acceleration = 0.0f;
		float stopping = 0.05f;
		uint32_t state = NAV_AGENT_IDLE;
		int32_t corner = 0;
		vector2 velocity;
		vector2 planned;
		entity map;
		uint64_t seen = 0;
		buffer < vector2 > path;

	};

	struct nav_area_3d {

		vector3 size = { 1.0f, 1.0f, 1.0f };
		float cost = 2.0f;
		bool blocked = false;
		bool spare [ 3 ] = { };

	};

	struct nav_link_3d {

		vector3 end = { 0.0f, 0.0f, 2.0f };
		float cost = 1.0f;
		bool both_ways = true;
		bool spare [ 3 ] = { };

	};

}