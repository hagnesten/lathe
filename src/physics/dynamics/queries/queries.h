#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/math/vectors/vectors.h"
#include "physics/geometry/frames/frames.h"
#include "physics/geometry/shapes/shapes.h"
#include "physics/collision/casting/casting.h"
#include "physics/dynamics/space/space.h"
#include "physics/dynamics/surfaces/surfaces.h"

#define QUERIES_SLACK 0.01f

namespace physics {

	struct moved_body {

		int32_t body = SPACE_NONE;
		uint64_t piece = 0;
		stock::vector3 block;
		pose place;

	};

	struct query_filter {

		uint32_t layers = 0xFFFFFFFFu;
		bool sensors = false;
		int32_t skip = SPACE_NONE;
		int32_t skip_too = SPACE_NONE;
		one_way_rule one_way = one_way_rule::SOLID;
		int32_t frame = 0;
		stock::vector3 block;
		const stock::list < moved_body >* moved = nullptr;

	};

	struct query_hit {

		bool hit = false;
		int32_t body = SPACE_NONE;
		uint64_t key = 0;
		uint64_t source = 0;
		float fraction = 0.0f;
		stock::vector3 point;
		stock::vector3 normal;

	};

	struct query_passage {

		int32_t body = SPACE_NONE;
		uint64_t key = 0;
		uint64_t source = 0;
		bool enters = false;
		bool leaves = false;
		float enter = 0.0f;
		float leave = 0.0f;
		stock::vector3 enter_point;
		stock::vector3 enter_normal;
		stock::vector3 leave_point;
		stock::vector3 leave_normal;

	};

	bool queries_accepts ( const space& in, int32_t index, const query_filter& filter );

	void queries_add_moved ( const space& in, const query_filter& filter, stock::list < int32_t >& found );

	pose queries_pose ( const space& in, int32_t index, const shape& form, const query_filter& filter );

	bool queries_better ( const query_hit& found, float fraction, uint64_t key );

	void queries_take ( query_hit& found, const body& one, int32_t index, const shape& form, float fraction, stock::vector3 point, stock::vector3 normal );

	void queries_ray_body ( const space& in, int32_t index, stock::vector3 from, stock::vector3 way, const query_filter& filter, query_hit& out );

	bool queries_ray ( const space& in, stock::vector3 from, stock::vector3 to, const query_filter& filter, query_hit& out );

	bool queries_cast ( const space& in, const shape& moving, const hull* moving_hull, const pose& start, stock::vector3 translation, const query_filter& filter, query_hit& out );

	int32_t queries_overlap ( const space& in, const shape& probe, const hull* probe_hull, const pose& at, const query_filter& filter, stock::list < int32_t >& out );

	bool queries_closest ( const space& in, stock::vector3 point, float reach, const query_filter& filter, query_hit& out );

	void queries_through_mesh ( const mesh& ground, const pose& at, const query_passage& of, stock::vector3 from, stock::vector3 way, stock::list < query_passage >& out );

	void queries_through_piece ( const space& in, int32_t index, const shape& form, const pose& at, stock::vector3 from, stock::vector3 way, stock::list < query_passage >& out );

	int32_t queries_through ( const space& in, stock::vector3 from, stock::vector3 to, const query_filter& filter, stock::list < query_passage >& out );

}