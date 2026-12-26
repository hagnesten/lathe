#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/math/vectors/vectors.h"
#include "navigation/building/sources/sources.h"
#include "navigation/building/polygons/polygons.h"

#define MESH_NONE -1
#define MESH_MAGIC 0x4D56414Eu
#define MESH_FORMAT 4u
#define MESH_POLYGON_GROUND 0
#define MESH_POLYGON_JUMP 1
#define MESH_LINK_EDGE 0
#define MESH_LINK_TILE 1
#define MESH_LINK_JUMP 2
#define MESH_BLOCKED -1.0f
#define MESH_TOUCH 0.001f

namespace navigation {

	struct mesh_settings {

		float cell_size = 0.2f;
		float cell_height = 0.1f;
		float agent_radius = 0.4f;
		float agent_height = 2.0f;
		float climb = 0.4f;
		float slope = 45.0f;
		int32_t tile_cells = 64;
		float edge_error = 1.3f;
		float edge_length = 12.0f;
		int32_t region_least = 8;
		int32_t sides_most = POLYGONS_SIDES;

	};

	struct mesh_tile {

		int32_t x = 0;
		int32_t z = 0;
		uint64_t hash = 0;
		stock::list < polygon_point > points;
		stock::list < tile_polygon > polygons;
		stock::list < polygon_sample > samples;

	};

	struct mesh_polygon {

		int32_t first = 0;
		int32_t count = 0;
		int32_t links_first = 0;
		int32_t links_count = 0;
		int32_t tile = MESH_NONE;
		float plane [ 3 ] = { 0.0f, 0.0f, 0.0f };
		int32_t detail_first = 0;
		int32_t detail_count = 0;
		int32_t room = MESH_NONE;
		uint8_t area = 0;
		uint8_t kind = MESH_POLYGON_GROUND;
		uint8_t leap = 0;
		uint8_t way = 0;
		stock::vector3 middle;

	};

	struct mesh_link {

		int32_t to = MESH_NONE;
		int32_t edge = MESH_NONE;
		stock::vector3 left;
		stock::vector3 right;
		uint8_t kind = MESH_LINK_EDGE;
		uint8_t spare [ 3 ] = { };

	};

	struct mesh_room {

		int32_t first = 0;
		int32_t count = 0;
		int32_t polygon = MESH_NONE;

	};

	struct mesh_door {

		int32_t to = MESH_NONE;
		int32_t polygon = MESH_NONE;
		stock::vector3 at;

	};

	struct mesh_range {

		int32_t x = 0;
		int32_t z = 0;
		int32_t first = 0;
		int32_t count = 0;

	};

	struct mesh_head {

		uint32_t magic = MESH_MAGIC;
		uint32_t format = MESH_FORMAT;
		mesh_settings settings;
		float costs [ SOURCES_AREAS ] = { };
		uint8_t kinds [ SOURCES_AREAS ] = { };
		leap_set leaps;
		int32_t tiles = 0;
		int32_t jumps = 0;
		int32_t points = 0;
		int32_t corners = 0;
		int32_t polygons = 0;
		int32_t links = 0;
		int32_t ranges = 0;
		int32_t details = 0;
		int32_t rooms = 0;
		int32_t doors = 0;
		int32_t tile_bytes = 0;

	};

	struct mesh_tile_head {

		int32_t x = 0;
		int32_t z = 0;
		uint64_t hash = 0;
		int32_t points = 0;
		int32_t polygons = 0;
		int32_t samples = 0;
		int32_t spare = 0;

	};

	struct mesh_jump_record {

		stock::vector3 from;
		stock::vector3 to;
		uint64_t key = 0;
		uint8_t both_ways = 1;
		uint8_t area = SOURCES_AREA_WALK;
		uint8_t kind = 0;
		uint8_t way = 0;
		uint8_t spare [ 4 ] = { };

	};

	struct mesh {

		mesh_settings settings;
		float costs [ SOURCES_AREAS ] = { };
		uint8_t kinds [ SOURCES_AREAS ] = { };
		leap_set leaps;
		stock::list < mesh_tile > tiles;
		stock::list < jump > jumps;
		stock::list < stock::vector3 > points;
		stock::list < int32_t > corners;
		stock::list < mesh_polygon > polygons;
		stock::list < mesh_link > links;
		stock::list < mesh_range > ranges;
		stock::list < polygon_sample > details;
		stock::list < mesh_room > rooms;
		stock::list < mesh_door > doors;

	};

	struct mesh_view {

		mesh_settings settings;
		const float* costs = nullptr;
		const uint8_t* kinds = nullptr;
		const stock::vector3* points = nullptr;
		const int32_t* corners = nullptr;
		const mesh_polygon* polygons = nullptr;
		const mesh_link* links = nullptr;
		const mesh_range* ranges = nullptr;
		const polygon_sample* details = nullptr;
		const mesh_room* rooms = nullptr;
		const mesh_door* doors = nullptr;
		int32_t point_count = 0;
		int32_t corner_count = 0;
		int32_t polygon_count = 0;
		int32_t link_count = 0;
		int32_t range_count = 0;
		int32_t detail_count = 0;
		int32_t room_count = 0;
		int32_t door_count = 0;

	};

	void mesh_costs_default ( float* costs );

	void mesh_clear ( mesh& of );

	float mesh_tile_width ( const mesh_settings& settings );

	stock::vector3 mesh_point ( const mesh_settings& settings, const polygon_point& point );

	int32_t mesh_find_tile ( const mesh& in, int32_t x, int32_t z );

	int32_t mesh_find_range ( const mesh_view& in, int32_t x, int32_t z );

	void mesh_assemble ( mesh& of );

	void mesh_tile_edges ( mesh& of, int32_t polygon, int32_t edge, int32_t side );

	void mesh_middle ( mesh& of, int32_t polygon );

	void mesh_connect_jumps ( mesh& of );

	mesh_view mesh_view_of ( const mesh& of );

	bool mesh_view_bytes ( const uint8_t* bytes, int32_t size, mesh_view& out );

	void mesh_pack ( const mesh& of, stock::list < uint8_t >& out );

	bool mesh_unpack ( const uint8_t* bytes, int32_t size, mesh& out );

	uint64_t mesh_hash ( const mesh& of );

	void mesh_put ( stock::list < uint8_t >& out, const void* bytes, int64_t size );

	int32_t mesh_align ( stock::list < uint8_t >& out );

}