#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "os/threading/locks/locks.h"
#include "jobs/gang/gang.h"
#include "world/world/world.h"
#include "world/links/smoothing/smoothing.h"
#include "physics/dynamics/space/space.h"
#include "physics/dynamics/zones/zones.h"
#include "play/strands/strands.h"
#include "play/swelling/swelling.h"

#define SHARING_TYPES 19

namespace play {

	struct shared_form {

		stock::vector3 scale;
		uint32_t spare = 0;
		uint64_t model = 0;
		uint64_t parts = 0;
		uint64_t skin = 0;
		uint8_t collider [ TYPES_COLLIDER_3D_SIZE ] = { };

	};

	struct shared_chunk {

		int32_t rows = 0;
		stock::list < uint8_t > bytes;

	};

	struct shared_map {

		world::entity one;
		uint64_t hash = 0;

	};

	struct shared_table {

		bool watched = false;
		bool above = false;
		uint64_t signature = 0;
		stock::list < int32_t > columns;
		stock::list < shared_chunk > chunks;

	};

	struct shared_part {

		const world::entity* ids = nullptr;
		int32_t rows = 0;
		uint8_t* world [ 3 ] = { };
		uint8_t* kept [ 3 ] = { };

	};

	struct shared_joint {

		world::entity one;
		world::entity body;
		world::entity to;
		physics::joint_definition made;
		uint64_t placed = 0;
		uint64_t set = 0;
		int32_t joint = SPACE_NONE;
		bool broken = false;

	};

	struct shared_rope {

		strand state;
		stock::list < int32_t > bodies;
		stock::list < int32_t > links;
		int32_t joints = 0;

	};

	struct shared_frame {

		world::entity one;
		stock::vector3 scale;

	};

	struct shared_motion {

		stock::vector3 velocity;
		stock::vector3 angular_velocity;

	};

	struct shared_space {

		os::shared_lock guard;
		bool flat = false;
		bool built = false;
		bool whole = false;
		bool projected = false;
		stock::list < int32_t > watched;
		uint64_t seen = 0;
		uint64_t edition = 0;
		uint64_t tick = 0;
		const world::smoothing* smooth = nullptr;
		float blend = 1.0f;
		physics::space space;
		stock::list < world::entity > owners;
		stock::list < physics::contact > contacts;
		stock::list < uint8_t > saved;
		stock::list < uint8_t > settled;
		stock::list < shared_part > parts;
		stock::list < shared_joint > joints;
		stock::list < shared_rope > ropes;
		stock::list < uint8_t > roped;
		stock::list < physics::zone > zones;
		stock::list < swell > swells;
		stock::list < uint64_t > zone_marks;
		stock::list < shared_frame > frames;
		stock::list < int32_t > grounds;
		jobs::gang gang;
		stock::list < shared_form > forms;
		stock::list < int32_t > free_hulls;
		stock::list < int32_t > free_meshes;
		uint32_t shaped = 0;
		uint32_t ruled = 0;
		stock::list < int32_t > where;
		stock::list < world::entity > holders;
		stock::list < shared_table > tables;
		stock::list < shared_map > maps;
		stock::list < world::entity > changed;
		stock::list < uint8_t > asked;
		stock::list < shared_motion > before;
		int64_t builds = 0;
		int64_t reads = 0;

	};

	struct shared_spaces {

		shared_space solid;
		shared_space flat;
		shared_space drawn_solid;
		shared_space drawn_flat;
		shared_space projected;

	};

	struct shared_reading {

		shared_space& of;
		bool alone = false;

		shared_reading ( world::world& in, bool flat, bool projected = false );

		~shared_reading ( );

		shared_reading ( const shared_reading& ) = delete;

		shared_reading& operator = ( const shared_reading& ) = delete;

	};

	void* sharing_make ( );

	void sharing_release ( void* state );

	shared_space& sharing_of ( world::world& in, bool flat, bool projected = false );

	void sharing_project ( world::world& in, shared_space& of );

	void sharing_types ( const world::type_registry& types, bool flat, int32_t* out );

	void sharing_reads ( const world::type_registry& types, stock::list < int32_t >& reads );

	bool sharing_stale ( const world::world& in, const shared_space& of );

	void sharing_refresh ( world::world& in, shared_space& of );

	void sharing_rebuild ( world::world& in, shared_space& of );

	bool sharing_scan ( world::world& in, shared_space& of );

	bool sharing_scan_chunk ( const world::world& in, shared_space& of, const world::table& rows, int32_t chunk, shared_table& known, shared_chunk& kept );

	uint64_t sharing_tiles ( const world::world& in, world::entity map );

	bool sharing_tiles_kept ( const world::world& in, const shared_space& of, world::entity map );

	bool sharing_belongs ( const world::world& in, world::entity one, bool flat );

	bool sharing_follow ( world::world& in, shared_space& of );

	void sharing_place ( world::world& in, shared_space& of, uint32_t index );

	void sharing_hold ( shared_space& of, uint32_t index, world::entity holder );

	void sharing_put ( world::world& in, shared_space& of, world::entity one, int32_t at );

	bool sharing_same_tables ( const world::world& in, const shared_space& of );

	void sharing_scan_models ( const world::world& in, shared_space& of );

	template < typename type >
	void sharing_reuse ( stock::list < type >& all, stock::list < int32_t >& open, int32_t& slot ) {

		if ( slot < 0 || open.empty ( ) )
			return;

		int32_t at = open.back ( );

		open.pop ( );
		all [ at ] = stock::move ( all.back ( ) );
		all.pop ( );
		slot = at;

	}

	void sharing_reuse_all ( shared_space& of, physics::body_definition& made );

	void sharing_free ( shared_space& of, int32_t at );

	void sharing_take_out ( shared_space& of, int32_t at );

	int32_t sharing_find ( const shared_space& of, world::entity one );

	int32_t sharing_column_at ( const world::table& rows, const shared_table& known, int32_t column );

}