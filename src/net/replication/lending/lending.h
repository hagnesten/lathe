#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/codecs/packing/packing.h"
#include "world/world/world.h"

#define LENDING_PARTS 6
#define LENDING_VALUES 19
#define LENDING_NOBODY -1
#define LENDING_SLACK 0.05
#define LENDING_TURN_SLACK 0.01

namespace net {

	struct lent_part {

		int32_t type = TYPES_NONE;
		int32_t offset = 0;
		int32_t values = 0;
		bool wide = false;

	};

	struct lent_state {

		uint32_t net = 0;
		int64_t tick = 0;
		bool has [ LENDING_PARTS ] = { };
		double values [ LENDING_VALUES ] = { };

	};

	struct lent_entity {

		world::entity who;
		int32_t slot = LENDING_NOBODY;
		int64_t tick = 0;
		bool lent = false;

	};

	void lending_parts ( const world::type_registry& types, lent_part* out );

	int32_t lending_slot ( const world::world& in, world::entity who );

	void lending_end ( world::world& in, world::entity who );

	void lending_get ( const world::world& in, world::entity who, lent_state& out );

	bool lending_put ( world::world& in, world::entity who, const lent_state& from );

	bool lending_near ( const world::world& in, world::entity who, const lent_state& to, double seconds );

	void lending_write ( stock::pack_writer& out, const lent_state& from );

	bool lending_read ( stock::pack_reader& in, lent_state& out );

	void lending_look ( stock::list < lent_entity >& of, world::world& in, int64_t tick );

}