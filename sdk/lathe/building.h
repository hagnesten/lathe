#pragma once

#include "basics.h"
#include "vectors.h"
#include "graphics.h"

#define LATHE_PATH_POINTS 64

namespace lathe {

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

	enum block_shape : uint32_t {

		BLOCK_BOX,
		BLOCK_RAMP,
		BLOCK_CYLINDER,
		BLOCK_CONE,
		BLOCK_STAIRS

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