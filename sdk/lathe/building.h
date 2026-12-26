#pragma once

#include "basics.h"
#include "vectors.h"
#include "graphics.h"
#include "placement.h"

#define LATHE_PATH_POINTS 64
#define LATHE_SCATTER_FILES 4

namespace lathe {

	struct built_gone {

		text keys;

	};

	struct built {

		entity by;
		text touched;
		uint32_t key = 0;
		bool spare [ 4 ] = { };

	};

	enum path_kind : uint32_t {

		PATH_LINE,
		PATH_ROAD,
		PATH_RIVER,
		PATH_PIECES,
		PATH_BENT

	};

	struct path_3d {

		vector3 points [ LATHE_PATH_POINTS ] = { { -5.0f, 0.0f, 0.0f }, { 5.0f, 0.0f, 0.0f } };
		uint32_t count = 2;
		uint32_t kind = PATH_ROAD;
		float width = 4.0f;
		float thick = 0.2f;
		float spacing = 2.0f;
		float lift = 0.05f;
		text file;
		text post;
		text material;
		bool closed = false;
		bool smooth = true;
		bool ground = true;
		bool solid = true;
		bool upright = true;
		bool spare [ 3 ] = { };

	};

	struct snap_3d {

		text kind;
		text fits;
		float reach = 1.0f;
		bool turn = true;
		bool spare [ 3 ] = { };

	};

	enum scatter_layer : uint32_t {

		SCATTER_ANYWHERE,
		SCATTER_LOWEST,
		SCATTER_LAYER_1,
		SCATTER_LAYER_2,
		SCATTER_LAYER_3

	};

	struct scatter_3d {

		text files [ LATHE_SCATTER_FILES ];
		float shares [ LATHE_SCATTER_FILES ] = { 1.0f, 1.0f, 1.0f, 1.0f };
		vector2 area = { 40.0f, 40.0f };
		float apart = 3.0f;
		uint32_t most = 200;
		uint32_t seed = 1;
		uint32_t layer = SCATTER_ANYWHERE;
		vector2 slope = { 0.0f, 35.0f };
		vector2 heights = { -10000.0f, 10000.0f };
		vector2 size = { 0.8f, 1.2f };
		float turn = 360.0f;
		float lean = 0.0f;
		float sink = 0.0f;
		float clear = 1.0f;
		bool round = false;
		bool ground = true;
		bool solid = true;
		bool spare [ 5 ] = { };

	};

	enum block_shape : uint32_t {

		BLOCK_BOX,
		BLOCK_RAMP,
		BLOCK_CYLINDER,
		BLOCK_CONE,
		BLOCK_STAIRS

	};

	enum letters_side : uint32_t {

		LETTERS_LEFT,
		LETTERS_CENTER,
		LETTERS_RIGHT

	};

	struct text_3d {

		text words;
		text font;
		text material;
		text edge_material;
		float size = 1.0f;
		float depth = 0.2f;
		float edge = 0.0f;
		float spacing = 1.0f;
		float gap = 0.0f;
		float wrap = 0.0f;
		uint32_t align = LETTERS_CENTER;
		bool solid = false;
		bool spare [ 3 ] = { };

	};

	struct overhead_3d {

		text file;
		vector2 size = { 50.0f, 50.0f };
		float height = 100.0f;
		uint32_t pixels = 1024;

	};

	inline vector2 overhead_spot ( const overhead_3d& map, const position& place, const rotation& turn, const position& of ) {

		vector3 beside = { static_cast < float > ( of.value.x - place.value.x ), static_cast < float > ( of.value.y - place.value.y ), static_cast < float > ( of.value.z - place.value.z ) };
		vector3 local = turn.value.inverse ( ) * beside;

		return { map.size.x > 0.0f ? local.x / map.size.x + 0.5f : 0.5f, map.size.y > 0.0f ? local.z / map.size.y + 0.5f : 0.5f };

	}

	inline bool overhead_holds ( const overhead_3d& map, const position& place, const rotation& turn, const position& of ) {

		vector2 spot = overhead_spot ( map, place, turn, of );
		double below = place.value.y - of.value.y;

		return spot.x >= 0.0f && spot.x <= 1.0f && spot.y >= 0.0f && spot.y <= 1.0f && below >= 0.0 && below <= static_cast < double > ( map.height );

	}

	enum rows_kind : uint32_t {

		ROWS_LINE,
		ROWS_GRID,
		ROWS_RING,
		ROWS_PATH

	};

	struct rows_3d {

		text file;
		entity along;
		uint32_t kind = ROWS_LINE;
		uint32_t count = 10;
		uint32_t across [ 3 ] = { 5, 1, 5 };
		uint32_t shape = MESH_3D_CUBE;
		vector3 step = { 1.5f, 1.5f, 1.5f };
		vector3 turn_step;
		float grow = 1.0f;
		float radius = 5.0f;
		float arc = 360.0f;
		vector3 mess;
		vector3 mess_turn;
		float mess_size = 0.0f;
		uint32_t seed = 1;
		vector4 color = { 1.0f, 1.0f, 1.0f, 1.0f };
		vector4 color_end = { 1.0f, 1.0f, 1.0f, 1.0f };
		bool middle = true;
		bool face = true;
		bool spare [ 2 ] = { };

	};

	enum push_shape : uint32_t {

		PUSH_BALL,
		PUSH_BOX,
		PUSH_ALL

	};

	struct push_3d {

		entity only;
		uint32_t shape = PUSH_BALL;
		vector3 size = { 6.0f, 6.0f, 6.0f };
		float soft = 1.0f;
		float wave = 0.0f;
		float speed = 1.0f;
		float mess = 0.0f;
		vector3 move = { 0.0f, 1.0f, 0.0f };
		float away = 0.0f;
		vector3 turn;
		float grow = 1.0f;
		vector4 tint = { 1.0f, 1.0f, 1.0f, 0.0f };

	};

	struct blockout_3d {

		text material;
		uint32_t stamp = 0;
		bool solid = true;
		bool spare [ 3 ] = { };

	};

	struct block_3d {

		uint32_t shape = BLOCK_BOX;
		uint32_t sides = 16;
		text material;
		bool cut = false;
		bool spare [ 7 ] = { };

	};

	inline int32_t path_parts ( const path_3d& path ) {

		int32_t count = static_cast < int32_t > ( path.count < LATHE_PATH_POINTS ? path.count : LATHE_PATH_POINTS );

		return count < 2 ? 0 : path.closed && count > 2 ? count : count - 1;

	}

	inline vector3 path_point ( const path_3d& path, int32_t index ) {

		int32_t count = static_cast < int32_t > ( path.count < LATHE_PATH_POINTS ? path.count : LATHE_PATH_POINTS );

		if ( count < 1 )
			return { };

		if ( path.closed && count > 2 )
			index = ( index % count + count ) % count;

		return path.points [ index < 0 ? 0 : index >= count ? count - 1 : index ];

	}

	inline vector3 path_spot ( const path_3d& path, int32_t part, float share ) {

		bool round = path.closed && path.count > 2;
		vector3 b = path_point ( path, part );
		vector3 c = path_point ( path, part + 1 );

		if ( !path.smooth )
			return b + ( c - b ) * share;

		vector3 a = round || part > 0 ? path_point ( path, part - 1 ) : b * 2.0f - c;
		vector3 d = round || part + 1 < path_parts ( path ) ? path_point ( path, part + 2 ) : c * 2.0f - b;
		float square = share * share;
		float cube = square * share;

		return b * ( 1.0f + cube * 1.5f - square * 2.5f ) + a * ( square - share * 0.5f - cube * 0.5f ) + c * ( share * 0.5f + square * 2.0f - cube * 1.5f ) + d * ( cube * 0.5f - square * 0.5f );

	}

}