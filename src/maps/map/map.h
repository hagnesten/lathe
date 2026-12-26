#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"

#define MAP_FLIP_X 0x80000000u
#define MAP_FLIP_Y 0x40000000u
#define MAP_FLIP_DIAGONAL 0x20000000u
#define MAP_FLIP_HEX 0x10000000u
#define MAP_GID_MASK 0x0FFFFFFFu
#define MAP_SIDE_MOST 4096
#define MAP_CELLS_MOST 16777216ll
#define MAP_LAYERS_MOST 4096
#define MAP_OBJECTS_MOST 262144
#define MAP_TILESETS_MOST 1024
#define MAP_PICTURES_MOST 65536
#define MAP_TILES_MOST 65536
#define MAP_SHAPES_MOST 256
#define MAP_STEPS_MOST 1024
#define MAP_POINTS_MOST 65536
#define MAP_DEPTH_MOST 64
#define MAP_FILE_MOST 268435456ll

namespace maps {

	enum class map_shape : uint8_t {

		RECTANGLE,
		ELLIPSE,
		POINT,
		POLYGON,
		POLYLINE,
		TILE,
		TEXT

	};

	enum map_given : uint32_t {

		MAP_GIVEN_NAME = 1,
		MAP_GIVEN_KIND = 2,
		MAP_GIVEN_WIDTH = 4,
		MAP_GIVEN_HEIGHT = 8,
		MAP_GIVEN_ROTATION = 16,
		MAP_GIVEN_GID = 32,
		MAP_GIVEN_VISIBLE = 64,
		MAP_GIVEN_SHAPE = 128

	};

	enum class map_layer_kind : uint8_t {

		TILES,
		OBJECTS,
		IMAGE,
		GROUP,
		INTS

	};

	struct map_property {

		stock::text name;
		stock::text kind;
		stock::text value;

	};

	struct map_tile_picture {

		int64_t id = 0;
		stock::text image;
		int32_t left = 0;
		int32_t top = 0;
		int32_t width = 0;
		int32_t height = 0;
		bool cut = false;

	};

	struct map_point {

		double x = 0.0;
		double y = 0.0;

	};

	struct map_object {

		int64_t id = 0;
		stock::text name;
		stock::text kind;
		stock::text model;
		uint32_t given = 0;
		double x = 0.0;
		double y = 0.0;
		double width = 0.0;
		double height = 0.0;
		double rotation = 0.0;
		map_shape shape = map_shape::RECTANGLE;
		uint32_t gid = 0;
		bool visible = true;
		stock::text words;
		stock::list < map_point > points;
		stock::list < map_property > properties;

	};

	struct map_step {

		int64_t tile = 0;
		int32_t time = 100;

	};

	struct map_tile {

		int64_t id = 0;
		stock::text kind;
		stock::list < map_property > properties;
		stock::list < map_object > shapes;
		stock::list < map_step > steps;

	};

	struct map_tileset {

		int64_t first = 1;
		int32_t uid = -1;
		stock::text name;
		stock::text source;
		stock::text image;
		int32_t image_width = 0;
		int32_t image_height = 0;
		int32_t tile_width = 0;
		int32_t tile_height = 0;
		int32_t columns = 0;
		int32_t count = 0;
		int32_t margin = 0;
		int32_t spacing = 0;
		bool collection = false;
		stock::text file;
		stock::list < map_tile_picture > pictures;
		stock::list < map_tile > tiles;
		stock::list < map_property > properties;

	};

	struct map_layer {

		map_layer_kind kind = map_layer_kind::TILES;
		stock::text name;
		int32_t parent = -1;
		int32_t level = 0;
		int32_t width = 0;
		int32_t height = 0;
		int32_t x = 0;
		int32_t y = 0;
		int32_t cell_width = 0;
		int32_t cell_height = 0;
		double offset_x = 0.0;
		double offset_y = 0.0;
		double opacity = 1.0;
		double parallax_x = 1.0;
		double parallax_y = 1.0;
		bool visible = true;
		float tint [ 4 ] = { 1.0f, 1.0f, 1.0f, 1.0f };
		stock::list < uint32_t > cells;
		stock::list < map_object > objects;
		stock::text image;
		map_tile_picture shown;
		double wide = 0.0;
		double high = 0.0;
		stock::list < map_property > properties;

	};

	struct map_depth {

		int64_t uid = 0;
		double parallax_x = 1.0;
		double parallax_y = 1.0;
		double pivot_x = 0.0;
		double pivot_y = 0.0;

	};

	struct map_level {

		stock::text name;
		double x = 0.0;
		double y = 0.0;
		int32_t width = 0;
		int32_t height = 0;
		stock::text source;
		stock::list < map_property > properties;

	};

	struct map_document {

		stock::text format;
		stock::text orientation;
		int32_t width = 0;
		int32_t height = 0;
		int32_t tile_width = 0;
		int32_t tile_height = 0;
		int32_t hex_side = 0;
		bool stagger_columns = false;
		bool stagger_even = false;
		bool infinite = false;
		double origin_x = 0.0;
		double origin_y = 0.0;
		int64_t left_out = 0;
		bool shrinks = false;
		stock::list < map_tileset > tilesets;
		stock::list < map_depth > depths;
		stock::list < map_layer > layers;
		stock::list < map_level > levels;
		stock::list < map_property > properties;

	};

	bool map_fail ( const char* what, stock::text& why );

	bool map_most ( const char* what, int64_t most, const char* things, stock::text& why );

	int32_t map_tileset_of ( const map_document& document, uint32_t gid );

	const map_tile_picture* map_tile_picture_of ( const map_document& document, int32_t set, uint32_t gid );

	const map_tile* map_tile_of ( const map_document& document, uint32_t gid );

	bool map_cells_fit ( int64_t width, int64_t height, stock::text& why );

	void map_tileset_grid ( map_tileset& set );

	const char* map_shape_name ( map_shape shape );

	void map_property_add ( stock::list < map_property >& into, const char* name, const char* kind, const char* value );

	const map_property* map_property_find ( const stock::list < map_property >& from, const char* name );

}