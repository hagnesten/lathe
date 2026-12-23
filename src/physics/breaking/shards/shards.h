#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "stock/math/vectors/vectors.h"
#include "physics/geometry/hulls/hulls.h"
#include "physics/soft/filling/filling.h"

#define SHARDS_MOST 256
#define SHARDS_TRIES 8
#define SHARDS_OUTSIDE -1
#define SHARDS_CREASE 0.7f
#define SHARDS_TOUCHING 0.0001f

namespace physics {

	struct shard_rule {

		int32_t pieces = 24;
		uint32_t seed = 1;
		float crowd = 0.0f;
		stock::vector3 hit;

		bool operator== ( const shard_rule& other ) const = default;

	};

	struct shard_corner {

		stock::vector3 at;
		stock::vector3 normal;
		stock::vector2 picture;

	};

	struct shard_face {

		shard_corner corners [ 3 ];
		int32_t side = SHARDS_OUTSIDE;
		int32_t look = 0;

	};

	struct shard_edge {

		stock::vector3 from;
		stock::vector3 to;

	};

	struct shard_piece {

		stock::list < shard_face > faces;
		stock::list < int32_t > next;
		stock::list < hull > solids;
		bounds box;
		stock::vector3 center;
		float volume = 0.0f;
		int32_t number = 0;

	};

	struct shard_set {

		stock::list < shard_piece > pieces;
		bounds box;
		float volume = 0.0f;

	};

	struct shard_loop {

		stock::list < stock::vector2 > points;
		stock::list < stock::vector3 > places;
		float area = 0.0f;

	};

	bool shards_build ( const fill_surface& from, const shard_rule& how, shard_set& out, stock::text& why );

	void shards_faces ( const fill_surface& from, stock::list < shard_face >& out );

	void shards_seeds ( const bounds& box, const shard_rule& how, stock::list < stock::vector3 >& out );

	void shards_cell ( const stock::list < shard_face >& whole, const stock::list < stock::vector3 >& seeds, int32_t which, int32_t sides, stock::list < shard_face >& out );

	void shards_cut ( stock::list < shard_face >& faces, stock::vector3 normal, float offset, int32_t side );

	shard_corner shards_between ( const shard_corner& a, const shard_corner& b, float above_a, float above_b );

	void shards_cap ( stock::list < shard_edge >& edges, stock::vector3 normal, int32_t side, stock::list < shard_face >& out );

	void shards_loops ( stock::list < shard_edge >& edges, stock::vector3 across, stock::vector3 up, stock::list < shard_loop >& out );

	void shards_bridge ( shard_loop& into, stock::list < shard_loop >& holes );

	bool shards_within ( const shard_loop& loop, stock::vector2 point );

	bool shards_finish ( shard_piece& of );

	bool shards_before ( stock::vector3 a, stock::vector3 b );

}