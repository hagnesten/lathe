#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/containers/table/table.h"
#include "stock/math/vectors/vectors.h"
#include "stock/math/quaternions/quaternions.h"
#include "world/world/world.h"

#define SIGHT_ROOM 0.5f
#define SIGHT_HOLD 0.25
#define SIGHT_LEAD 0.1
#define SIGHT_LEAD_MOST 0.5
#define SIGHT_NONE -1

namespace net {

	struct sight_wall {

		double center [ 3 ] = { };
		stock::quaternion turn;
		float half [ 3 ] = { };

	};

	struct sight_body {

		bool used = false;
		uint32_t net = 0;
		double center [ 3 ] = { };
		stock::quaternion turn;
		float half [ 3 ] = { };
		int32_t team = -1;
		float speed = 0.0f;
		float climb = 0.0f;
		float lead = 0.0f;

	};

	struct sight_span {

		float body [ 2 ] [ 3 ] = { };
		float reach [ 2 ] [ 3 ] = { };

	};

	struct sight_pair {

		int32_t wall = SIGHT_NONE;
		uint32_t until = 0;

	};

	struct sight_book {

		stock::list < sight_wall > walls;
		stock::list < sight_body > bodies;
		stock::table < uint64_t, sight_pair > pairs;
		uint32_t hold = 1;
		int64_t tested = 0;

	};

	void sight_walls ( sight_book& of, world::world& in );

	void sight_body_read ( sight_body& of, const world::world& in, world::entity who );

	void sight_extent ( const uint8_t* collider, stock::vector3 scale, float* out );

	bool sight_hidden ( sight_book& of, int32_t a, int32_t b, uint32_t snapshot );

	bool sight_between ( const sight_wall& wall, const sight_body& a, const sight_body& b );

	void sight_place ( const sight_wall& wall, const sight_body& one, float lead, sight_span& out );

	bool sight_crosses ( const float* half, const float* from, const float* to );

}